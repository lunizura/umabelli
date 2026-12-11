#include "lists.h"
#include "math_util.h"
#include "physics.h"
#include "roster.h"
#include "telemetry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0;
static int g_fail = 0;

static void check(int cond, const char *label) {
    if (cond) {
        g_pass++;
    } else {
        g_fail++;
        printf("  [FAIL] %s\n", label);
    }
}

static void test_math_helpers(void) {
    check(uma_fabs(uma_sqrt(144.0) - 12.0) < 1e-6, "uma_sqrt(144)");
    check(uma_fabs(uma_sqrt(2.0) - 1.41421356) < 1e-5, "uma_sqrt(2)");
    check(uma_fabs(uma_log10(1000.0) - 3.0) < 1e-5, "uma_log10(1000)");
    check(uma_fabs(uma_pow(2.0, 10.0) - 1024.0) < 1e-4, "uma_pow(2,10)");
    check(uma_fabs(uma_pow(90000.0, 0.597) - 907.1576726) < 1e-3, "uma_pow(90000, 0.597)");
}

static void test_roster_invariants(void) {
    int i;
    const UmaCard *gold_city = roster_find_by_id(104001);
    const UmaCard *sum_spe = roster_find_by_id(100102);
    const UmaCard *akebono = roster_find_by_id(102801);
    const UmaCard *ardan = roster_find_by_id(107101);
    const UmaCard *sum_gship = roster_find_by_id(100702);
    const UmaCard *cb = roster_find_by_id(105701);
    const UmaCard *turbo = roster_find_by_id(106601);

    check(ROSTER_COUNT == 118, "ROSTER_COUNT == 118");
    for (i = 0; i < ROSTER_COUNT; i++) {
        const UmaCard *u = &GLOBAL_ROSTER[i];
        int stat_sum = u->base.spd + u->base.sta + u->base.pwr + u->base.gut + u->base.wit;
        int growth_sum = u->growth.spd + u->growth.sta + u->growth.pwr + u->growth.gut + u->growth.wit;
        int expected = (u->rarity == 3) ? 450 : (u->rarity == 2 ? 425 : 400);
        if (stat_sum != expected || growth_sum != 30) {
            printf("  [BAD CARD] %d %s: sum=%d (exp %d), growth=%d\n",
                   u->id, u->name, stat_sum, expected, growth_sum);
        }
        check(stat_sum == expected, "card base stat sum invariant");
        check(growth_sum == 30, "card growth sum == 30");
        check(aptitude_rank_value(u->apt.turf) >= 0, "valid turf aptitude");
    }

    check(gold_city != NULL && (gold_city->unique.effect_flags & EFF_ACCEL) &&
          !(gold_city->unique.effect_flags & EFF_TGT_SPD), "Gold City 104001 Global Accel-only");
    check(sum_spe != NULL && (sum_spe->unique.effect_flags & EFF_REC_HP) &&
          !(sum_spe->unique.effect_flags & EFF_TGT_SPD), "Summer Special Week 100102 RecHP-only");
    check(akebono != NULL && (akebono->unique.effect_flags & (EFF_TGT_SPD | EFF_ACCEL)),
          "Hishi Akebono 102801 Global TgtSpd+Accel");
    check(ardan != NULL && (ardan->unique.effect_flags & EFF_SELF_HP),
          "Mejiro Ardan 107101 SelfHP");
    check(sum_gship != NULL && (sum_gship->unique.effect_flags & EFF_RAND_2_GOLD),
          "Summer Gold Ship 100702 Rand2Gold");
    check(cb != NULL && strcmp(cb->name, "Mr. C.B.") == 0, "Mr. C.B. present");
    check(turbo != NULL && (turbo->unique.effect_flags & EFF_SELF_SLOW),
          "Twin Turbo 106601 SelfSlow");
}

