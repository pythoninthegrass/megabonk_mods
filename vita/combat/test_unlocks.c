#include "content_data.h"
#include "quests.h"
#include "unlocks.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ForestProgress progress, loaded;

// The gated tomes after the XP Tome, Armor through Thorns.
#define GATED_TOMES ((uint32_t)0xff << UPGRADE_TOME_ARMOR)

static void reset(void)
{
    memset(&progress, 0, sizeof progress);
    progress.runs = 1;
    progress.best_level = 1;
}

static void complete(const char *quest)
{
    assert(forest_progress_set_value(&progress, PROGRESS_QUEST, quest, PROGRESS_QUEST_DONE));
}

static unsigned find(UnlockTab tab, const char *name)
{
    for (unsigned i = 0; i < unlock_count(tab); ++i)
        if (!strcmp(unlock_row(&progress, tab, i).name, name))
            return i;
    assert(!"no such row");
    return 0;
}

static UnlockRow row(UnlockTab tab, const char *name)
{
    return unlock_row(&progress, tab, find(tab, name));
}

static void a_fresh_save_owns_only_the_content_without_a_quest(void)
{
    reset();
    assert(unlock_count(UNLOCK_TAB_CHARACTERS) == 3);
    assert(unlock_count(UNLOCK_TAB_WEAPONS) == 6);
    assert(unlock_count(UNLOCK_TAB_TOMES) == 22);
    for (unsigned tab = 0; tab < UNLOCK_TAB_COUNT; ++tab)
        for (unsigned i = 0; i < unlock_count((UnlockTab)tab); ++i) {
            const UnlockRow found = unlock_row(&progress, (UnlockTab)tab, i);
            static const char *const GATED[] = {"CL4NK", "Revolver", "Axe", "XP Tome", "Armor Tome",
                "Attraction Tome", "Blood Tome", "Chaos Tome", "Duration Tome", "Luck Tome", "Quantity Tome", "Thorns Tome"};
            bool gated = false;
            for (unsigned g = 0; g < sizeof GATED / sizeof *GATED; ++g)
                gated |= !strcmp(found.name, GATED[g]);
            assert(found.state == (gated ? CONTENT_LOCKED : CONTENT_OWNED));
            assert(gated == (found.requirement != NULL));
        }
}

// The serialized price times 1.75, halves to even: 8, 5 and 7 become 14, 9 and 12.
static void a_completed_quest_makes_each_category_buyable_at_its_stock_price(void)
{
    static const struct {
        UnlockTab tab;
        const char *name, *quest;
        unsigned price;
    } cases[] = {
        {UNLOCK_TAB_CHARACTERS, "CL4NK", "a_clank", 14},
        {UNLOCK_TAB_WEAPONS, "Revolver", "a_revolver", 9},
        {UNLOCK_TAB_WEAPONS, "Axe", "a_axe", 9},
        {UNLOCK_TAB_TOMES, "XP Tome", "a_xpTome", 12},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; ++i) {
        reset();
        const unsigned index = find(cases[i].tab, cases[i].name);
        progress.silver = 100;
        assert(!unlock_buy(&progress, cases[i].tab, index) && progress.silver == 100);

        complete(cases[i].quest);
        assert(row(cases[i].tab, cases[i].name).state == CONTENT_BUYABLE);
        assert(row(cases[i].tab, cases[i].name).price == cases[i].price);
        progress.silver = cases[i].price - 1;
        assert(!unlock_buy(&progress, cases[i].tab, index) && progress.silver == cases[i].price - 1);
        progress.silver = cases[i].price + 3;
        assert(unlock_buy(&progress, cases[i].tab, index) && progress.silver == 3);
        assert(row(cases[i].tab, cases[i].name).state == CONTENT_OWNED);
        progress.silver = 100;
        assert(!unlock_buy(&progress, cases[i].tab, index) && progress.silver == 100);
    }
}

static unsigned listed(const char *quest)
{
    for (unsigned i = 0; i < quest_count(); ++i)
        if (!strcmp(quest_row(&progress, i).id, quest))
            return i;
    assert(!"quest not listed");
    return 0;
}

static void the_list_holds_the_recorded_quests_with_filled_text(void)
{
    reset();
    assert(quest_count() == 63);
    for (unsigned i = 0; i < quest_count(); ++i) {
        const QuestRow quest = quest_row(&progress, i);
        assert(quest.state == QUEST_OPEN && *quest.description && *quest.reward);
        assert(!strchr(quest.description, '{'));
        assert(quest.silver == 1 || quest.silver == 2 || quest.silver == 4 || quest.silver == 8);
    }
    const QuestRow counter = quest_row(&progress, listed("a_revolver"));
    assert(counter.value == 0 && counter.target == 7500);
    assert(forest_progress_set_stat(&progress, "kills", 1200));
    assert(quest_row(&progress, listed("a_revolver")).value == 1200);
    assert(!quest_row(&progress, listed("a_clank")).target);
}

