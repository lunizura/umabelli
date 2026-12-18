#include "career.h"
#include "hud.h"
#include "lists.h"
#include "math_util.h"
#include "physics.h"
#include "roster.h"
#include "scenario.h"
#include "support.h"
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

static void test_edge_cases_and_serialization(void) {
    char tbuf[16];
    VeteranNode *hof = NULL;
    VeteranNode v;
    int next_uid = 1;
    RaceResult r1, r2;
    RacerConfig cfg[2];
    SkillNode *sk_head = NULL;
    SkillNode *sk_tail = NULL;
    TurnSnapshotNode *h_head = NULL;
    TurnSnapshotNode *h_cur = NULL;
    TurnSnapshotNode snap;
    CalendarNode *c_tail = NULL;
    CalendarNode *c_cur = NULL;
    FILE *fp;
    char line[256];
    int found_escaped = 0;

    /* format_race_time rounding boundaries */
    format_race_time(0.0, tbuf, (int)sizeof(tbuf));
    check(strcmp(tbuf, "0:00.00") == 0, "format_race_time(0.0)");
    format_race_time(-5.0, tbuf, (int)sizeof(tbuf));
    check(strcmp(tbuf, "0:00.00") == 0, "format_race_time(-5.0)");
    format_race_time(59.996, tbuf, (int)sizeof(tbuf));
    check(strcmp(tbuf, "1:00.00") == 0, "format_race_time(59.996) carries to next minute");
    format_race_time(119.999, tbuf, (int)sizeof(tbuf));
    check(strcmp(tbuf, "2:00.00") == 0, "format_race_time(119.999) carries to 2:00.00");

    /* Math edge cases */
    check(uma_sqrt(-4.0) == 0.0, "uma_sqrt(-4) == 0");
    check(uma_pow(0.0, 0.0) == 1.0, "uma_pow(0, 0) == 1");
    check(uma_clamp(15.0, 0.0, 10.0) == 10.0, "uma_clamp hi");
    check(uma_clamp(-3.0, 0.0, 10.0) == 0.0, "uma_clamp lo");

    /* HoF pipe delimiter sanitization */
    memset(&v, 0, sizeof(v));
    v.uid = 1;
    v.card_id = 999999;
    strncpy(v.name, "Pipe|Runner", sizeof(v.name) - 1);
    strncpy(v.title, "[Cut|Title]", sizeof(v.title) - 1);
    v.final_stats.spd = 1200; v.final_stats.sta = 1000;
    v.final_stats.pwr = 1100; v.final_stats.gut = 700; v.final_stats.wit = 800;
    v.rating = 14000;
    strncpy(v.rank_grade, "S+", sizeof(v.rank_grade) - 1);
    v.blue_spark_stat = 0; v.blue_spark_stars = 3;
    hof_insert(&hof, &v);
    check(hof_save_to_file(hof, "test_hof_pipe_tmp.txt") == 1, "HoF pipe save");
    hof_free(&hof);
    check(hof_load_from_file(&hof, &next_uid, "test_hof_pipe_tmp.txt") == 1, "HoF pipe reload count");
    remove("test_hof_pipe_tmp.txt");
    check(hof != NULL && strcmp(hof->name, "Pipe/Runner") == 0, "HoF pipe sanitized in name");
    check(hof != NULL && strcmp(hof->title, "[Cut/Title]") == 0, "HoF pipe sanitized in title");
    hof_free(&hof);

    /* CSV quote escaping */
    memset(&r1, 0, sizeof(r1));
    r1.sample_count = 1;
    r1.samples[0].sim_time = 1.25;
    r1.samples[0].phase = 1;
    r1.samples[0].dist_m = 25.0;
    r1.samples[0].speed = 20.0;
    r1.samples[0].hp_pct = 98.5;
    strncpy(r1.samples[0].event_note, "Skill \"Apex\" fired", sizeof(r1.samples[0].event_note) - 1);
    check(telemetry_export_race_csv(&r1, "test_csv_tmp.csv") == 1, "CSV export with quotes");
    fp = fopen("test_csv_tmp.csv", "r");
    if (fp != NULL) {
        while (fgets(line, (int)sizeof(line), fp) != NULL) {
            if (strstr(line, "\"Skill \"\"Apex\"\" fired\"") != NULL) {
                found_escaped = 1;
            }
        }
        fclose(fp);
    }
    remove("test_csv_tmp.csv");
    check(found_escaped == 1, "CSV escapes double quotes per RFC 4180");

    /* Empty/NULL query must NOT delete list entries */
    skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[0]);
    check(skill_deck_delete_by_name(&sk_head, &sk_tail, "", NULL) == 0, "Skill delete ignores empty query");
    check(skill_deck_delete_by_name(&sk_head, &sk_tail, NULL, NULL) == 0, "Skill delete ignores NULL query");
    check(skill_deck_count(sk_head) == 1, "Skill deck untouched after empty delete");
    skill_deck_free(&sk_head, &sk_tail);

    calendar_insert(&c_tail, 0, 3, "Solo", 1, "Solo Cup");
    c_cur = c_tail;
    check(calendar_delete_by_name(&c_tail, &c_cur, "") == 0, "Calendar delete ignores empty query");
    check(calendar_delete_by_name(&c_tail, &c_cur, NULL) == 0, "Calendar delete ignores NULL query");
    check(calendar_delete_by_name(&c_tail, &c_cur, "Solo Cup") == 1, "Calendar delete single node");
    check(c_tail == NULL && c_cur == NULL, "Calendar tail/cur NULL after deleting sole node");

    /* history_push when head != NULL && cur == NULL must not leak */
    memset(&snap, 0, sizeof(snap));
    snap.turn = 1;
    history_push(&h_head, &h_cur, &snap);
    h_cur = NULL;
    snap.turn = 2;
    history_push(&h_head, &h_cur, &snap);
    history_free(&h_head, &h_cur);

    /* Simulation determinism and bounds/NULL guards */
    simulate_race(NULL, 2, 0, GROUND_FIRM, 0, NULL, NULL, NULL, NULL);
    run_monte_carlo_forecast(NULL, 2, 0, GROUND_FIRM, 0, 5, NULL);
    memset(cfg, 0, sizeof(cfg));
    cfg[0].card = GLOBAL_ROSTER[0];
    cfg[0].style = roster_best_style(&cfg[0].card);
    cfg[0].mood = MOOD_GREAT;
    cfg[0].unique_level = 4;
    cfg[0].is_player = 1;
    cfg[0].stats.spd = 1000; cfg[0].stats.sta = 1000;
    cfg[0].stats.pwr = 900;  cfg[0].stats.gut = 600; cfg[0].stats.wit = 700;
    cfg[1] = cfg[0];
    cfg[1].is_player = 0;

    uma_rng_seed(777u);
    simulate_race(cfg, 2, 5, GROUND_GOOD, 0, NULL, NULL, NULL, &r1);
    uma_rng_seed(777u);
    simulate_race(cfg, 2, 5, GROUND_GOOD, 0, NULL, NULL, NULL, &r2);
    check(r1.display_times[0] == r2.display_times[0] && r1.display_times[1] == r2.display_times[1],
          "Simulation is deterministic for identical seed");
    check(r1.order[0] == r2.order[0], "Simulation finish order is deterministic");

    /* Out-of-range course_idx clamps safely to 0 */
    simulate_race(cfg, 2, 999, GROUND_FIRM, 0, NULL, NULL, NULL, &r1);
    check(r1.course_idx == 0, "Out-of-range course_idx clamps to 0");

    /* Non-finite and extreme numeric guards (no UB or infinite loop) */
    {
        volatile double huge = 1e308;
        double pos_inf = huge * huge;
        double nan_v = pos_inf - pos_inf;
        HudConfig hcfg;
        RacerState dummy_runner;
        RaceResult empty_res;

        format_race_time(nan_v, tbuf, (int)sizeof(tbuf));
        check(strcmp(tbuf, "0:00.00") == 0, "format_race_time(NaN) == 0:00.00");
        format_race_time(pos_inf, tbuf, (int)sizeof(tbuf));
        check(tbuf[0] != '\0', "format_race_time(+Inf) clamps without UB");
        format_race_time(1e30, tbuf, (int)sizeof(tbuf));
        check(strcmp(tbuf, "9999:59.99") == 0, "format_race_time(1e30) clamps to max");

        check(uma_sqrt(nan_v) == 0.0, "uma_sqrt(NaN) == 0");
        check(uma_ln(pos_inf) > 1e20, "uma_ln(+Inf) returns without hanging");
        check(uma_ln(nan_v) < -1e20, "uma_ln(NaN) returns safely");
        check(uma_exp(nan_v) == 0.0, "uma_exp(NaN) == 0");

        /* Telemetry exporter NULL/empty/bounds guards */
        memset(&empty_res, 0, sizeof(empty_res));
        check(telemetry_export_race_csv(NULL, "test_bad.csv") == 0, "CSV rejects NULL res");
        check(telemetry_export_race_csv(&r1, NULL) == 0, "CSV rejects NULL path");
        check(telemetry_export_race_csv(&r1, "") == 0, "CSV rejects empty path");
        check(telemetry_export_report_txt(NULL, "test_bad.txt") == 0, "Report rejects NULL res");
        check(telemetry_export_report_txt(&empty_res, "test_bad.txt") == 0, "Report rejects 0 runners");
        check(telemetry_export_report_txt(&r1, "") == 0, "Report rejects empty path");

        /* HUD NULL/bounds guards (must not dereference NULL cfg before check) */
        hcfg.palette = PAL_PLAIN;
        hcfg.playback = PLAY_STEP;
        hcfg.ascii_mode = 1;
        memset(&dummy_runner, 0, sizeof(dummy_runner));
        dummy_runner.cfg = &cfg[0];
        hud_render_race_frame(0, 0.0, NULL, 0, &G1_COURSES[0], NULL, NULL, NULL);
        hud_render_race_frame(0, 0.0, &dummy_runner, 1, NULL, NULL, NULL, &hcfg);
        hud_render_race_results(NULL, &r1, NULL);
        hud_render_race_results(&hcfg, &empty_res, NULL);
        check(1, "HUD NULL/bounds guards returned without crashing");
    }
}

