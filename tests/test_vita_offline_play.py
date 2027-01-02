import os
import pytest
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "vita" / "combat"
TABLES = ROOT / ".tools" / "vita-offline"


def run_fixture(tmp_path, name, *defines):
    if not (TABLES / "content_tables.h").exists():
        pytest.skip("run task vita:offline:content first")
    binary = tmp_path / name
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-ffp-contract=off",
            "-DCOMBAT_OFFLINE",
            "-DCOMBAT_FOREST_RUN",
            *defines,
            f"-I{TABLES}",
            *(
                str(SOURCE / f"{source}.c")
                for source in (
                    name,
                    "combat",
                    "loot",
                    "triggers",
                    "shrines",
                    "pots",
                    "spawning",
                    "scaling",
                    "targeting",
                    "character",
                    "upgrades",
                    "forest",
                    "forest_progress",
                    "consistent_random",
                    "desert",
                    "quests",
                    "unlocks",
                    "shop",
                )
            ),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True, cwd=tmp_path)


def test_offline_tables_hold_every_modifier_and_every_upgrade_is_offered(tmp_path):
    run_fixture(tmp_path, "test_offline_content")


def test_literals_of_the_builds_without_a_catalog_match_it(tmp_path):
    if not (TABLES / "content_tables.h").exists():
        pytest.skip("run task vita:offline:content first")
    binary = tmp_path / "test_content_drift"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-I{TABLES}",
            str(SOURCE / "test_content_drift.c"),
            str(SOURCE / "character.c"),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    subprocess.run([binary], check=True)


def test_quests_complete_from_run_events(tmp_path):
    run_fixture(tmp_path, "test_quests")


def test_quest_counters_accumulate_and_complete(tmp_path):
    run_fixture(tmp_path, "test_quest_counters")


def test_quests_pay_once_and_unlocked_content_is_bought(tmp_path):
    run_fixture(tmp_path, "test_unlocks")


def test_the_silver_shop_sells_refunds_and_scales_silver_income(tmp_path):
    run_fixture(tmp_path, "test_shop")


def test_offline_health_and_damage_are_pc_units_with_defensive_stats(tmp_path):
    run_fixture(tmp_path, "test_offline_defense")


def test_offline_contact_follows_the_pinned_cadence(tmp_path):
    run_fixture(tmp_path, "test_offline_contact")


def test_offline_offensive_stats_and_xp_curve_follow_the_pinned_build(tmp_path):
    run_fixture(tmp_path, "test_offline_offense")


def test_offline_level_up_rerolls_skips_and_banishes_follow_the_pinned_build(tmp_path):
    run_fixture(tmp_path, "test_offline_levelup")


def test_offline_character_passives_grow_with_the_level(tmp_path):
    run_fixture(tmp_path, "test_offline_passives")


def test_offline_gold_chests_and_xp_gain_follow_the_pinned_build(tmp_path):
    run_fixture(tmp_path, "test_offline_loot")


def test_offline_stat_items_change_play_as_the_pinned_build_does(tmp_path):
    run_fixture(tmp_path, "test_offline_items")


def test_offline_charge_shrines_charge_and_reward_as_on_the_pinned_build(tmp_path):
    run_fixture(tmp_path, "test_offline_shrines")


def test_offline_pressed_shrines_pay_as_on_the_pinned_build(tmp_path):
    run_fixture(tmp_path, "test_offline_altars")


def test_offline_gated_tomes_change_stats_and_are_bought_as_on_the_pinned_build(tmp_path):
    run_fixture(tmp_path, "test_offline_tomes")


def test_offline_pots_pay_and_complete_tome_quests_as_on_the_pinned_build(tmp_path):
    run_fixture(tmp_path, "test_offline_pots")


def test_offline_triggered_items_fire_on_the_pinned_triggers(tmp_path):
    run_fixture(tmp_path, "test_offline_triggers")


def test_offline_triggered_items_survive_a_full_field(tmp_path):
    run_fixture(tmp_path, "test_offline_stress", "-O2")