static void test_all_courses_simulation(void) {
    int c, i;
    RacerConfig field[MAX_RUNNERS];
    RaceResult res;
    MonteCarloForecast mc;

    memset(field, 0, sizeof(field));
    for (i = 0; i < MAX_RUNNERS; i++) {
        field[i].card = GLOBAL_ROSTER[i];
        field[i].style = roster_best_style(&field[i].card);
        field[i].mood = MOOD_GREAT;
        field[i].unique_level = 4;
        field[i].is_player = (i == 0);
        field[i].stats.spd = 1000;
        field[i].stats.sta = 1000;
        field[i].stats.pwr = 900;
        field[i].stats.gut = 650;
        field[i].stats.wit = 700;
        field[i].skill_count = 2;
        field[i].skills[0] = BUYABLE_SKILLS[0];
        field[i].skills[1] = BUYABLE_SKILLS[3];
    }

    for (c = 0; c < COURSE_COUNT; c++) {
        double lead_t;
        double min_bound, max_bound;
        simulate_race(field, MAX_RUNNERS, c, GROUND_FIRM, 0, NULL, NULL, NULL, &res);
        lead_t = res.display_times[res.order[0]];
        min_bound = (double)G1_COURSES[c].distance_m / 23.0;
        max_bound = (double)G1_COURSES[c].distance_m / 13.0;
        check(lead_t == lead_t && lead_t >= min_bound && lead_t <= max_bound,
              G1_COURSES[c].name);
    }

    run_monte_carlo_forecast(field, MAX_RUNNERS, 11, GROUND_FIRM, 0, 50, &mc);
    {
        double sum_win = 0.0;
        for (i = 0; i < MAX_RUNNERS; i++) sum_win += mc.win_prob[i];
        check(uma_fabs(sum_win - 100.0) < 0.1, "Monte Carlo win_prob sums to 100%");
    }
}