static void test_support_card_system(void) {
    int i, j, t;
    SupportSlot deck[SUPPORT_CARD_COUNT];
    SupportEffStats eff;
    TrainingOutcome out;
    char err[128];
    int grid[5][SUPPORT_CARD_COUNT];
    int hgrid[5][SUPPORT_CARD_COUNT];
    int growth_zero[5] = { 0, 0, 0, 0, 0 };
    int growth_20[5] = { 20, 0, 0, 0, 0 };
    SkillNode *sk_head = NULL;
    SkillNode *sk_tail = NULL;

    check(SUPPORT_CATALOG_COUNT == 22, "SUPPORT_CATALOG_COUNT == 22");
    check(support_rarity_min_level(SUP_RARITY_R) == 20 && support_rarity_max_level(SUP_RARITY_R) == 40,
          "R level range 20..40");
    check(support_rarity_min_level(SUP_RARITY_SR) == 25 && support_rarity_max_level(SUP_RARITY_SR) == 45,
          "SR level range 25..45");
    check(support_rarity_min_level(SUP_RARITY_SSR) == 30 && support_rarity_max_level(SUP_RARITY_SSR) == 50,
          "SSR level range 30..50");

    for (i = 0; i < SUPPORT_CATALOG_COUNT; i++) {
        const SupportCardSpec *sp = &SUPPORT_CATALOG[i];
        check(sp->id > 0 && sp->char_id > 0, "support card valid id/char_id");
        for (j = i + 1; j < SUPPORT_CATALOG_COUNT; j++) {
            check(sp->id != SUPPORT_CATALOG[j].id, "support card unique id");
        }
        for (j = 0; j < SUPPORT_MAX_HINTS; j++) {
            if (sp->hint_skill_ids[j] > 0) {
                check(find_buyable_skill_by_id(sp->hint_skill_ids[j]) != NULL,
                      "support hint skill id exists");
            }
        }
    }

    /* Deck validation & duplicate char_id rules */
    support_build_default_deck(deck, 100701, SCEN_URA); /* Gold Ship */
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 1, "valid default deck for Gold Ship");
    check(support_deck_validate(deck, 999901, err, sizeof(err)) == 1, "valid default deck for custom uma 999901");
    check(support_deck_validate(deck, 106801, err, sizeof(err)) == 0, "rejects trainee Kitasan Black duplicate");
    check(support_deck_validate(deck, 106802, err, sizeof(err)) == 0, "rejects alt trainee Kitasan Black duplicate");

    /* Default deck auto-swaps around trainee conflicts */
    support_build_default_deck(deck, 106801, SCEN_URA);
    check(support_deck_validate(deck, 106801, err, sizeof(err)) == 1, "default deck avoids Kitasan trainee conflict");
    support_build_default_deck(deck, 104501, SCEN_UNITY_CUP);
    check(support_deck_validate(deck, 104501, err, sizeof(err)) == 1, "default deck avoids Super Creek conflict");

    /* Rejects duplicate char_id across different rarities (SSR + R) */
    support_build_default_deck(deck, 100701, SCEN_URA);
    deck[1].catalog_idx = 21; /* R Kitasan Black alongside SSR Kitasan Black */
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 0, "rejects SSR + R Kitasan Black duplicate");
    deck[1].catalog_idx = 8;  /* SSR Riko */
    deck[2].catalog_idx = 20; /* R Riko */
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 0, "rejects SSR + R Riko duplicate");
    deck[1].catalog_idx = -1;
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 0, "rejects negative catalog_idx");
    deck[1].catalog_idx = 99;
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 0, "rejects out-of-range catalog_idx");
    support_build_default_deck(deck, 100701, SCEN_URA);
    deck[0].limit_break = 5;
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 0, "rejects limit_break > 4");
    deck[0].limit_break = -1;
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 0, "rejects limit_break < 0");

    /* Same-card unique stacking & exact MLB numbers */
    support_build_default_deck(deck, 100701, SCEN_URA);
    support_calc_effective(&deck[0], NULL, 0, &eff); /* MLB Kitasan Black */
    check(eff.train_eff + eff.uniq_train_eff == 15, "Kitasan TE additive 10+5=15%");
    check(uma_fabs(support_specialty_weight(&SUPPORT_CATALOG[0], &eff) - 216.0) < 1e-6,
          "Kitasan SP weight (100+80)*1.20 = 216");
    support_calc_effective(&deck[2], NULL, 0, &eff); /* MLB Super Creek */
    check(uma_fabs((1.0 + eff.friend_bonus / 100.0) * (1.0 + eff.uniq_friend_bonus / 100.0) - 1.375) < 1e-6,
          "Super Creek FB multiplicative 1.25*1.10 = 1.375");
    support_calc_effective(&deck[4], NULL, 0, &eff); /* MLB Fine Motion */
    check(uma_fabs((1.0 + eff.friend_bonus / 100.0) * (1.0 + eff.uniq_friend_bonus / 100.0) - 1.375) < 1e-6,
          "Fine Motion FB multiplicative 1.25*1.10 = 1.375");
    check(eff.init_bond == 15, "Fine Motion init bond 15 from unique");

    /* Conditional unique: Mejiro Ramonu (+4% TE per Speed skill, max +20%) */
    {
        SupportSlot ram;
        memset(&ram, 0, sizeof(ram));
        ram.catalog_idx = 6; ram.limit_break = 4; ram.level = 50;
        support_calc_effective(&ram, sk_head, 0, &eff);
        check(eff.uniq_train_eff == 0, "Ramonu +0% TE with 0 speed skills");
        skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[3]);  /* EFF_TGT_SPD */
        skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[4]);  /* EFF_TGT_SPD */
        skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[0]);  /* EFF_REC_HP (not speed) */
        support_calc_effective(&ram, sk_head, 0, &eff);
        check(eff.uniq_train_eff == 8, "Ramonu +8% TE with 2 speed skills (ignores recovery)");
        skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[11]); /* EFF_TGT_SPD */
        skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[12]); /* EFF_TGT_SPD */
        skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[15]); /* EFF_TGT_SPD */
        skill_deck_insert(&sk_head, &sk_tail, &BUYABLE_SKILLS[16]); /* EFF_TGT_SPD (6th) */
        support_calc_effective(&ram, sk_head, 0, &eff);
        check(eff.uniq_train_eff == 20, "Ramonu caps at +20% TE with 6 speed skills");
        skill_deck_free(&sk_head, &sk_tail);
    }

    /* Conditional unique: Light Hello (+30% ECR only during friendship) */
    {
        SupportSlot lh;
        memset(&lh, 0, sizeof(lh));
        lh.catalog_idx = 9; lh.limit_break = 4; lh.level = 50;
        support_calc_effective(&lh, NULL, 0, &eff);
        check(eff.ecr == 10, "Light Hello 10% ECR outside friendship");
        support_calc_effective(&lh, NULL, 1, &eff);
        check(eff.ecr == 40, "Light Hello 40% ECR during friendship");
    }

    /* Conditional unique: Progenitors (+10% FB, +15% Mood, +1 SP only when bond == 100) */
    {
        SupportSlot pg;
        memset(&pg, 0, sizeof(pg));
        pg.catalog_idx = 10; pg.limit_break = 4; pg.level = 50; pg.bond = 99;
        support_calc_effective(&pg, NULL, 0, &eff);
        check(eff.uniq_friend_bonus == 0 && eff.mood_eff == 0 && eff.sp_bonus == 0,
              "Progenitors unique inactive at bond 99");
        pg.bond = 100;
        support_calc_effective(&pg, NULL, 0, &eff);
        check(eff.uniq_friend_bonus == 10 && eff.mood_eff == 15 && eff.sp_bonus == 1,
              "Progenitors unique active at bond 100");
    }

    /* Exact training formula + SP bonus + failure protection + ECR + Wit recovery */
    {
        const int (*cgrid)[SUPPORT_CARD_COUNT] = (const int (*)[SUPPORT_CARD_COUNT])grid;
        const int *ura_spd1 = scenario_training_row(scenario_get(SCEN_URA), 0, 1, 0);
        const int *ura_wit1 = scenario_training_row(scenario_get(SCEN_URA), 4, 1, 0);
        memset(grid, 0, sizeof(grid));
        /* Place MLB Kitasan (slot 0, bond 80 -> rainbow) on Speed */
        deck[0].bond = 80;
        grid[0][0] = 1;
        /* Base SPD=11, PWR=6+1=7, SP=4, EN=-21.
         * Great mood (+0.20 * 1.30 = 0.26 -> 1.26), FB=1.25, TE=1.15, N=1 (1.05), Growth=1.20 (SPD).
         * SPD: 11 * 1.25 * 1.26 * 1.15 * 1.05 * 1.20 = 25.111... -> 25
         * SP:  4 * 1.25 * 1.26 * 1.15 * 1.05 = 7.607... -> 7
         */
        support_calc_training(deck, cgrid, NULL, 0, ura_spd1, growth_20, 0.20, 1.0, 20, 0, 0, 0, 0, &out);
        check(out.rainbow_count == 1 && out.stat_gain[0] == 25, "Exact training SPD gain with Kitasan rainbow");
        check(out.sp_gain == 7, "SP gain receives training multipliers");

        /* Failure protection & ECR with Tazuna (slot 5: FP 30+10=40, ECR 25+5=30) */
        grid[0][5] = 1;
        support_calc_training(deck, cgrid, NULL, 0, ura_spd1, growth_zero, 0.0, 1.0, 35, 0, 0, 0, 0, &out);
        /* 35 - floor(35 * 40 / 100) = 35 - 14 = 21 */
        check(out.final_fail_pct == 21, "Failure protection exact integer floor");
        /* 21 * (100 - 30) / 100 = 14 -> -14 EN */
        check(out.energy_delta == -14, "ECR exact integer reduction on non-Wit");

        /* Wit friendship recovery: Fine Motion (slot 4, bond 80, wit_friend_rec=5) -> +5 + 5 = +10 EN */
        memset(grid, 0, sizeof(grid));
        deck[4].bond = 80;
        grid[4][4] = 1;
        support_calc_training(deck, cgrid, NULL, 4, ura_wit1, growth_zero, 0.0, 1.0, 0, 0, 0, 0, 0, &out);
        check(out.energy_delta == 10, "Wit friendship recovery adds +5 EN");

        /* Single-training cap: 100 standard, 280 quick */
        {
            int huge_row[7] = { 90, 0, 0, 0, 0, 90, -20 };
            memset(grid, 0, sizeof(grid));
            grid[0][0] = 1;
            support_calc_training(deck, cgrid, NULL, 0, huge_row, growth_20, 0.20, 1.0, 0, 0, 0, 0, 0, &out);
            check(out.stat_gain[0] == 100, "Standard single-training cap == 100");
            support_calc_training(deck, cgrid, NULL, 0, huge_row, growth_20, 0.20, 2.8, 0, 0, 0, 0, 0, &out);
            check(out.stat_gain[0] == 280, "Quick mode single-training cap scales to 280");
        }
    }

    /* Over-1200 halving & clamping */
    check(support_apply_stat_gain(500, 25, 1400) == 525, "Below 1200 unchanged");
    check(support_apply_stat_gain(1190, 30, 1400) == 1210, "Crossing 1200 halves overflow");
    check(support_apply_stat_gain(1250, 31, 1400) == 1265, "Above 1200 halves rounded down");
    check(support_apply_stat_gain(1395, 40, 1400) == 1400, "Clamps at scenario cap");
    check(support_apply_stat_gain(1995, 40, 2500) == 2000, "Clamps at STAT_HARD_CAP 2000");
    check(support_apply_stat_gain(1250, -10, 1400) == 1240, "Negative penalty not halved");

    /* Placement invariants & Kitasan Black Speed rate (~32.43%) */
    {
        int kita_spd = 0;
        int max_per_fac = 0;
        int trials = 3000;
        support_build_default_deck(deck, 100701, SCEN_URA);
        uma_rng_seed(2026u);
        for (t = 0; t < trials; t++) {
            int f;
            support_roll_placement(deck, grid, hgrid, 0);
            if (grid[0][0]) kita_spd++;
            for (f = 0; f < 5; f++) {
                int cnt = 0;
                for (i = 0; i < SUPPORT_CARD_COUNT; i++) cnt += grid[f][i];
                if (cnt > max_per_fac) max_per_fac = cnt;
            }
        }
        check(max_per_fac <= SUPPORT_MAX_PER_FAC, "Placement never exceeds 5 cards per facility");
        check(kita_spd >= 840 && kita_spd <= 1110, "MLB Kitasan Speed placement rate near 32.43%");
    }

    /* Hints, bond, and Race Bonus vs Fan Bonus separation */
    check(support_hint_discount_pct(0) == 0 && support_hint_discount_pct(1) == 10 &&
          support_hint_discount_pct(2) == 20 && support_hint_discount_pct(3) == 30 &&
          support_hint_discount_pct(4) == 35 && support_hint_discount_pct(5) == 40,
          "Hint discounts 0/10/20/30/35/40%");
    check(support_discounted_cost(180, 5) == 108, "180 SP skill with Lv5 hint costs 108 SP");
    check(support_bond_gain(0, 0) == 7 && support_bond_gain(1, 0) == 12 &&
          support_bond_gain(1, 1) == 14, "Bond gain +7 / +12 hint / +14 hint+Charming");
    check(support_apply_race_bonus(100, 35) == 135, "Race bonus applies to stats/SP");
    check(support_apply_fan_bonus(10000, 50) == 15000, "Fan bonus applies to fans");
}