def test_offline_starter_sword_hits_nearby_enemies_on_its_attack_cycle(tmp_path):
    run_fixture(tmp_path, "test_offline_sword")


def test_offline_weapons_fill_slots_and_behave_as_the_pinned_build_does(tmp_path):
    run_fixture(tmp_path, "test_offline_weapons")


def test_offline_four_weapons_survive_a_full_field(tmp_path):
    run_fixture(tmp_path, "test_offline_weapon_stress", "-O2")


def test_offline_jump_leaves_the_ground_and_lands_on_the_terrain_surface(tmp_path):
    run_fixture(tmp_path, "test_offline_jump")


def test_offline_player_walks_off_ledges_and_takes_stock_fall_damage(tmp_path):
    run_fixture(tmp_path, "test_offline_fall", "-DCOMBAT_HARNESS")


def test_offline_fox_fires_the_firestaff_from_catalog_stats(tmp_path):
    run_fixture(tmp_path, "test_offline_fox")


def test_offline_tier_stages_transition_through_portals_and_scale_bosses(tmp_path):
    run_fixture(tmp_path, "test_offline_stages")


def test_offline_ordinary_enemies_are_bought_from_the_pinned_credit_economy(tmp_path):
    run_fixture(tmp_path, "test_offline_spawning", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined")


def test_offline_weapons_pick_targets_with_the_pinned_rule(tmp_path):
    run_fixture(tmp_path, "test_offline_targeting", "-fsanitize=address,undefined")


def test_offline_forest_tier_one_enemies_scale_like_the_pinned_build(tmp_path):
    run_fixture(
        tmp_path,
        "test_offline_scaling",
        "-DCOMBAT_HARNESS",
        "-g",
        "-fsanitize=address,undefined",
        "-fno-sanitize-recover=undefined",
    )


def test_offline_desert_slice_loads_its_pool_clock_and_stage_transitions(tmp_path):
    run_fixture(tmp_path, "test_offline_desert")


def test_offline_desert_runs_play_on_the_heightfield(tmp_path):
    run_fixture(tmp_path, "test_offline_heightfield", "-DCOMBAT_HARNESS")


def test_offline_desert_tier_two_grave_chain_unlocks_the_graveyard_for_any_character(tmp_path):
    run_fixture(tmp_path, "test_offline_grave")


def test_offline_graveyard_slice_runs_coffin_keys_and_the_boss(tmp_path):
    run_fixture(tmp_path, "test_offline_graveyard")


def test_offline_tier_three_final_boss_portal_and_fight(tmp_path):
    run_fixture(tmp_path, "test_offline_final_boss")


def test_harness_commands_run_the_game_rules_and_reject_bad_input_under_sanitizers(tmp_path):
    if not (TABLES / "content_tables.h").exists():
        pytest.skip("run task vita:offline:content first")
    binary = tmp_path / "test_harness"
    subprocess.run(
        [
            os.environ.get("CC", "cc"),
            "-std=gnu11",
            "-g",
            "-fsanitize=address,undefined",
            "-fno-sanitize-recover=undefined",
            "-fno-omit-frame-pointer",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-DCOMBAT_OFFLINE",
            "-DCOMBAT_FOREST_RUN",
            "-DCOMBAT_HARNESS",
            f"-I{TABLES}",
            *(
                str(SOURCE / f"{source}.c")
                for source in (
                    "test_harness",
                    "harness",
                    "harness_json",
                    "camera",
                    "combat",
                    "character",
                    "upgrades",
                    "forest",
                    "consistent_random",
                    "desert",
                    "loot",
                    "triggers",
                    "shrines",
                    "pots",
                    "spawning",
                    "scaling",
                    "targeting",
                    "forest_progress",
                )
            ),
            "-lm",
            "-o",
            str(binary),
        ],
        check=True,
    )
    queue = tmp_path / "harness"
    subprocess.run([binary, str(queue)], check=True, cwd=tmp_path)
