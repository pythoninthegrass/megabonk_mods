// Gated tomes: values from the catalog, Chaos from TomeUtility.CheckSpecialTomes in the pinned build.
#include "combat_internal.h"
#include "test_offline_util.h"
#include "unlocks.h"

#include <math.h>
#include <string.h>

static Combat game;

static bool close_to(float a, float b)
{
    return fabsf(a - b) < 1e-3f;
}

static void start(void)
{
    combat_start_slice(&game, 495261, &COMBAT_SIR_OOFIE, PROGRESS_MAP_FOREST, 0);
    game.upgrades.tome_slots = UPGRADE_TOME_SLOTS;
}

static void take_tome(UpgradeId id, UpgradeRarity rarity, float value)
{
    game.phase = COMBAT_UPGRADE;
    game.offer_count = 1;
    game.offers[0] = (UpgradeOffer){.id = id, .rarity = rarity};
    if (id != UPGRADE_TOME_CHAOS) {
        game.offers[0].modifiers[0] = upgrades_tome_modifier(id);
        game.offers[0].modifiers[0].value = value;
        game.offers[0].modifier_count = 1;
    }
    assert(combat_choose(&game, 0));
}

static void each_tome_changes_its_stat(void)
{
    static const struct {
        UpgradeId id;
        UpgradeStat stat;
        UpgradeModify type;
        float value;
    } TOMES[] = {
        {UPGRADE_TOME_ARMOR, STAT_ARMOR, MODIFY_FLAT, 0.12f},
        {UPGRADE_TOME_ATTRACTION, STAT_PICKUP_RANGE, MODIFY_ADDITION, 0.75f},
        {UPGRADE_TOME_BLOOD, STAT_LIFESTEAL, MODIFY_FLAT, 0.1f},
        {UPGRADE_TOME_DURATION, STAT_DURATION, MODIFY_ADDITION, 0.15f},
        {UPGRADE_TOME_LUCK, STAT_LUCK, MODIFY_FLAT, 0.08f},
        {UPGRADE_TOME_QUANTITY, STAT_PROJECTILES, MODIFY_FLAT, 1},
        {UPGRADE_TOME_THORNS, STAT_THORNS, MODIFY_FLAT, 15},
    };
    for (unsigned i = 0; i < sizeof TOMES / sizeof *TOMES; ++i) {
        const UpgradeModifier tome = upgrades_tome_modifier(TOMES[i].id);
        assert(upgrade_is_tome(TOMES[i].id));
        assert(tome.stat == TOMES[i].stat && tome.type == TOMES[i].type && close_to(tome.value, TOMES[i].value));
        start();
        const float before = upgrades_stat_raw(&game.upgrades, game.character, tome.stat);
        take_tome(TOMES[i].id, RARITY_NEW, tome.value);
        const float once = upgrades_stat_raw(&game.upgrades, game.character, tome.stat);
        assert(once > before);
        take_tome(TOMES[i].id, RARITY_LEGENDARY, upgrades_scale(tome.value, RARITY_LEGENDARY));
        const float twice = upgrades_stat_raw(&game.upgrades, game.character, tome.stat);
        // A Legendary level is worth two Common ones.
        assert(close_to(twice - before, 3 * (once - before)));
    }
}

// The stat a Chaos take raised, with its gain.
static UpgradeStat chaos_gain(float *gain)
{
    UpgradeStat found = STAT_COUNT;
    for (unsigned stat = 0; stat < STAT_COUNT; ++stat) {
        const float value = game.upgrades.shrine_flat[stat] + game.upgrades.shrine_addition[stat];
        if (value) {
            assert(found == STAT_COUNT);
            found = (UpgradeStat)stat;
            *gain = value;
        }
    }
    return found;
}

// Each take adds one stat from the Chaos list: the offer's value times 1.4, times the level's rarity.
static void chaos_raises_one_random_stat(void)
{
    bool seen[STAT_COUNT] = {false};
    unsigned kinds = 0;
    for (uint32_t seed = 1; seed <= 600; ++seed) {
        start();
        game.shrine_rng.state = seed * 2654435761u;
        take_tome(UPGRADE_TOME_CHAOS, RARITY_LEGENDARY, 0);
        assert(game.upgrades.level[UPGRADE_TOME_CHAOS] == 1);
        float gain = 0;
        const UpgradeStat stat = chaos_gain(&gain);
        assert(stat != STAT_COUNT && stat != STAT_JUMP_HEIGHT);
        if (stat == STAT_DAMAGE) {
            // 12% times an offer rarity of 1 to 2, times 1.4, then doubled.
            const float rarity = gain / (0.12f * 1.4f * 2);
            assert(rarity > 0.999f && rarity < 2.001f);
        }
        kinds += !seen[stat];
        seen[stat] = true;
    }
    assert(kinds == 22);
    UpgradeOffer offer = {.id = UPGRADE_TOME_CHAOS};
    char text[64];
    upgrades_describe(&offer, text, sizeof text);
    assert(!strcmp(text, "A random stat"));
}

static unsigned row_of(const ForestProgress *progress, const char *name)
{
    for (unsigned i = 0; i < unlock_count(UNLOCK_TAB_TOMES); ++i)
        if (!strcmp(unlock_row(progress, UNLOCK_TAB_TOMES, i).name, name))
            return i;
    assert(false);
    return 0;
}

// Prices are the serialized ones times 1.75, rounded half to even.
static void gated_tomes_are_bought_after_their_quest(void)
{
    static const struct {
        UpgradeId id;
        const char *name, *quest;
        unsigned price;
    } ROWS[] = {
        {UPGRADE_TOME_ARMOR, "Armor Tome", "a_armorTome", 9},
        {UPGRADE_TOME_ATTRACTION, "Attraction Tome", "a_attractionTome", 9},
        {UPGRADE_TOME_BLOOD, "Blood Tome", "a_bloodTome", 9},
        {UPGRADE_TOME_CHAOS, "Chaos Tome", "a_chaosTome", 35},
        {UPGRADE_TOME_DURATION, "Duration Tome", "a_durationTome", 9},
        {UPGRADE_TOME_LUCK, "Luck Tome", "a_luckTome", 10},
        {UPGRADE_TOME_QUANTITY, "Quantity Tome", "a_quantityTome", 9},
        {UPGRADE_TOME_THORNS, "Thorns Tome", "a_thornsTome", 9},
    };
    static ForestProgress progress;
    progress = (ForestProgress){0};
    progress.silver = 1000;
    for (unsigned i = 0; i < sizeof ROWS / sizeof *ROWS; ++i) {
        const unsigned at = row_of(&progress, ROWS[i].name);
        const UnlockRow row = unlock_row(&progress, UNLOCK_TAB_TOMES, at);
        assert(row.state == CONTENT_LOCKED && row.price == ROWS[i].price);
        assert(unlock_locked_upgrades(&progress) & (UINT32_C(1) << ROWS[i].id));
        assert(forest_progress_set_value(&progress, PROGRESS_QUEST, ROWS[i].quest, PROGRESS_QUEST_DONE));
        assert(unlock_buy(&progress, UNLOCK_TAB_TOMES, at));
        assert(!(unlock_locked_upgrades(&progress) & (UINT32_C(1) << ROWS[i].id)));
    }
    for (unsigned i = 0; i < unlock_count(UNLOCK_TAB_TOMES); ++i)
        assert(strcmp(unlock_row(&progress, UNLOCK_TAB_TOMES, i).name, "Cursed Tome"));
}

int main(void)
{
    each_tome_changes_its_stat();
    chaos_raises_one_random_stat();
    gated_tomes_are_bought_after_their_quest();
    return 0;
}