static void test_scenario_mechanics(void) {
    const ScenarioSpec *ura = scenario_get(SCEN_URA);
    const ScenarioSpec *uni = scenario_get(SCEN_UNITY_CUP);
    const ScenarioSpec *gm = scenario_get(SCEN_GRANDMASTERS);
    GrandmastersState gms;
    int energy = 70;
    MoodLevel mood = MOOD_BAD;
    int was_tie = 0;
    int i;

    check(ura->base_caps.spd == 1400 && ura->base_caps.wit == 1400, "URA caps 1400");
    check(uni->base_caps.spd == 1300 && uni->base_caps.wit == 1800, "Unity Cup caps 1300/1800 Wit");
    check(gm->base_caps.spd == 1500 && gm->base_caps.sta == 1400 &&
          gm->base_caps.pwr == 1500 && gm->base_caps.gut == 1300 && gm->base_caps.wit == 1300,
          "Grandmasters caps 1500/1400/1500/1300/1300");

    check(ura->train_table[0][0][0] == 11 && ura->train_table[0][0][6] == -21, "URA Speed Lv1 exact");
    check(uni->train_table[0][0][0] == 8 && uni->train_table[0][0][6] == -19, "Unity Speed Lv1 exact");
    check(gm->train_table[0][0][0] == 10 && gm->train_table[0][0][6] == -19, "GM Speed Lv1 exact");

    /* Unity Cup team-stat facility thresholds */
    check(unity_facility_level_for_stat(199) == 1 && unity_facility_level_for_stat(200) == 2 &&
          unity_facility_level_for_stat(339) == 2 && unity_facility_level_for_stat(340) == 3 &&
          unity_facility_level_for_stat(509) == 3 && unity_facility_level_for_stat(510) == 4 &&
          unity_facility_level_for_stat(609) == 4 && unity_facility_level_for_stat(610) == 5,
          "Unity Cup facility levels follow team stat rank thresholds");

    /* Grandmasters Slot #1 / Slot #5 Rule */
    {
        int lock_tab[8] = { GM_DARLEY, GM_GODOLPHIN, GM_GODOLPHIN, GM_GODOLPHIN,
                            GM_DARLEY, GM_GODOLPHIN, GM_GODOLPHIN, GM_GODOLPHIN };
        int ign_tab[8]  = { GM_DARLEY, GM_BYERLEY, GM_BYERLEY, GM_BYERLEY,
                            GM_GODOLPHIN, GM_BYERLEY, GM_BYERLEY, GM_DARLEY };
        int tie_tab[8]  = { GM_DARLEY, GM_BYERLEY, GM_BYERLEY, GM_BYERLEY,
                            GM_GODOLPHIN, GM_BYERLEY, GM_BYERLEY, GM_BYERLEY };
        int r_cnt = 0, b_cnt = 0, y_cnt = 0;

        check(gm_resolve_tablet_goddess(lock_tab, &was_tie) == GM_DARLEY && !was_tie,
              "GM Slot #1 == Slot #5 locks in immediately");
        check(gm_resolve_tablet_goddess(ign_tab, &was_tie) == GM_DARLEY && !was_tie,
              "GM ignores 3rd color even when highest overall (2 R vs 1 B, 5 Y ignored)");

        uma_rng_seed(555u);
        for (i = 0; i < 200; i++) {
            int g = gm_resolve_tablet_goddess(tie_tab, &was_tie);
            if (g == GM_DARLEY) r_cnt++;
            else if (g == GM_GODOLPHIN) b_cnt++;
            else y_cnt++;
        }
        check(r_cnt > 50 && b_cnt > 50 && y_cnt == 0,
              "GM Slot #1/#5 tie breaks 50/50 and never picks 3rd color");
    }

    /* Grandmasters Darley Arabian Divine Wisdom */
    gm_init(&gms);
    gms.wisdom_ready = GM_DARLEY;
    check(gm_activate_wisdom(&gms, &energy, &mood) == GM_DARLEY, "GM activate Darley Arabian");
    check(energy == 100 && mood == MOOD_GREAT && gms.insight_lv[GM_DARLEY] == 1,
          "Darley Arabian +50 EN (clamped), Mood Great, Insight Lv1");
    check(gms.active_wisdom == GM_DARLEY && gms.wisdom_ready == GM_NONE,
          "Darley Arabian active and ready cleared");
    check(gm_milestone_for_turn(24, 78) == 0 && gm_milestone_for_turn(48, 78) == 1 &&
          gm_milestone_for_turn(72, 78) == 2 && gm_milestone_for_turn(77, 78) == 3,
          "GM milestones at 24/48/72/77 (5 turns after SWBC)");

    /* Grandmasters Byerley Turk forces rainbow on off-specialty/low-bond card */
    {
        SupportSlot deck[SUPPORT_CARD_COUNT];
        int grid[5][SUPPORT_CARD_COUNT];
        const int (*cgrid)[SUPPORT_CARD_COUNT] = (const int (*)[SUPPORT_CARD_COUNT])grid;
        int growth_z[5] = { 0, 0, 0, 0, 0 };
        TrainingOutcome out_no, out_by;
        const int *row = scenario_training_row(gm, 1, 1, 0); /* Stamina */
        support_build_default_deck(deck, 100701, SCEN_GRANDMASTERS);
        memset(grid, 0, sizeof(grid));
        deck[0].bond = 10; /* Low-bond SPD Kitasan on STA facility */
        grid[1][0] = 1;
        support_calc_training(deck, cgrid, NULL, 1, row, growth_z, 0.0, 1.0, 0, 0, 0, 0, 0, &out_no);
        support_calc_training(deck, cgrid, NULL, 1, row, growth_z, 0.0, 1.0, 0, 1, 0, 0, 0, &out_by);
        check(out_no.rainbow_count == 0 && out_by.rainbow_count == 1 && out_by.stat_gain[1] > out_no.stat_gain[1],
              "Byerley Turk forces rainbow on off-specialty low-bond card");
    }

    /* gm_add_fragment fills 8 slots and triggers wisdom_ready on 8th */
    gm_init(&gms);
    for (i = 0; i < 7; i++) {
        check(gm_add_fragment(&gms, (i == 0 || i == 4) ? GM_GODOLPHIN : GM_DARLEY, &was_tie) == 0,
              "gm_add_fragment before slot 8 does not trigger");
    }
    check(gm_add_fragment(&gms, GM_DARLEY, &was_tie) == 1 && gms.wisdom_ready == GM_GODOLPHIN,
          "gm_add_fragment triggers on slot 8 with Slot #1/#5 lock-in");
}