static void each_quest_pays_its_difficulty_once(void)
{
    reset();
    assert(!quest_claim(&progress, "a_clank") && !progress.silver);
    complete("a_clank");
    complete("a_revolver");
    assert(quest_claim(&progress, "a_clank") && progress.silver == 2);
    assert(!quest_claim(&progress, "a_clank") && progress.silver == 2);
    assert(quest_claim(&progress, "a_revolver") && progress.silver == 3);
    // Claiming leaves the content buyable, not owned.
    assert(row(UNLOCK_TAB_CHARACTERS, "CL4NK").state == CONTENT_BUYABLE);
    assert(!quest_claim(&progress, "not a quest") && progress.silver == 3);
}

static void claimable_quests_lead_and_claimed_ones_trail(void)
{
    reset();
    complete("a_revolver");
    complete("a_xpTome");
    complete("a_battery");
    assert(quest_claim(&progress, "a_battery"));
    assert(!strcmp(quest_row(&progress, 0).id, "a_xpTome") && !strcmp(quest_row(&progress, 1).id, "a_revolver"));
    assert(quest_row(&progress, 0).state == QUEST_CLAIMABLE);
    assert(quest_row(&progress, 1).state == QUEST_CLAIMABLE);
    assert(quest_row(&progress, 2).state == QUEST_OPEN);
    const QuestRow last = quest_row(&progress, quest_count() - 1);
    assert(!strcmp(last.id, "a_battery") && last.state == QUEST_CLAIMED);
}

static void offers_hold_a_tome_only_once_it_is_bought(void)
{
    reset();
    assert(unlock_locked_upgrades(&progress) ==
           (UINT32_C(1) << UPGRADE_TOME_XP | UINT32_C(1) << UPGRADE_REVOLVER | UINT32_C(1) << UPGRADE_AXE | GATED_TOMES));
    UpgradeState state;
    upgrades_init(&state);
    state.level[UPGRADE_WIRELESS_DAGGER] = 0;
    state.level[UPGRADE_SWORD] = 1;
    state.locked = unlock_locked_upgrades(&progress);
    UpgradeRng rng = {7};
    UpgradeOffer offers[UPGRADE_OFFERS];
    for (unsigned n = 0; n < 2000; ++n) {
        const unsigned count = upgrades_roll(&state, &rng, 0, offers);
        for (unsigned i = 0; i < count; ++i)
            assert(offers[i].id != UPGRADE_TOME_XP);
    }
    complete("a_xpTome");
    progress.silver = 12;
    assert(unlock_locked_upgrades(&progress));
    assert(unlock_buy(&progress, UNLOCK_TAB_TOMES, find(UNLOCK_TAB_TOMES, "XP Tome")));
    assert(unlock_locked_upgrades(&progress) == (UINT32_C(1) << UPGRADE_REVOLVER | UINT32_C(1) << UPGRADE_AXE | GATED_TOMES));
}

static void claims_and_purchases_survive_a_reload(void)
{
    reset();
    complete("a_revolver");
    assert(quest_claim(&progress, "a_revolver"));
    progress.silver = 9;
    assert(unlock_buy(&progress, UNLOCK_TAB_WEAPONS, find(UNLOCK_TAB_WEAPONS, "Revolver")));
    assert(forest_progress_store_offline("unlocks-save", &progress));
    assert(forest_progress_load("unlocks-save", &loaded));
    progress = loaded;
    assert(row(UNLOCK_TAB_WEAPONS, "Revolver").state == CONTENT_OWNED);
    assert(quest_row(&progress, listed("a_revolver")).state == QUEST_CLAIMED);
    assert(!progress.silver && !quest_claim(&progress, "a_revolver"));
}

int main(void)
{
    a_fresh_save_owns_only_the_content_without_a_quest();
    a_completed_quest_makes_each_category_buyable_at_its_stock_price();
    the_list_holds_the_recorded_quests_with_filled_text();
    each_quest_pays_its_difficulty_once();
    claimable_quests_lead_and_claimed_ones_trail();
    offers_hold_a_tome_only_once_it_is_bought();
    claims_and_purchases_survive_a_reload();
    puts("unlocks: ok");
    return 0;
}