static void test_lists_and_recursion(void) {
    VeteranNode *hof = NULL;
    int next_uid = 1;
    StatBlock spark_bonus = { 0, 0, 0, 0, 0 };
    SkillNode *sk_head = NULL;
    SkillNode *sk_tail = NULL;
    TurnSnapshotNode *h_head = NULL;
    TurnSnapshotNode *h_cur = NULL;
    TurnSnapshotNode s1, s2, s3;
    CalendarNode *c_tail = NULL;
    CalendarNode *c_cur = NULL;

    /* SLL + Recursion */
    hof_seed_defaults(&hof, &next_uid);
    hof = merge_sort_veterans_recursive(hof);
    check(hof != NULL && hof->rating >= hof->next->rating, "Recursive MergeSort descending");

    /* Gold Ship (UID 6) has parents 4 (Pwr 2* -> +18) and 5 (Sta 3* -> +28) */
    calc_pedigree_spark_recursive(hof, 4, 0, &spark_bonus);
    calc_pedigree_spark_recursive(hof, 5, 0, &spark_bonus);
    check(spark_bonus.pwr == 18 && spark_bonus.sta == 28, "Recursive 1-gen spark inheritance");

    /* Tokai Teio (UID 3) has parents 1 (Sta 3* -> +28) & 2 (Spd 3* -> +28); passing UID 3 as parent adds Teio Spd +28 and GP Sta +14 Spd +14 */
    memset(&spark_bonus, 0, sizeof(spark_bonus));
    calc_pedigree_spark_recursive(hof, 3, 0, &spark_bonus);
    check(spark_bonus.spd == 42 && spark_bonus.sta == 14, "Recursive 2-gen spark inheritance");

    check(hof_save_to_file(hof, "test_hof_tmp.txt") == 1, "HoF save");
    check(hof_load_from_file(&hof, &next_uid, "test_hof_tmp.txt") == 6, "HoF load");
    remove("test_hof_tmp.txt");
    check(hof != NULL && hof->next != NULL && hof->rating >= hof->next->rating,
          "HoF reload preserves descending rating order");
    check(hof_delete_by_uid(&hof, 6) == 1, "HoF delete");
    hof_free(&hof);

    /* DLL Skill Deck */
    {
        int refund = 0;
        check(skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[0]) == 1, "Skill insert 1");
        check(skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[3]) == 1, "Skill insert 2");
        check(skill_deck_search(sk_head, "Maestro") != NULL, "Skill search");
        check(skill_deck_delete_by_name(&sk_head, &sk_tail, "Swinging Maestro", &refund) == 1, "Skill exact delete");
        check(refund == BUYABLE_SKILLS[0].cost_sp, "Skill delete SP refund");
        check(skill_deck_count(sk_head) == 1, "Skill count after delete");
        skill_deck_free(&sk_head, &sk_tail);
    }

    /* Green skill conditional gating & non-repeating telemetry notes */
    {
        RacerConfig gcfg[2];
        RaceResult gres_firm, gres_heavy;
        int s, event_ticks = 0;
        memset(gcfg, 0, sizeof(gcfg));
        gcfg[0].card = GLOBAL_ROSTER[4];
        gcfg[0].style = STYLE_PACE;
        gcfg[0].mood = MOOD_NORMAL;
        gcfg[0].unique_level = 4;
        gcfg[0].is_player = 1;
        gcfg[0].stats.spd = 1000; gcfg[0].stats.sta = 1000;
        gcfg[0].stats.pwr = 900;  gcfg[0].stats.gut = 600; gcfg[0].stats.wit = 700;
        gcfg[0].skill_count = 1;
        gcfg[0].skills[0] = BUYABLE_SKILLS[18]; /* Firm Conditions */
        gcfg[1] = gcfg[0];
        gcfg[1].is_player = 0;

        uma_rng_seed(99u);
        simulate_race(gcfg, 2, 11, GROUND_FIRM, 0, NULL, NULL, NULL, &gres_firm);
        uma_rng_seed(99u);
        simulate_race(gcfg, 2, 11, GROUND_HEAVY, 0, NULL, NULL, NULL, &gres_heavy);
        check(gres_firm.display_times[0] != gres_heavy.display_times[0],
              "Ground & green condition affect finish time");
        for (s = 0; s < gres_firm.sample_count; s++) {
            if (gres_firm.samples[s].event_note[0] != '\0') {
                event_ticks++;
            }
        }
        check(event_ticks <= 2 && gres_firm.sample_count > 10,
              "Telemetry CSV clears stale event notes after sampling");
    }

    /* DLL History Undo/Redo */
    memset(&s1, 0, sizeof(s1)); s1.turn = 1;
    memset(&s2, 0, sizeof(s2)); s2.turn = 2;
    memset(&s3, 0, sizeof(s3)); s3.turn = 3;
    history_push(&h_head, &h_cur, &s1);
    history_push(&h_head, &h_cur, &s2);
    check(history_undo(&h_cur) == 1 && h_cur->turn == 1, "History undo");
    check(history_redo(&h_cur) == 1 && h_cur->turn == 2, "History redo");
    history_undo(&h_cur);
    history_push(&h_head, &h_cur, &s3);
    check(history_search_turn(h_head, 2) == NULL, "History branch overwrite frees forward nodes");
    history_free(&h_head, &h_cur);

    /* CLL Calendar */
    calendar_init_default(&c_tail, &c_cur);
    check(c_tail != NULL && c_cur != NULL, "Calendar init");
    calendar_insert(&c_tail, 0, 3, "Test Sprint", 1, "Mock Sprint");
    check(calendar_search(c_tail, "Mock Sprint") != NULL, "Calendar search");
    check(calendar_delete_by_name(&c_tail, &c_cur, "Mock Sprint") == 1, "Calendar delete");
    calendar_free(&c_tail, &c_cur);
}

int main(void) {
    uma_rng_seed(42u);
    printf("Running UMABELLI automated engine tests...\n");
    test_math_helpers();
    test_roster_invariants();
    test_all_courses_simulation();
    test_lists_and_recursion();

    printf("Passed: %d | Failed: %d | Live allocations: %d\n",
           g_pass, g_fail, uma_mem_live_count());
    check(uma_mem_live_count() == 0, "Zero memory leaks");
    return (g_fail == 0 && uma_mem_live_count() == 0) ? 0 : 1;
}