static void test_career_snapshot_and_hazard_fixes(void) {
    CareerState cs;
    AppContext app;
    int saved_grid[5][SUPPORT_CARD_COUNT];
    int refund = 0;
    TrainingOutcome out;
    int f, s;
    BuyableSkill bought;
    HudConfig hcfg;

    memset(&app, 0, sizeof(app));
    calendar_init_default(&app.cal_tail, &app.cal_cur);
    uma_rng_seed(1234u);

    career_init_state(&cs, &GLOBAL_ROSTER[5], SCEN_UNITY_CUP, CAREER_FULL_TURNS, STYLE_END, 1);
    support_build_default_deck(cs.deck, cs.trainee.id, SCEN_UNITY_CUP);
    career_apply_deck_init_bonuses(&cs);
    check(career_roll_turn_state(&app, &cs, 0) == 1, "Initial turn 1 roll succeeds");
    career_push_snapshot(&app, &cs, "Turn 1");
    memcpy(saved_grid, cs.support_grid, sizeof(saved_grid));

    /* Unity Extreme Spirit Burst -> 0% fail rate even at 0 energy */
    cs.energy = 0;
    cs.unity.spirit_burst_ready[0] = 1;
    career_preview_training(&cs, 0, &out);
    check(out.final_fail_pct == 0, "Unity Extreme Spirit Burst forces 0% fail rate");

    /* Discounted skill purchase + Undo/Redo must refund paid SP (108), NOT catalog (180) */
    cs.skill_pts = 200;
    cs.hint_lv[3] = 5; /* Professor of Curvature: 180 SP -> 108 SP */
    bought = BUYABLE_SKILLS[3];
    bought.cost_sp = support_discounted_cost(bought.cost_sp, cs.hint_lv[3]);
    skill_deck_insert(&cs.skills_head, &cs.skills_tail, &bought);
    cs.skill_pts -= bought.cost_sp;
    career_push_snapshot(&app, &cs, "Bought discounted skill");

    /* Advance to Turn 2, then Undo back to Turn 1 discounted-skill snapshot */
    career_advance_turn_and_snapshot(&app, &cs, "Trained", 0);
    check(cs.turn == 2 && cs.last_rolled_turn == 2, "Advance rolls turn 2 before snapshot");
    check(history_undo(&cs.hist_cur) == 1, "Undo back to turn 1 skill snapshot");
    career_restore_snapshot(&app, &cs, cs.hist_cur);
    check(cs.turn == 1 && cs.last_rolled_turn == 1, "Restore preserves last_rolled_turn == turn");
    check(career_roll_turn_state(&app, &cs, 0) == 0, "Undo does NOT re-roll turn 1");
    {
        int grid_match = 1;
        for (f = 0; f < 5; f++) {
            for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
                if (cs.support_grid[f][s] != saved_grid[f][s]) grid_match = 0;
            }
        }
        check(grid_match == 1, "Undo restores exact turn 1 support_grid");
    }
    check(skill_deck_delete_by_name(&cs.skills_head, &cs.skills_tail, "Professor of Curvature", &refund) == 1,
          "Delete discounted skill after Undo");
    check(refund == 108, "Refund after Undo/Redo equals exact paid SP (108), not full 180");

    /* Clamping outside training: caps capped at 2000, stats clamped to caps */
    {
        StatBlock over = { 2500, 1900, 1500, 0, -10 };
        StatBlock caps = { 2100, 1300, 1300, 1300, 1800 };
        support_clamp_caps(&caps);
        support_clamp_stats(&over, &caps);
        check(caps.spd == 2000 && over.spd == 2000 && over.sta == 1300 && over.gut == 1 && over.wit == 1,
              "support_clamp_caps and support_clamp_stats clamp to [1, min(cap, 2000)]");
    }

    /* HUD truncation & NULL guard with 5 rainbow+hint cards on one facility */
    hcfg.palette = PAL_PLAIN;
    hcfg.playback = PLAY_INSTANT;
    hcfg.ascii_mode = 1;
    hud_render_career_dashboard(NULL, NULL);
    memset(cs.support_grid, 0, sizeof(cs.support_grid));
    memset(cs.support_hint_grid, 0, sizeof(cs.support_hint_grid));
    for (s = 0; s < SUPPORT_MAX_PER_FAC; s++) {
        cs.deck[s].bond = 100;
        cs.support_grid[0][s] = 1;
        cs.support_hint_grid[0][s] = 1;
    }
    hud_render_career_dashboard(&hcfg, &cs);
    check(1, "HUD dashboard handles 5 rainbow+hint cards without underflow");

    skill_deck_free(&cs.skills_head, &cs.skills_tail);
    history_free(&cs.hist_head, &cs.hist_cur);
    calendar_free(&app.cal_tail, &app.cal_cur);
}

static void test_review_regression_fixes(void) {
    SupportSlot deck[SUPPORT_CARD_COUNT];
    int grid[5][SUPPORT_CARD_COUNT];
    int hgrid[5][SUPPORT_CARD_COUNT];
    const int (*cgrid)[SUPPORT_CARD_COUNT] = (const int (*)[SUPPORT_CARD_COUNT])grid;
    int growth_z[5] = { 0, 0, 0, 0, 0 };
    TrainingOutcome out, out2;
    char err[128];
    int i, sc, t, f, s;

    /* Deck validation: at most 1 borrowed support card */
    support_build_default_deck(deck, 100701, SCEN_URA);
    deck[4].is_borrow = 1;
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 0,
          "rejects deck with 2 borrowed support cards");
    deck[4].is_borrow = 0;
    deck[5].is_borrow = 0;
    check(support_deck_validate(deck, 100701, err, sizeof(err)) == 1,
          "allows deck with 0 borrowed support cards");

    /* Default deck auto-swap valid across all 118 roster entries x 3 scenarios */
    {
        int all_ok = 1;
        for (i = 0; i < ROSTER_COUNT; i++) {
            for (sc = 0; sc < SCENARIO_COUNT; sc++) {
                support_build_default_deck(deck, GLOBAL_ROSTER[i].id, (ScenarioId)sc);
                if (!support_deck_validate(deck, GLOBAL_ROSTER[i].id, NULL, 0)) {
                    all_ok = 0;
                }
            }
        }
        check(all_ok == 1, "default deck valid for all 118 roster entries x 3 scenarios");
    }

    /* Multi-card multiplicative Failure Protection (order-independent) + single-card floor */
    {
        const int *ura_spd1 = scenario_training_row(scenario_get(SCEN_URA), 0, 1, 0);
        memset(deck, 0, sizeof(deck));
        memset(grid, 0, sizeof(grid));
        /* Slot 0: MLB Tazuna (FP 30+10=40%), Slot 1: MLB Riko (FP 15+10=25%) */
        deck[0].catalog_idx = 7; deck[0].limit_break = 4; deck[0].level = 50;
        deck[1].catalog_idx = 8; deck[1].limit_break = 4; deck[1].level = 50;
        grid[0][0] = 1;
        support_calc_training(deck, cgrid, NULL, 0, ura_spd1, growth_z, 0.0, 1.0, 33, 0, 0, 0, 0, &out);
        /* 33 - floor(33 * 40 / 100) = 33 - 13 = 20 */
        check(out.final_fail_pct == 20, "single-card FP 40% on 33% -> 20%");
        grid[0][1] = 1;
        support_calc_training(deck, cgrid, NULL, 0, ura_spd1, growth_z, 0.0, 1.0, 40, 0, 0, 0, 0, &out);
        /* 1 - (0.60 * 0.75) = 0.55; 40 - floor(40 * 0.55) = 18 (not naive sum 14) */
        check(out.final_fail_pct == 18, "multi-card FP stacks multiplicatively (40%+25% on 40% -> 18%)");
        /* Order independence: swap Tazuna and Riko */
        deck[0].catalog_idx = 8;
        deck[1].catalog_idx = 7;
        support_calc_training(deck, cgrid, NULL, 0, ura_spd1, growth_z, 0.0, 1.0, 40, 0, 0, 0, 0, &out2);
        check(out.final_fail_pct == out2.final_fail_pct, "multi-card FP is order-independent");
    }

    /* Placement stress test: 6 identical-specialty SPD cards still respect max 5/facility */
    {
        static const int six_spd[SUPPORT_CARD_COUNT] = { 0, 0, 0, 0, 0, 0 };
        int max_fac = 0;
        int saw_five = 0;
        int dup_card = 0;
        memset(deck, 0, sizeof(deck));
        for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
            deck[i].catalog_idx = six_spd[i];
            deck[i].limit_break = 4;
            deck[i].level = 50;
        }
        uma_rng_seed(9001u);
        for (t = 0; t < 3000; t++) {
            support_roll_placement(deck, grid, hgrid, 0);
            for (f = 0; f < 5; f++) {
                int cnt = 0;
                for (s = 0; s < SUPPORT_CARD_COUNT; s++) cnt += grid[f][s];
                if (cnt > max_fac) max_fac = cnt;
                if (f == 0 && cnt == 5) saw_five = 1;
            }
            for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
                int seen = 0;
                for (f = 0; f < 5; f++) seen += grid[f][s];
                if (seen > 1) dup_card = 1;
            }
        }
        check(max_fac <= SUPPORT_MAX_PER_FAC && dup_card == 0,
              "6-SPD stress placement stays <= 5/fac and <= 1 fac/card");
        check(saw_five == 1, "6-SPD stress placement reaches 5-on-Speed cap without overflow");
    }

    /* support_clamp_stats handles cap <= 0 cleanly */
    {
        StatBlock st = { 500, 500, 500, 500, 500 };
        StatBlock bad_caps = { 0, -50, 1, 2000, 9999 };
        support_clamp_stats(&st, &bad_caps);
        check(st.spd == 1 && st.sta == 1 && st.pwr == 1 && st.gut == 500 && st.wit == 500,
              "support_clamp_stats guards cap <= 0 to minimum 1");
    }

    /* career_preview_training guards out-of-bounds fac_idx */
    {
        CareerState cs;
        career_init_state(&cs, &GLOBAL_ROSTER[0], SCEN_URA, CAREER_FULL_TURNS, STYLE_PACE, 0);
        out.stat_gain[0] = 999;
        career_preview_training(&cs, -1, &out);
        check(out.stat_gain[0] == 0 && uma_fabs(out.prod_rainbow - 1.0) < 1e-6,
              "career_preview_training guards fac_idx < 0");
        out.stat_gain[0] = 999;
        career_preview_training(&cs, 5, &out);
        check(out.stat_gain[0] == 0 && uma_fabs(out.prod_rainbow - 1.0) < 1e-6,
              "career_preview_training guards fac_idx >= 5");
    }

    /* career_replace_snapshot avoids Undo trap on Unity team race & GM milestone + Darley wisdom */
    {
        AppContext app;
        CareerState cs;
        int t4_spd, t5_spd, t5_cap_spd, t5_sp;
        memset(&app, 0, sizeof(app));
        hof_seed_defaults(&app.hof_head, &app.next_uid);
        calendar_init_default(&app.cal_tail, &app.cal_cur);
        uma_rng_seed(777u);

        /* Grandmasters Quick: Turn 4 -> Turn 5 (milestone 0) -> Turn 6 (April Inspiration) */
        career_init_state(&cs, &GLOBAL_ROSTER[5], SCEN_GRANDMASTERS, CAREER_QUICK_TURNS, STYLE_PACE, 0);
        support_build_default_deck(cs.deck, cs.trainee.id, SCEN_GRANDMASTERS);
        cs.parent1_uid = app.hof_head->uid;
        cs.turn = 4;
        cs.gm.wisdom_ready = GM_DARLEY;
        cs.energy = 60;
        cs.mood = MOOD_BAD;
        career_roll_turn_state(&app, &cs, 0);
        career_push_snapshot(&app, &cs, "Turn 4");
        t4_spd = cs.stats.spd;

        /* Advance to Turn 5, activate Darley before milestone, replace Turn 5 snapshot */
        career_advance_turn_and_snapshot(&app, &cs, "Turn 5 arrive", 0);
        gm_activate_wisdom(&cs.gm, &cs.energy, &cs.mood);
        cs.gm.milestone_done[0] = 1;
        cs.stats.spd += 15;
        career_replace_snapshot(&app, &cs, "GM Milestone #0");
        t5_spd = cs.stats.spd;
        t5_cap_spd = cs.stat_caps.spd;
        t5_sp = cs.skill_pts;

        /* Single Undo returns directly to Turn 4 (not trapped on Turn 5 with milestone_done==0) */
        check(history_undo(&cs.hist_cur) == 1, "Undo past GM milestone succeeds");
        career_restore_snapshot(&app, &cs, cs.hist_cur);
        check(cs.turn == 4 && cs.gm.milestone_done[0] == 0 && cs.gm.wisdom_ready == GM_DARLEY &&
              cs.gm.active_wisdom == GM_NONE && cs.stats.spd == t4_spd && cs.mood == MOOD_BAD,
              "Undo returns directly to Turn 4 pre-milestone with Darley ready");

        /* Redo restores exact Turn 5 post-milestone state with milestone_done==1 */
        check(history_redo(&cs.hist_cur) == 1, "Redo back to GM milestone succeeds");
        career_restore_snapshot(&app, &cs, cs.hist_cur);
        check(cs.turn == 5 && cs.gm.milestone_done[0] == 1 && cs.gm.active_wisdom == GM_DARLEY &&
              cs.gm.wisdom_ready == GM_NONE && cs.stats.spd == t5_spd && cs.mood == MOOD_GREAT,
              "Redo restores Turn 5 post-milestone with Darley active");

        /* Advance to Turn 6: Darley clears, April Inspiration triggers */
        career_advance_turn_and_snapshot(&app, &cs, "Turn 6 arrive", 0);
        check(cs.turn == 6 && cs.gm.active_wisdom == GM_NONE && cs.insp1_done == 1 &&
              cs.skill_pts == t5_sp + 45 && cs.stat_caps.spd >= t5_cap_spd,
              "Turn 6 clears Darley wisdom and triggers April Inspiration (+45 SP)");

        /* Undo back to Turn 5 restores insp1_done, stat_caps, and SP */
        check(history_undo(&cs.hist_cur) == 1, "Undo past April Inspiration succeeds");
        career_restore_snapshot(&app, &cs, cs.hist_cur);
        check(cs.turn == 5 && cs.insp1_done == 0 && cs.stat_caps.spd == t5_cap_spd &&
              cs.skill_pts == t5_sp && cs.gm.active_wisdom == GM_DARLEY,
              "Undo past April Inspiration restores stat_caps, SP, and active wisdom");

        /* HUD render with NIGHT OWL + CHARMING + Godolphin Barb */
        {
            HudConfig hc;
            hc.palette = PAL_PLAIN;
            hc.playback = PLAY_INSTANT;
            hc.ascii_mode = 1;
            cs.night_owl = 1;
            cs.charming = 1;
            cs.gm.active_wisdom = GM_GODOLPHIN;
            hud_render_career_dashboard(&hc, &cs);
            check(1, "HUD renders NIGHT OWL + CHARMING + Godolphin safely");
        }

        skill_deck_free(&cs.skills_head, &cs.skills_tail);
        history_free(&cs.hist_head, &cs.hist_cur);
        calendar_free(&app.cal_tail, &app.cal_cur);
        hof_free(&app.hof_head);
    }
}

int main(void) {
    uma_rng_seed(42u);
    printf("Running UMABELLI automated engine tests...\n");
    test_math_helpers();
    test_roster_invariants();
    test_all_courses_simulation();
    test_lists_and_recursion();
    test_edge_cases_and_serialization();
    test_support_card_system();
    test_scenario_mechanics();
    test_career_snapshot_and_hazard_fixes();
    test_review_regression_fixes();

    printf("Passed: %d | Failed: %d | Live allocations: %d\n",
           g_pass, g_fail, uma_mem_live_count());
    check(uma_mem_live_count() == 0, "Zero memory leaks");
    return (g_fail == 0 && uma_mem_live_count() == 0) ? 0 : 1;
}
