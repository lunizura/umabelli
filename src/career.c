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
#include <string.h>

static int pick_uma_quick_or_browse(const AppContext *app, UmaCard *out_card) {
    int mode;
    printf("\n  Select Trainee:\n");
    printf("  [1] Browse / Search All %d Global Cards\n", ROSTER_COUNT);
    printf("  [2] Quick Icons (Oguri Cap / Gold Ship / Tokai Teio / Silence Suzuka / Mr. C.B.)\n");
    printf("  [0] Cancel\n");
    mode = read_int_range("  Choice: ", 0, 2);
    if (mode == 0) {
        return 0;
    }
    if (mode == 1) {
        return roster_browse_and_pick(&app->custom_uma, app->has_custom_uma, out_card);
    }
    {
        static const int iconic_ids[5] = { 100601, 100701, 100301, 100201, 105701 };
        int i, pick;
        printf("\n");
        for (i = 0; i < 5; i++) {
            const UmaCard *u = roster_find_by_id(iconic_ids[i]);
            printf("  [%d] %-18s %-20s (Unique: %s)\n",
                   i + 1, u->name, u->title, u->unique.name);
        }
        pick = read_int_range("  Pick # (1..5): ", 1, 5);
        *out_card = *roster_find_by_id(iconic_ids[pick - 1]);
        return 1;
    }
}

static int pick_g1_course(void) {
    int i;
    printf("\n  === SELECT G1 COURSE ===\n");
    for (i = 0; i < COURSE_COUNT; i++) {
        printf("  %2d. %-34s | %4dm %-4s\n",
               i + 1, G1_COURSES[i].name, G1_COURSES[i].distance_m,
               surface_name(G1_COURSES[i].surface));
    }
    return read_int_range("  Course # (1..14): ", 1, COURSE_COUNT) - 1;
}

static void build_npc_rivals(RacerConfig *field, int n_runners, const CourseSpec *course,
                             int avg_stat_tier, int is_career_mode) {
    int used_ids[MAX_RUNNERS];
    int i, j;
    DistanceType dtype = course_distance_type(course->distance_m);

    used_ids[0] = field[0].card.id;
    for (i = 1; i < n_runners; i++) {
        int idx = -1;
        int tries;
        for (tries = 0; tries < 200; tries++) {
            int cand = uma_rand_int(0, ROSTER_COUNT - 1);
            int dup = 0;
            const UmaCard *u = &GLOBAL_ROSTER[cand];
            char sa = (course->surface == SURF_TURF) ? u->apt.turf : u->apt.dirt;
            char da = roster_distance_aptitude(u, dtype);
            for (j = 0; j < i; j++) {
                if (used_ids[j] == u->id) {
                    dup = 1;
                    break;
                }
            }
            if (!dup && aptitude_rank_value(sa) >= 5 && aptitude_rank_value(da) >= 4) {
                idx = cand;
                break;
            }
        }
        if (idx < 0) {
            int offset;
            idx = 0;
            for (offset = 0; offset < ROSTER_COUNT; offset++) {
                int cand = (i * 11 + offset) % ROSTER_COUNT;
                int dup = 0;
                for (j = 0; j < i; j++) {
                    if (used_ids[j] == GLOBAL_ROSTER[cand].id) {
                        dup = 1;
                        break;
                    }
                }
                if (!dup) {
                    idx = cand;
                    break;
                }
            }
        }
        used_ids[i] = GLOBAL_ROSTER[idx].id;
        field[i].card = GLOBAL_ROSTER[idx];
        field[i].style = roster_best_style(&field[i].card);
        field[i].mood = (MoodLevel)uma_rand_int(MOOD_NORMAL, MOOD_GOOD);
        field[i].unique_level = is_career_mode ? 3 : 4;
        field[i].is_player = 0;
        field[i].stats.spd = avg_stat_tier + uma_rand_int(-45, 35);
        field[i].stats.sta = (int)((double)course->distance_m * 0.28) + avg_stat_tier / 4 + uma_rand_int(-35, 50);
        field[i].stats.pwr = avg_stat_tier - 50 + uma_rand_int(-45, 35);
        field[i].stats.gut = avg_stat_tier / 2 + uma_rand_int(-30, 45);
        field[i].stats.wit = avg_stat_tier / 2 + uma_rand_int(-30, 50);
        field[i].skill_count = 2;
        field[i].skills[0] = BUYABLE_SKILLS[0];
        field[i].skills[1] = BUYABLE_SKILLS[4];
    }
}

void run_exhibition_race_wizard(AppContext *app) {
    UmaCard picked;
    RacerConfig field[MAX_RUNNERS];
    MonteCarloForecast mc;
    RaceResult res;
    int course_idx;
    int ground;
    int style_in;
    int mood_in;
    int tier;
    int i;

    if (!pick_uma_quick_or_browse(app, &picked)) {
        return;
    }
    course_idx = pick_g1_course();
    ground = read_int_range("  Ground (0=Firm, 1=Good, 2=Soft, 3=Heavy): ", 0, 3);
    style_in = read_int_range("  Running Style (0=Front, 1=Pace, 2=Late, 3=End, 4=Runaway): ", 0, 4);
    mood_in = read_int_range("  Mood (0=Awful, 1=Bad, 2=Normal, 3=Good, 4=Great): ", 0, 4);
    tier = read_int_range("  Stat Preset (1=Mid Career ~650, 2=URA Finalist ~950, 3=Ace ~1250): ", 1, 3);

    memset(field, 0, sizeof(field));
    field[0].card = picked;
    field[0].style = (RunningStyle)style_in;
    field[0].mood = (MoodLevel)mood_in;
    field[0].unique_level = 4;
    field[0].is_player = 1;
    {
        int base_v = (tier == 1) ? 650 : (tier == 2 ? 950 : 1250);
        field[0].stats.spd = base_v + picked.base.spd - 85;
        field[0].stats.sta = (int)((double)G1_COURSES[course_idx].distance_m * 0.30) + base_v / 4;
        field[0].stats.pwr = base_v - 40 + picked.base.pwr - 85;
        field[0].stats.gut = base_v / 2 + 60;
        field[0].stats.wit = base_v / 2 + 120;
        field[0].skill_count = 3;
        field[0].skills[0] = BUYABLE_SKILLS[0];
        field[0].skills[1] = BUYABLE_SKILLS[3];
        field[0].skills[2] = BUYABLE_SKILLS[6];
        build_npc_rivals(field, MAX_RUNNERS, &G1_COURSES[course_idx], base_v, 0);
    }

    printf("\n  Running Monte Carlo telemetry forecast (N=200 simulations)...\n");
    run_monte_carlo_forecast(field, MAX_RUNNERS, course_idx, (GroundCondition)ground, 0, 200, &mc);

    printf("  Pre-Race Forecast:\n");
    for (i = 0; i < MAX_RUNNERS; i++) {
        char tbuf[16];
        format_race_time(mc.avg_finish_time[i], tbuf, (int)sizeof(tbuf));
        printf("    L%d %c %-20.20s | Win: %5.1f%% | Top-3: %5.1f%% | Est: %s\n",
               i + 1, field[i].is_player ? '*' : ' ', field[i].card.name,
               mc.win_prob[i], mc.top3_prob[i], tbuf);
    }
    press_enter_to_continue();

    simulate_race(field, MAX_RUNNERS, course_idx, (GroundCondition)ground, 0, &mc,
                  hud_render_race_frame, &app->hud, &res);
    hud_render_race_results(&app->hud, &res, &mc);
    app->last_race = res;
    app->has_last_race = 1;
    press_enter_to_continue();
}

static int calc_base_failure_rate(const CareerState *cs, int fac_idx) {
    int en = cs->energy;
    int base_fail = 0;
    if (fac_idx == 4) {
        base_fail = (en < 25) ? (25 - en) / 2 : 0;
    } else if (en < 50) {
        base_fail = ((50 - en) * (50 - en)) / 28;
        if (base_fail > 95) base_fail = 95;
    }
    return base_fail;
}

static double training_mood_mult(MoodLevel m) {
    switch (m) {
        case MOOD_AWFUL:  return -0.20;
        case MOOD_BAD:    return -0.10;
        case MOOD_NORMAL: return  0.00;
        case MOOD_GOOD:   return  0.10;
        case MOOD_GREAT:  return  0.20;
        default:          return  0.00;
    }
}

static int is_summer_camp_turn(const CareerState *cs) {
    if (cs->max_turns == CAREER_QUICK_TURNS) {
        return (cs->turn == 8 || cs->turn == 14);
    }
    return (cs->turn >= 37 && cs->turn <= 40) || (cs->turn >= 61 && cs->turn <= 64);
}

void career_init_state(CareerState *cs, const UmaCard *trainee, ScenarioId scen_id,
                       int max_turns, RunningStyle style, int extreme_burst) {
    const ScenarioSpec *sc;
    int i;
    if (cs == NULL || trainee == NULL) return;
    sc = scenario_get(scen_id);
    memset(cs, 0, sizeof(*cs));
    cs->scenario_id = sc->id;
    cs->trainee = *trainee;
    cs->style = style;
    cs->stats = trainee->base;
    cs->stat_caps = sc->base_caps;
    support_clamp_caps(&cs->stat_caps);
    cs->energy = MAX_ENERGY;
    cs->mood = MOOD_NORMAL;
    cs->skill_pts = 120;
    cs->fans = 0;
    cs->turn = 1;
    cs->max_turns = max_turns;
    cs->last_rolled_turn = 0;
    cs->is_career_mode = 1;
    for (i = 0; i < 5; i++) {
        cs->facility_lv[i] = 1;
        cs->facility_cnt[i] = 0;
    }
    unity_init(&cs->unity, extreme_burst);
    gm_init(&cs->gm);
    if (sc->facility_follows_team_rank) {
        unity_sync_facility_levels(&cs->unity, cs->facility_lv);
    }
    support_clamp_stats(&cs->stats, &cs->stat_caps);
}

void career_apply_deck_init_bonuses(CareerState *cs) {
    int s;
    if (cs == NULL) return;
    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        SupportEffStats eff;
        support_calc_effective(&cs->deck[s], NULL, 0, &eff);
        cs->stats.spd += eff.init_stat[0];
        cs->stats.sta += eff.init_stat[1];
        cs->stats.pwr += eff.init_stat[2];
        cs->stats.gut += eff.init_stat[3];
        cs->stats.wit += eff.init_stat[4];
        cs->deck[s].bond = eff.init_bond;
        if (cs->deck[s].bond > 100) cs->deck[s].bond = 100;
    }
    support_clamp_stats(&cs->stats, &cs->stat_caps);
}

void career_apply_legacy_sparks(CareerState *cs, const VeteranNode *hof_head,
                                int is_april, StatBlock *out_applied) {
    StatBlock raw = { 0, 0, 0, 0, 0 };
    StatBlock add;
    if (cs == NULL) return;
    if (hof_head != NULL) {
        calc_pedigree_spark_recursive(hof_head, cs->parent1_uid, 0, &raw);
        calc_pedigree_spark_recursive(hof_head, cs->parent2_uid, 0, &raw);
    }
    add.spd = is_april ? (raw.spd / 2) : raw.spd;
    add.sta = is_april ? (raw.sta / 2) : raw.sta;
    add.pwr = is_april ? (raw.pwr / 2) : raw.pwr;
    add.gut = is_april ? (raw.gut / 2) : raw.gut;
    add.wit = is_april ? (raw.wit / 2) : raw.wit;

    /* Blue Sparks raise scenario stat caps up to STAT_HARD_CAP (2000). */
    cs->stat_caps.spd += add.spd;
    cs->stat_caps.sta += add.sta;
    cs->stat_caps.pwr += add.pwr;
    cs->stat_caps.gut += add.gut;
    cs->stat_caps.wit += add.wit;
    support_clamp_caps(&cs->stat_caps);

    cs->stats.spd += add.spd;
    cs->stats.sta += add.sta;
    cs->stats.pwr += add.pwr;
    cs->stats.gut += add.gut;
    cs->stats.wit += add.wit;
    support_clamp_stats(&cs->stats, &cs->stat_caps);

    if (is_april) {
        cs->skill_pts += 45;
    }
    if (out_applied != NULL) {
        *out_applied = add;
    }
}

static void career_fill_snapshot(const AppContext *app, const CareerState *cs,
                                 const char *desc, TurnSnapshotNode *snap) {
    const SkillNode *sn;
    int i, f;

    memset(snap, 0, sizeof(*snap));
    snap->turn = cs->turn;
    snap->stats = cs->stats;
    snap->stat_caps = cs->stat_caps;
    snap->energy = cs->energy;
    snap->mood = (int)cs->mood;
    snap->skill_pts = cs->skill_pts;
    snap->fans = cs->fans;
    snap->charming = cs->charming;
    snap->night_owl = cs->night_owl;
    snap->g1_wins = cs->g1_wins;
    snap->insp1_done = cs->insp1_done;
    snap->insp2_done = cs->insp2_done;
    snap->last_rolled_turn = cs->last_rolled_turn;
    snap->unity = cs->unity;
    snap->gm = cs->gm;
    snap->cal_cur_ref = (app != NULL) ? app->cal_cur : NULL;

    for (i = 0; i < 5; i++) {
        snap->facility_lv[i] = cs->facility_lv[i];
        snap->facility_cnt[i] = cs->facility_cnt[i];
    }
    for (f = 0; f < 5; f++) {
        for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
            snap->support_grid[f][i] = cs->support_grid[f][i];
            snap->support_hint_grid[f][i] = cs->support_hint_grid[f][i];
        }
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        snap->support_bonds[i] = cs->deck[i].bond;
        snap->support_date_unlocked[i] = cs->deck[i].date_unlocked;
        snap->support_dates_done[i] = cs->deck[i].dates_done;
    }
    for (i = 0; i < BUYABLE_SKILL_COUNT; i++) {
        snap->hint_lv[i] = cs->hint_lv[i];
    }
    sn = cs->skills_head;
    while (sn != NULL && snap->equipped_skill_count < MAX_EQUIPPED_SKILLS) {
        snap->equipped_skill_ids[snap->equipped_skill_count] = sn->skill.id;
        snap->equipped_skill_paid_sp[snap->equipped_skill_count] = sn->skill.cost_sp;
        snap->equipped_skill_count++;
        sn = sn->next;
    }
    if (desc != NULL) {
        snprintf(snap->action_desc, sizeof(snap->action_desc), "%.95s", desc);
    }
}

void career_push_snapshot(const AppContext *app, CareerState *cs, const char *desc) {
    TurnSnapshotNode snap;
    if (cs == NULL) return;
    career_fill_snapshot(app, cs, desc, &snap);
    history_push(&cs->hist_head, &cs->hist_cur, &snap);
}

void career_replace_snapshot(const AppContext *app, CareerState *cs, const char *desc) {
    TurnSnapshotNode snap;
    TurnSnapshotNode *prev;
    TurnSnapshotNode *next;
    if (cs == NULL) return;
    if (cs->hist_cur == NULL) {
        career_push_snapshot(app, cs, desc);
        return;
    }
    career_fill_snapshot(app, cs, desc, &snap);
    prev = cs->hist_cur->prev;
    next = cs->hist_cur->next;
    *cs->hist_cur = snap;
    cs->hist_cur->prev = prev;
    cs->hist_cur->next = next;
}

void career_restore_snapshot(AppContext *app, CareerState *cs, const TurnSnapshotNode *snap) {
    int i, f;
    if (cs == NULL || snap == NULL) return;
    cs->turn = snap->turn;
    cs->stats = snap->stats;
    cs->stat_caps = snap->stat_caps;
    cs->energy = snap->energy;
    cs->mood = (MoodLevel)snap->mood;
    cs->skill_pts = snap->skill_pts;
    cs->fans = snap->fans;
    cs->charming = snap->charming;
    cs->night_owl = snap->night_owl;
    cs->g1_wins = snap->g1_wins;
    cs->insp1_done = snap->insp1_done;
    cs->insp2_done = snap->insp2_done;
    cs->last_rolled_turn = snap->last_rolled_turn;
    cs->unity = snap->unity;
    cs->gm = snap->gm;
    if (app != NULL && snap->cal_cur_ref != NULL) {
        app->cal_cur = snap->cal_cur_ref;
    }
    for (i = 0; i < 5; i++) {
        cs->facility_lv[i] = snap->facility_lv[i];
        cs->facility_cnt[i] = snap->facility_cnt[i];
    }
    for (f = 0; f < 5; f++) {
        for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
            cs->support_grid[f][i] = snap->support_grid[f][i];
            cs->support_hint_grid[f][i] = snap->support_hint_grid[f][i];
        }
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        cs->deck[i].bond = snap->support_bonds[i];
        cs->deck[i].date_unlocked = snap->support_date_unlocked[i];
        cs->deck[i].dates_done = snap->support_dates_done[i];
    }
    for (i = 0; i < BUYABLE_SKILL_COUNT; i++) {
        cs->hint_lv[i] = snap->hint_lv[i];
    }
    skill_deck_free(&cs->skills_head, &cs->skills_tail);
    for (i = 0; i < snap->equipped_skill_count; i++) {
        const BuyableSkill *sk = find_buyable_skill_by_id(snap->equipped_skill_ids[i]);
        if (sk != NULL) {
            BuyableSkill copy = *sk;
            /* Restore exact paid SP so removing after Undo/Redo cannot refund full catalog price. */
            copy.cost_sp = snap->equipped_skill_paid_sp[i];
            skill_deck_insert(&cs->skills_head, &cs->skills_tail, &copy);
        }
    }
}

int career_roll_turn_state(const AppContext *app, CareerState *cs, int verbose) {
    int extra_hint_freq = 0;
    int insp1_turn, insp2_turn;

    if (cs == NULL || cs->turn > cs->max_turns || cs->turn == cs->last_rolled_turn) {
        return 0;
    }
    cs->last_rolled_turn = cs->turn;

    if (cs->scenario_id == SCEN_GRANDMASTERS) {
        extra_hint_freq = gm_permanent_hint_freq(&cs->gm);
    }
    support_roll_placement(cs->deck, cs->support_grid, cs->support_hint_grid, extra_hint_freq);

    if (cs->scenario_id == SCEN_UNITY_CUP) {
        unity_roll_turn(&cs->unity);
        unity_sync_facility_levels(&cs->unity, cs->facility_lv);
    } else if (cs->scenario_id == SCEN_GRANDMASTERS) {
        gm_roll_turn_fragments(&cs->gm);
    }

    if (cs->night_owl && uma_rand_int(1, 100) <= 25 && cs->mood > MOOD_AWFUL) {
        cs->mood = (MoodLevel)(cs->mood - 1);
        if (verbose) {
            printf("  [!] Night Owl penalty: Mood dropped to %s.\n", mood_name(cs->mood));
        }
    }

    insp1_turn = (cs->max_turns == CAREER_QUICK_TURNS) ? 6 : 31;
    insp2_turn = (cs->max_turns == CAREER_QUICK_TURNS) ? 12 : 55;
    if ((cs->turn == insp1_turn && !cs->insp1_done) ||
        (cs->turn == insp2_turn && !cs->insp2_done)) {
        StatBlock ap;
        if (cs->turn == insp1_turn) cs->insp1_done = 1;
        else cs->insp2_done = 1;
        career_apply_legacy_sparks(cs, (app != NULL) ? app->hof_head : NULL, 1, &ap);
        if (verbose) {
            printf("\n  *** APRIL INSPIRATION! +%d/%d/%d/%d/%d stats & caps, +45 SP ***\n",
                   ap.spd, ap.sta, ap.pwr, ap.gut, ap.wit);
        }
    }
    return 1;
}

void career_advance_turn_and_snapshot(const AppContext *app, CareerState *cs,
                                      const char *desc, int verbose) {
    if (cs == NULL) return;
    /* Grandmasters Divine Wisdom active buff lasts exactly one turn. */
    cs->gm.active_wisdom = GM_NONE;
    cs->turn++;
    /* Roll turn N+1 RNG BEFORE snapshotting so Undo/Redo never re-rolls or leaks grids. */
    career_roll_turn_state(app, cs, verbose);
    career_push_snapshot(app, cs, desc);
}

void career_preview_training(const CareerState *cs, int fac_idx, TrainingOutcome *out) {
    const ScenarioSpec *sc;
    const int *row;
    int summer, lv, use_lv6, force_all_rb, force_zero_fail;
    int extra_te = 0;
    int extra_ecr = 0;
    int growth[5];
    double mode_scale;

    if (cs == NULL || out == NULL) return;
    if (fac_idx < 0 || fac_idx >= 5) {
        memset(out, 0, sizeof(*out));
        out->prod_rainbow = 1.0;
        return;
    }
    sc = scenario_get(cs->scenario_id);
    summer = is_summer_camp_turn(cs);
    lv = summer ? 5 : cs->facility_lv[fac_idx];
    use_lv6 = (cs->scenario_id == SCEN_GRANDMASTERS && cs->gm.active_wisdom == GM_DARLEY);
    force_all_rb = (cs->scenario_id == SCEN_GRANDMASTERS && cs->gm.active_wisdom == GM_BYERLEY);
    force_zero_fail = (cs->scenario_id == SCEN_UNITY_CUP &&
                       cs->unity.extreme_burst_mode &&
                       cs->unity.spirit_burst_ready[fac_idx]);

    if (cs->scenario_id == SCEN_GRANDMASTERS) {
        extra_te = gm_permanent_train_bonus(&cs->gm);
        extra_ecr = gm_permanent_ecr(&cs->gm);
    }

    row = scenario_training_row(sc, fac_idx, lv, use_lv6);
    growth[0] = cs->trainee.growth.spd;
    growth[1] = cs->trainee.growth.sta;
    growth[2] = cs->trainee.growth.pwr;
    growth[3] = cs->trainee.growth.gut;
    growth[4] = cs->trainee.growth.wit;
    mode_scale = (cs->max_turns == CAREER_QUICK_TURNS) ? 2.8 : 1.0;

    support_calc_training(cs->deck, cs->support_grid, cs->skills_head,
                          fac_idx, row, growth, training_mood_mult(cs->mood),
                          mode_scale, calc_base_failure_rate(cs, fac_idx),
                          force_all_rb, force_zero_fail, extra_te, extra_ecr, out);
}

static int skill_index_by_id(int skill_id) {
    int i;
    for (i = 0; i < BUYABLE_SKILL_COUNT; i++) {
        if (BUYABLE_SKILLS[i].id == skill_id) return i;
    }
    return -1;
}

static void grant_hint_from_card(CareerState *cs, int slot_idx, int extra_lv, int verbose) {
    const SupportCardSpec *sp = support_slot_spec(&cs->deck[slot_idx]);
    SupportEffStats eff;
    int chosen_idx = -1;
    int i;

    if (sp == NULL) return;
    support_calc_effective(&cs->deck[slot_idx], cs->skills_head, 0, &eff);

    for (i = 0; i < SUPPORT_MAX_HINTS; i++) {
        int sidx = skill_index_by_id(sp->hint_skill_ids[i]);
        if (sidx >= 0 && cs->hint_lv[sidx] < SUPPORT_MAX_HINT_LV) {
            chosen_idx = sidx;
            break;
        }
    }
    if (chosen_idx < 0) {
        int sidx = skill_index_by_id(sp->hint_skill_ids[0]);
        if (sidx < 0) return;
        chosen_idx = sidx;
    }
    cs->hint_lv[chosen_idx] += (1 + eff.hint_lv + extra_lv);
    if (cs->hint_lv[chosen_idx] > SUPPORT_MAX_HINT_LV) {
        cs->hint_lv[chosen_idx] = SUPPORT_MAX_HINT_LV;
    }
    if (verbose) {
        printf("  [HINT!] %s -> '%s' Hint Lv.%d (-%d%% SP)\n",
               sp->name, BUYABLE_SKILLS[chosen_idx].name,
               cs->hint_lv[chosen_idx], support_hint_discount_pct(cs->hint_lv[chosen_idx]));
    }
}

static void grant_random_hint(CareerState *cs, int bonus_lv, const char *source, int verbose) {
    int idx = uma_rand_int(0, BUYABLE_SKILL_COUNT - 1);
    cs->hint_lv[idx] += bonus_lv;
    if (cs->hint_lv[idx] > SUPPORT_MAX_HINT_LV) {
        cs->hint_lv[idx] = SUPPORT_MAX_HINT_LV;
    }
    if (verbose) {
        printf("  [HINT!] %s -> '%s' Hint Lv.%d (-%d%% SP)\n",
               source, BUYABLE_SKILLS[idx].name,
               cs->hint_lv[idx], support_hint_discount_pct(cs->hint_lv[idx]));
    }
}

static void maybe_add_gm_fragment(CareerState *cs, int color, int verbose) {
    int was_tie = 0;
    if (cs->scenario_id != SCEN_GRANDMASTERS) return;
    if (gm_add_fragment(&cs->gm, color, &was_tie)) {
        if (verbose) {
            printf("  *** GRANDMASTERS TABLET FULL! Ready: %s%s ([14] Activate) ***\n",
                   gm_goddess_name(cs->gm.wisdom_ready),
                   was_tie ? " (50/50 tie-break)" : "");
        }
    }
}

static void execute_training(const AppContext *app, CareerState *cs, int fac_idx) {
    const ScenarioSpec *sc = scenario_get(cs->scenario_id);
    int summer = is_summer_camp_turn(cs);
    int lv = summer ? 5 : cs->facility_lv[fac_idx];
    int use_lv6 = (cs->scenario_id == SCEN_GRANDMASTERS && cs->gm.active_wisdom == GM_DARLEY);
    int godolphin_active = (cs->scenario_id == SCEN_GRANDMASTERS && cs->gm.active_wisdom == GM_GODOLPHIN);
    TrainingOutcome out;
    int *stat_ptrs[5];
    int caps_arr[5];
    int s, k;
    char note[96];

    stat_ptrs[0] = &cs->stats.spd; caps_arr[0] = cs->stat_caps.spd;
    stat_ptrs[1] = &cs->stats.sta; caps_arr[1] = cs->stat_caps.sta;
    stat_ptrs[2] = &cs->stats.pwr; caps_arr[2] = cs->stat_caps.pwr;
    stat_ptrs[3] = &cs->stats.gut; caps_arr[3] = cs->stat_caps.gut;
    stat_ptrs[4] = &cs->stats.wit; caps_arr[4] = cs->stat_caps.wit;

    career_preview_training(cs, fac_idx, &out);

    if (uma_rand_int(1, 100) <= out.final_fail_pct) {
        *stat_ptrs[fac_idx] = support_apply_stat_gain(*stat_ptrs[fac_idx], -10, caps_arr[fac_idx]);
        if (cs->mood > MOOD_AWFUL) {
            cs->mood = (MoodLevel)(cs->mood - 1);
        }
        printf("  [!] Training FAILED (%d%% risk)! -10 %s, Mood down.\n",
               out.final_fail_pct, stat_name(fac_idx));
        snprintf(note, sizeof(note), "Train %s FAILED", stat_name(fac_idx));
        career_advance_turn_and_snapshot(app, cs, note, 1);
        return;
    }

    for (k = 0; k < 5; k++) {
        if (out.stat_gain[k] > 0) {
            *stat_ptrs[k] = support_apply_stat_gain(*stat_ptrs[k], out.stat_gain[k], caps_arr[k]);
        }
    }
    cs->skill_pts += out.sp_gain;
    cs->energy += out.energy_delta;
    if (cs->energy < 0) cs->energy = 0;
    if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;

    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        if (cs->support_grid[fac_idx][s] > 0) {
            const SupportCardSpec *sp = support_slot_spec(&cs->deck[s]);
            int has_hint = (cs->support_hint_grid[fac_idx][s] > 0) || godolphin_active;
            int prev_bond = cs->deck[s].bond;
            cs->deck[s].bond += support_bond_gain(has_hint, cs->charming);
            if (cs->deck[s].bond > 100) cs->deck[s].bond = 100;

            if (sp != NULL && (sp->type == SUP_TYPE_FRIEND || sp->type == SUP_TYPE_GROUP) &&
                !cs->deck[s].date_unlocked && cs->deck[s].bond >= 60) {
                cs->deck[s].date_unlocked = 1;
                printf("  [+] %s Recreation Dates UNLOCKED! (Use [7] Recreation)\n", sp->name);
            }
            /* Iconic Sweep Tosho Charming status grant on bond crossing 40. */
            if (sp != NULL && sp->char_id == 1044 && !cs->charming &&
                prev_bond < 40 && cs->deck[s].bond >= 40) {
                cs->charming = 1;
                printf("  [+] Sweep Tosho event: Acquired CHARMING (+2 bond/train)!\n");
            }
            if (has_hint) {
                grant_hint_from_card(cs, s, 0, 1);
                if (godolphin_active) {
                    cs->skill_pts += 5;
                }
            }
        }
    }

    if (sc->facility_follows_team_rank) {
        int flames = cs->unity.spirit_flame[fac_idx];
        if (flames > 0) {
            cs->unity.team_stats[fac_idx] += flames * 18;
            *stat_ptrs[fac_idx] = support_apply_stat_gain(*stat_ptrs[fac_idx], flames * 4, caps_arr[fac_idx]);
            cs->skill_pts += flames * 4;
            cs->unity.burst_gauge += flames * 25;
            printf("  [UNITY] Spirit Training x%d! Team %s -> %d, Gauge %d/100\n",
                   flames, stat_name(fac_idx), cs->unity.team_stats[fac_idx], cs->unity.burst_gauge);
        }
        if (cs->unity.spirit_burst_ready[fac_idx]) {
            *stat_ptrs[fac_idx] = support_apply_stat_gain(*stat_ptrs[fac_idx], 25, caps_arr[fac_idx]);
            cs->skill_pts += 20;
            cs->unity.team_stats[fac_idx] += 35;
            cs->unity.spirit_burst_count++;
            cs->unity.burst_gauge = (cs->unity.burst_gauge >= 100) ? (cs->unity.burst_gauge - 100) : 0;
            cs->unity.spirit_burst_ready[fac_idx] = 0;
            printf("  *** SPIRIT BURST! +25 %s, +20 SP, +35 Team %s ***\n",
                   stat_name(fac_idx), stat_name(fac_idx));
            grant_random_hint(cs, cs->unity.extreme_burst_mode ? 2 : 1, "Spirit Burst", 1);
        }
        unity_sync_facility_levels(&cs->unity, cs->facility_lv);
    } else if (!summer) {
        cs->facility_cnt[fac_idx]++;
        if (cs->facility_cnt[fac_idx] >= 4 && cs->facility_lv[fac_idx] < 5) {
            cs->facility_lv[fac_idx]++;
            cs->facility_cnt[fac_idx] = 0;
        }
    }

    if (cs->scenario_id == SCEN_GRANDMASTERS) {
        maybe_add_gm_fragment(cs, cs->gm.fac_fragment[fac_idx], 1);
    }

    support_clamp_stats(&cs->stats, &cs->stat_caps);
    {
        char lv_s[24];
        if (use_lv6) {
            snprintf(lv_s, sizeof(lv_s), "Lv5+");
        } else {
            snprintf(lv_s, sizeof(lv_s), "Lv.%d", lv);
        }
        printf("  Trained %s (%s%s, %d cards%s) +%d SP | EN:%d/100\n",
               stat_name(fac_idx), lv_s, summer ? " Summer" : "", out.num_cards,
               out.rainbow_count > 0 ? " RAINBOW!" : "", out.sp_gain, cs->energy);
    }
    snprintf(note, sizeof(note), "Trained %s (%d cards)", stat_name(fac_idx), out.num_cards);
    career_advance_turn_and_snapshot(app, cs, note, 1);
}

static void execute_rest(const AppContext *app, CareerState *cs) {
    int roll;
    char note[96];
    if (is_summer_camp_turn(cs)) {
        cs->energy += 40;
        if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;
        if (cs->mood < MOOD_GREAT) cs->mood = (MoodLevel)(cs->mood + 1);
        cs->night_owl = 0;
        printf("  Summer Camp Rest & Recreation: +40 Energy, Mood up!\n");
        maybe_add_gm_fragment(cs, uma_rand_int(0, 2), 1);
        career_advance_turn_and_snapshot(app, cs, "Summer Camp Rest (+40 EN)", 1);
        return;
    }

    /* Exact URA Rest probabilities: 25% +70, 62.5% +50, 10% +30, 2.5% +30 + Night Owl */
    roll = uma_rand_int(1, 1000);
    if (roll <= 250) {
        cs->energy += 70;
        snprintf(note, sizeof(note), "Rest: Well-Rested (+70 EN)");
    } else if (roll <= 875) {
        cs->energy += 50;
        snprintf(note, sizeof(note), "Rest: Normal (+50 EN)");
    } else if (roll <= 975) {
        cs->energy += 30;
        snprintf(note, sizeof(note), "Rest: Light Sleep (+30 EN)");
    } else {
        cs->energy += 30;
        cs->night_owl = 1;
        snprintf(note, sizeof(note), "Rest: Sleep Deprived (+30 EN, Night Owl)");
    }
    if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;
    printf("  %s\n", note);
    maybe_add_gm_fragment(cs, uma_rand_int(0, 2), 1);
    career_advance_turn_and_snapshot(app, cs, note, 1);
}

static void execute_recreation(const AppContext *app, CareerState *cs) {
    int date_slots[SUPPORT_CARD_COUNT];
    int date_cnt = 0;
    int s, pick;
    char note[96];

    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        const SupportCardSpec *sp = support_slot_spec(&cs->deck[s]);
        if (sp != NULL && (sp->type == SUP_TYPE_FRIEND || sp->type == SUP_TYPE_GROUP) &&
            cs->deck[s].date_unlocked && cs->deck[s].dates_done < FRIEND_MAX_DATES) {
            date_slots[date_cnt++] = s;
        }
    }

    if (date_cnt > 0) {
        printf("\n  [0] Standard Recreation (+20 EN, Mood up, cures Night Owl)\n");
        for (s = 0; s < date_cnt; s++) {
            int idx = date_slots[s];
            const SupportCardSpec *sp = support_slot_spec(&cs->deck[idx]);
            printf("  [%d] Date: %s (%d/%d done)\n",
                   s + 1, sp->name, cs->deck[idx].dates_done, FRIEND_MAX_DATES);
        }
        pick = read_int_range("  Choice: ", 0, date_cnt);
        if (pick > 0) {
            int idx = date_slots[pick - 1];
            const SupportCardSpec *sp = support_slot_spec(&cs->deck[idx]);
            SupportEffStats eff;
            int gm_ev = (cs->scenario_id == SCEN_GRANDMASTERS) ? gm_permanent_event_eff(&cs->gm) : 0;
            int en_gain, st_gain, sp_gain;

            support_calc_effective(&cs->deck[idx], cs->skills_head, 0, &eff);
            en_gain = (25 * (100 + eff.event_rec)) / 100;
            st_gain = (8 * (100 + eff.event_eff + gm_ev)) / 100;
            sp_gain = (20 * (100 + eff.event_eff + gm_ev)) / 100;

            cs->energy += en_gain;
            if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;
            if (cs->mood < MOOD_GREAT) cs->mood = (MoodLevel)(cs->mood + 1);
            /* Date events grant raw stat gains (not training), clamped to scenario caps below. */
            if (sp->type == SUP_TYPE_GROUP) {
                cs->stats.spd += st_gain;
                cs->stats.sta += st_gain;
                cs->stats.pwr += st_gain;
            } else {
                cs->stats.spd += st_gain;
                cs->stats.wit += st_gain / 2;
            }
            cs->skill_pts += sp_gain;
            cs->deck[idx].dates_done++;
            cs->deck[idx].bond += 5;
            if (cs->deck[idx].bond > 100) cs->deck[idx].bond = 100;
            if (cs->night_owl && cs->deck[idx].dates_done >= 2) {
                cs->night_owl = 0;
            }
            support_clamp_stats(&cs->stats, &cs->stat_caps);
            snprintf(note, sizeof(note), "Date #%d: %.32s (+%d EN, +%d SP)",
                     cs->deck[idx].dates_done, sp->name, en_gain, sp_gain);
            printf("  %s\n", note);
            maybe_add_gm_fragment(cs, uma_rand_int(0, 2), 1);
            career_advance_turn_and_snapshot(app, cs, note, 1);
            return;
        }
    }

    cs->energy += 20;
    if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;
    if (cs->mood < MOOD_GREAT) cs->mood = (MoodLevel)(cs->mood + 1);
    if (cs->night_owl) {
        cs->night_owl = 0;
        printf("  Recreation cured Night Owl! Mood -> %s, EN -> %d\n",
               mood_name(cs->mood), cs->energy);
    } else {
        printf("  Recreation: Mood -> %s, EN -> %d\n", mood_name(cs->mood), cs->energy);
    }
    maybe_add_gm_fragment(cs, uma_rand_int(0, 2), 1);
    career_advance_turn_and_snapshot(app, cs, "Recreation (Mood/EN boost)", 1);
}

static void manage_skill_shop(const AppContext *app, CareerState *cs) {
    int choice;
    do {
        int i;
        printf("\n  === SKILL SHOP & EQUIPPED DECK (SP: %d) ===\n", cs->skill_pts);
        printf("  [1] Buy & Equip Skill (Insert DLL)\n");
        printf("  [2] View Equipped Skills (Forward)\n");
        printf("  [3] View Equipped Skills (Reverse)\n");
        printf("  [4] Search Equipped Skill\n");
        printf("  [5] Remove Equipped Skill (Delete DLL + Paid SP Refund)\n");
        printf("  [0] Back to Training\n");
        choice = read_int_range("  Choice: ", 0, 5);
        if (choice == 1) {
            int pick, res;
            for (i = 0; i < BUYABLE_SKILL_COUNT; i++) {
                int hlv = cs->hint_lv[i];
                int cost = support_discounted_cost(BUYABLE_SKILLS[i].cost_sp, hlv);
                if (hlv > 0) {
                    printf("  %2d. %-24s | %s | %3d SP (was %d, Hint Lv.%d -%d%%)\n",
                           i + 1, BUYABLE_SKILLS[i].name,
                           BUYABLE_SKILLS[i].is_gold ? "GOLD " : (BUYABLE_SKILLS[i].is_green ? "GREEN" : "WHITE"),
                           cost, BUYABLE_SKILLS[i].cost_sp, hlv, support_hint_discount_pct(hlv));
                } else {
                    printf("  %2d. %-24s | %s | %3d SP\n",
                           i + 1, BUYABLE_SKILLS[i].name,
                           BUYABLE_SKILLS[i].is_gold ? "GOLD " : (BUYABLE_SKILLS[i].is_green ? "GREEN" : "WHITE"),
                           cost);
                }
            }
            pick = read_int_range("  Skill # (0 to cancel): ", 0, BUYABLE_SKILL_COUNT);
            if (pick > 0) {
                int idx = pick - 1;
                const BuyableSkill *sk = &BUYABLE_SKILLS[idx];
                int paid = support_discounted_cost(sk->cost_sp, cs->hint_lv[idx]);
                if (cs->skill_pts < paid) {
                    printf("  [!] Not enough SP (%d < %d).\n", cs->skill_pts, paid);
                } else {
                    BuyableSkill bought = *sk;
                    bought.cost_sp = paid;
                    res = skill_deck_insert(&cs->skills_head, &cs->skills_tail, &bought);
                    if (res == 1) {
                        char note[96];
                        cs->skill_pts -= paid;
                        printf("  Learned '%s' for %d SP!\n", sk->name, paid);
                        snprintf(note, sizeof(note), "Learned skill: %.40s (%d SP)", sk->name, paid);
                        career_push_snapshot(app, cs, note);
                    } else if (res == 0) {
                        printf("  [!] Already learned.\n");
                    } else {
                        printf("  [!] Skill deck full (max %d).\n", MAX_EQUIPPED_SKILLS);
                    }
                }
            }
        } else if (choice == 2) {
            skill_deck_display(cs->skills_head, cs->skills_tail, 0);
        } else if (choice == 3) {
            skill_deck_display(cs->skills_head, cs->skills_tail, 1);
        } else if (choice == 4) {
            char q[48];
            SkillNode *found;
            read_nonempty_string("  Search skill name: ", q, (int)sizeof(q));
            found = skill_deck_search(cs->skills_head, q);
            printf("  %s\n", found ? found->skill.name : "Not found in equipped deck.");
        } else if (choice == 5) {
            char q[48];
            int refund = 0;
            read_nonempty_string("  Remove skill name: ", q, (int)sizeof(q));
            if (skill_deck_delete_by_name(&cs->skills_head, &cs->skills_tail, q, &refund)) {
                char note[96];
                cs->skill_pts += refund;
                printf("  Removed (+%d SP refunded).\n", refund);
                snprintf(note, sizeof(note), "Removed skill (+%d SP)", refund);
                career_push_snapshot(app, cs, note);
            } else {
                printf("  Not found.\n");
            }
        }
    } while (choice != 0);
}

static GroundCondition roll_career_ground(void) {
    int r = uma_rand_int(1, 100);
    if (r <= 70) return GROUND_FIRM;
    if (r <= 85) return GROUND_GOOD;
    if (r <= 95) return GROUND_SOFT;
    return GROUND_HEAVY;
}

static void run_career_race_event(AppContext *app, CareerState *cs, int course_idx,
                                  const char *label, int base_stat, int base_sp,
                                  int base_fans, int advance_cal, int advance_turn) {
    const CourseSpec *course = &G1_COURSES[course_idx];
    GroundCondition ground = roll_career_ground();
    RacerConfig field[MAX_RUNNERS];
    MonteCarloForecast mc;
    RaceResult res;
    SkillNode *sn = cs->skills_head;
    int pos = 1;
    int extra_rb = (cs->scenario_id == SCEN_GRANDMASTERS && cs->gm.active_wisdom == GM_DARLEY) ? 35 : 0;
    int race_bonus = support_deck_race_bonus(cs->deck, cs->skills_head, extra_rb);
    int fan_bonus = support_deck_fan_bonus(cs->deck);
    int i;

    memset(field, 0, sizeof(field));
    field[0].card = cs->trainee;
    field[0].stats = cs->stats;
    field[0].style = cs->style;
    field[0].mood = cs->mood;
    field[0].unique_level = (cs->turn > cs->max_turns / 2) ? 4 : 2;
    field[0].is_player = 1;
    while (sn != NULL && field[0].skill_count < MAX_EQUIPPED_SKILLS) {
        field[0].skills[field[0].skill_count++] = sn->skill;
        sn = sn->next;
    }

    {
        int rival_tier = (cs->stats.spd + cs->stats.pwr) / 2;
        if (rival_tier < 280) rival_tier = 280;
        build_npc_rivals(field, MAX_RUNNERS, course, rival_tier, 1);
    }

    printf("\n  Entering %s: %s (%dm %s, %s)\n",
           label, course->name, course->distance_m,
           surface_name(course->surface), ground_name(ground));
    run_monte_carlo_forecast(field, MAX_RUNNERS, course_idx, ground, 1, 200, &mc);
    printf("  Monte Carlo Win Prob: %.1f%% | Top-3: %.1f%%\n", mc.win_prob[0], mc.top3_prob[0]);
    press_enter_to_continue();

    simulate_race(field, MAX_RUNNERS, course_idx, ground, 1, &mc,
                  hud_render_race_frame, &app->hud, &res);
    hud_render_race_results(&app->hud, &res, &mc);
    app->last_race = res;
    app->has_last_race = 1;

    for (i = 0; i < MAX_RUNNERS; i++) {
        if (res.order[i] == 0) {
            pos = i + 1;
            break;
        }
    }

    if (pos == 1) {
        int st_g = support_apply_race_bonus(base_stat, race_bonus);
        int sp_g = support_apply_race_bonus(base_sp, race_bonus);
        int fn_g = support_apply_fan_bonus(base_fans, fan_bonus);
        cs->g1_wins++;
        cs->stats.spd += st_g;
        cs->stats.sta += st_g;
        cs->skill_pts += sp_g;
        cs->fans += fn_g;
        support_clamp_stats(&cs->stats, &cs->stat_caps);
        printf("  1st Place! +%d SPD/STA, +%d SP (RB +%d%%) | +%d Fans (FB +%d%%)\n",
               st_g, sp_g, race_bonus, fn_g, fan_bonus);
    } else if (pos <= 3) {
        int sp_g = support_apply_race_bonus((base_sp * 6) / 10, race_bonus);
        int fn_g = support_apply_fan_bonus((base_fans * 45) / 100, fan_bonus);
        cs->skill_pts += sp_g;
        cs->fans += fn_g;
        printf("  Podium Finish (#%d)! +%d SP (RB +%d%%) | +%d Fans (FB +%d%%)\n",
               pos, sp_g, race_bonus, fn_g, fan_bonus);
    } else {
        int sp_g = support_apply_race_bonus(base_sp / 3, race_bonus);
        int fn_g = support_apply_fan_bonus(base_fans / 5, fan_bonus);
        cs->skill_pts += sp_g;
        cs->fans += fn_g;
        printf("  Placed #%d. +%d SP (RB +%d%%) | +%d Fans (FB +%d%%)\n",
               pos, sp_g, race_bonus, fn_g, fan_bonus);
    }

    if (advance_cal) {
        calendar_advance(&app->cal_cur);
    }
    maybe_add_gm_fragment(cs, uma_rand_int(0, 2), 1);
    if (advance_turn) {
        career_advance_turn_and_snapshot(app, cs, label, 1);
    } else {
        /* Fold auto-triggered turn-arrival races (e.g. GM milestones) into the current
         * turn snapshot so Undo returns cleanly to the previous player decision point. */
        career_replace_snapshot(app, cs, label);
    }
}

static void run_unity_team_race(const AppContext *app, CareerState *cs, int round_idx) {
    int rival_tier = 140 + round_idx * 95;
    int t_arr[5] = { cs->stats.spd, cs->stats.sta, cs->stats.pwr, cs->stats.gut, cs->stats.wit };
    int wins = 0;
    int i;
    char note[96];

    printf("\n  === UNITY CUP TEAM RACE #%d (vs Rival Tier %d) ===\n", round_idx + 1, rival_tier);
    for (i = 0; i < 5; i++) {
        int ours = cs->unity.team_stats[i] + t_arr[i] / 5 + uma_rand_int(-15, 25);
        int theirs = rival_tier + uma_rand_int(-20, 20);
        int won = (ours >= theirs);
        if (won) wins++;
        printf("    Round %d (%s): Team %d vs Rival %d -> %s\n",
               i + 1, stat_name(i), ours, theirs, won ? "WIN" : "LOSS");
    }

    cs->unity.team_race_done[round_idx] = 1;
    if (wins >= 3) {
        cs->unity.team_wins++;
        for (i = 0; i < 5; i++) {
            cs->unity.team_stats[i] += 20;
        }
        cs->stats.spd += 8; cs->stats.sta += 8; cs->stats.pwr += 8;
        cs->stats.gut += 8; cs->stats.wit += 8;
        support_clamp_stats(&cs->stats, &cs->stat_caps);
        cs->skill_pts += 50;
        printf("  TEAM VICTORY (%d-5)! +20 all Team stats, +8 all trainee stats, +50 SP!\n", wins);
        snprintf(note, sizeof(note), "Unity Team Race #%d WIN (%d/5)", round_idx + 1, wins);
    } else {
        for (i = 0; i < 5; i++) {
            cs->unity.team_stats[i] += 10;
        }
        cs->skill_pts += 25;
        printf("  Team Defeat (%d-5). +10 all Team stats, +25 SP.\n", wins);
        snprintf(note, sizeof(note), "Unity Team Race #%d LOSS (%d/5)", round_idx + 1, wins);
    }
    unity_sync_facility_levels(&cs->unity, cs->facility_lv);
    career_replace_snapshot(app, cs, note);
    press_enter_to_continue();
}

static void retire_and_archive_uma(AppContext *app, CareerState *cs) {
    VeteranNode v;
    int stars;
    int sk_cnt = skill_deck_count(cs->skills_head);

    memset(&v, 0, sizeof(v));
    v.uid = app->next_uid++;
    v.card_id = cs->trainee.id;
    strncpy(v.name, cs->trainee.name, sizeof(v.name) - 1);
    strncpy(v.title, cs->trainee.title, sizeof(v.title) - 1);
    v.final_stats = cs->stats;
    v.rating = calc_uma_rating(&cs->stats, sk_cnt, 4);
    format_rank_grade(v.rating, v.rank_grade, (int)sizeof(v.rank_grade));
    v.parent1_uid = cs->parent1_uid;
    v.parent2_uid = cs->parent2_uid;

    /* Blue spark: uniform 1/5 stat roll with star odds based on stat threshold. */
    v.blue_spark_stat = uma_rand_int(0, 4);
    {
        int svals[5] = { cs->stats.spd, cs->stats.sta, cs->stats.pwr, cs->stats.gut, cs->stats.wit };
        int val = svals[v.blue_spark_stat];
        int r = uma_rand_int(1, 100);
        if (val >= 1100) {
            stars = (r <= 10) ? 3 : (r <= 80 ? 2 : 1);
        } else if (val >= 600) {
            stars = (r <= 5) ? 3 : (r <= 50 ? 2 : 1);
        } else {
            stars = (r <= 10) ? 2 : 1;
        }
    }
    v.blue_spark_stars = stars;

    hof_insert(&app->hof_head, &v);
    app->hof_head = merge_sort_veterans_recursive(app->hof_head);
    hof_save_to_file(app->hof_head, "umabelli_hof.txt");

    printf("\n  === CAREER COMPLETE (%s): %s %s ===\n",
           scenario_get(cs->scenario_id)->short_name, v.name, v.title);
    printf("  Final Rating: %d (Rank %s) | G1 Wins: %d | Fans: %d\n",
           v.rating, v.rank_grade, cs->g1_wins, cs->fans);
    printf("  Rolled Blue Spark: %s %d* -> Archived to Hall of Fame [UID %d]!\n",
           stat_name(v.blue_spark_stat), v.blue_spark_stars, v.uid);
    press_enter_to_continue();
}

void run_career_session(AppContext *app) {
    CareerState cs;
    UmaCard picked;
    StatBlock spark_bonus;
    ScenarioId scen_id;
    int scen_pick, mode_pick, deck_pick, p1, p2, extreme_burst = 0;
    int max_turns;
    RunningStyle style;
    int i;

    if (!pick_uma_quick_or_browse(app, &picked)) {
        return;
    }

    printf("\n  === SELECT SCENARIO ===\n");
    for (i = 0; i < SCENARIO_COUNT; i++) {
        const ScenarioSpec *sc = &SCENARIOS[i];
        printf("  [%d] %s (%s)\n      Caps: %d/%d/%d/%d/%d | %s\n",
               i + 1, sc->name, sc->release_date,
               sc->base_caps.spd, sc->base_caps.sta, sc->base_caps.pwr,
               sc->base_caps.gut, sc->base_caps.wit, sc->summary);
    }
    scen_pick = read_int_range("  Scenario (1..3): ", 1, SCENARIO_COUNT);
    scen_id = (ScenarioId)(scen_pick - 1);

    mode_pick = read_int_range("  Career Mode (1=Quick 18-Turn, 2=Full 78-Turn): ", 1, 2);
    max_turns = (mode_pick == 1) ? CAREER_QUICK_TURNS : CAREER_FULL_TURNS;
    if (scen_id == SCEN_UNITY_CUP) {
        extreme_burst = read_int_range("  Extreme Spirit Burst (0=Standard, 1=0% fail + bonus hint): ", 0, 1);
    }
    style = (RunningStyle)read_int_range("  Running Style (0=Front, 1=Pace, 2=Late, 3=End): ", 0, 3);

    career_init_state(&cs, &picked, scen_id, max_turns, style, extreme_burst);

    deck_pick = read_int_range("  Support Deck (1=Recommended Default, 2=Customize 6-Card Deck): ", 1, 2);
    if (deck_pick == 2) {
        support_build_deck_wizard(cs.deck, picked.id, scen_id);
    } else {
        support_build_default_deck(cs.deck, picked.id, scen_id);
        support_print_deck(cs.deck);
    }
    career_apply_deck_init_bonuses(&cs);

    hof_display(app->hof_head);
    p1 = read_int_range("  Select Legacy Parent 1 UID (0 for none): ", 0, 9999);
    p2 = read_int_range("  Select Legacy Parent 2 UID (0 for none): ", 0, 9999);
    cs.parent1_uid = p1;
    cs.parent2_uid = p2;

    career_apply_legacy_sparks(&cs, app->hof_head, 0, &spark_bonus);
    printf("  Legacy Sparks Applied (Stats & Caps): +%d SPD +%d STA +%d PWR +%d GUT +%d WIT\n",
           spark_bonus.spd, spark_bonus.sta, spark_bonus.pwr, spark_bonus.gut, spark_bonus.wit);

    career_roll_turn_state(app, &cs, 1);
    career_push_snapshot(app, &cs, "Career Start (Legacy & Deck Applied)");

    while (cs.turn <= cs.max_turns) {
        TrainingOutcome prev[5];
        int action;
        int max_action = 13;

        if (cs.scenario_id == SCEN_UNITY_CUP) {
            int r = unity_team_race_for_turn(cs.turn, cs.max_turns);
            if (r >= 0 && !cs.unity.team_race_done[r]) {
                run_unity_team_race(app, &cs, r);
            }
        } else if (cs.scenario_id == SCEN_GRANDMASTERS) {
            int m = gm_milestone_for_turn(cs.turn, cs.max_turns);
            if (m >= 0 && !cs.gm.milestone_done[m]) {
                int cidx = (m == 0) ? 4 : (m == 1 ? 9 : (m == 2 ? 10 : 11));
                cs.gm.milestone_done[m] = 1;
                printf("\n  *** GRANDMASTERS MILESTONE: %s ***\n", gm_milestone_name(m));
                if (cs.gm.wisdom_ready != GM_NONE) {
                    int act;
                    printf("  Divine Wisdom READY: %s\n", gm_goddess_name(cs.gm.wisdom_ready));
                    act = read_int_range("  Activate before milestone race? (1=Yes, 0=Hold): ", 0, 1);
                    if (act == 1) {
                        gm_activate_wisdom(&cs.gm, &cs.energy, &cs.mood);
                    }
                }
                run_career_race_event(app, &cs, cidx, gm_milestone_name(m),
                                      10 + m * 5, 65 + m * 20, 12000 + m * 15000, 0, 0);
            }
            if (cs.gm.wisdom_ready != GM_NONE) {
                max_action = 14;
            }
        }

        for (i = 0; i < 5; i++) {
            career_preview_training(&cs, i, &prev[i]);
        }

        hud_render_career_dashboard(&app->hud, &cs);
        printf("  [1] Train SPD (%2d%% fail, %+d EN)  [2] Train STA (%2d%%, %+d EN)  [3] Train PWR (%2d%%, %+d EN)\n",
               prev[0].final_fail_pct, prev[0].energy_delta,
               prev[1].final_fail_pct, prev[1].energy_delta,
               prev[2].final_fail_pct, prev[2].energy_delta);
        printf("  [4] Train GUT (%2d%% fail, %+d EN)  [5] Train WIT (%2d%%, %+d EN)\n",
               prev[3].final_fail_pct, prev[3].energy_delta,
               prev[4].final_fail_pct, prev[4].energy_delta);
        printf("  [6] Rest   [7] Recreation/Date   [8] Skill Shop (DLL)   [9] Enter G1 Race\n");
        printf("  [10] Undo  [11] Redo  [12] History  [13] Inspect Deck%s  [0] Retire\n",
               (max_action == 14) ? "  [14] DIVINE WISDOM!" : "");
        action = read_int_range("  Action: ", 0, max_action);

        if (action >= 1 && action <= 5) {
            execute_training(app, &cs, action - 1);
        } else if (action == 6) {
            execute_rest(app, &cs);
        } else if (action == 7) {
            execute_recreation(app, &cs);
        } else if (action == 8) {
            manage_skill_shop(app, &cs);
        } else if (action == 9) {
            int cidx = (app->cal_cur != NULL) ? app->cal_cur->course_idx : 9;
            run_career_race_event(app, &cs, cidx, "G1 Race", 12, 75, 15000, 1, 1);
        } else if (action == 10) {
            if (history_undo(&cs.hist_cur)) {
                career_restore_snapshot(app, &cs, cs.hist_cur);
                printf("  Undone back to Turn %d (%s).\n", cs.turn, cs.hist_cur->action_desc);
            } else {
                printf("  [!] Already at earliest turn.\n");
            }
        } else if (action == 11) {
            if (history_redo(&cs.hist_cur)) {
                career_restore_snapshot(app, &cs, cs.hist_cur);
                printf("  Redone forward to Turn %d (%s).\n", cs.turn, cs.hist_cur->action_desc);
            } else {
                printf("  [!] No forward turn to redo.\n");
            }
        } else if (action == 12) {
            int hchoice = read_int_range("  [1] Display Full Timeline  [2] Search Specific Turn: ", 1, 2);
            if (hchoice == 1) {
                history_display(cs.hist_head, cs.hist_cur);
            } else {
                int qt = read_int_range("  Turn number to find: ", 1, cs.max_turns + 1);
                TurnSnapshotNode *found = history_search_turn(cs.hist_head, qt);
                if (found != NULL) {
                    printf("  Found Turn %d: SPD:%d STA:%d PWR:%d GUT:%d WIT:%d | %s\n",
                           found->turn, found->stats.spd, found->stats.sta, found->stats.pwr,
                           found->stats.gut, found->stats.wit, found->action_desc);
                } else {
                    printf("  [!] Turn %d not found in timeline.\n", qt);
                }
            }
            press_enter_to_continue();
        } else if (action == 13) {
            support_print_deck(cs.deck);
            press_enter_to_continue();
        } else if (action == 14 && cs.scenario_id == SCEN_GRANDMASTERS && cs.gm.wisdom_ready != GM_NONE) {
            int g = gm_activate_wisdom(&cs.gm, &cs.energy, &cs.mood);
            if (g != GM_NONE) {
                char note[96];
                printf("\n  *** DIVINE WISDOM ACTIVATED: %s (Insight Lv.%d) ***\n",
                       gm_goddess_name(g), cs.gm.insight_lv[g]);
                if (g == GM_DARLEY) {
                    printf("  +50 EN (now %d), Mood -> Great, Facilities Lv5+, +35%% Race Bonus this turn!\n",
                           cs.energy);
                } else if (g == GM_GODOLPHIN) {
                    printf("  Every support card on chosen facility grants a Skill Hint +5 SP this turn!\n");
                } else if (g == GM_BYERLEY) {
                    printf("  Every support card on chosen facility triggers Rainbow Training this turn!\n");
                }
                snprintf(note, sizeof(note), "Divine Wisdom: %.48s", gm_goddess_name(g));
                career_push_snapshot(app, &cs, note);
            }
        } else if (action == 0) {
            int confirm = read_int_range("  Archive to Hall of Fame before quitting? (1=Yes, 0=Abandon): ", 0, 1);
            if (confirm == 1) {
                retire_and_archive_uma(app, &cs);
            }
            break;
        }
    }

    if (cs.turn > cs.max_turns) {
        if (cs.scenario_id == SCEN_URA) {
            int cidx = (app->cal_cur != NULL) ? app->cal_cur->course_idx : 11;
            printf("\n  === URA FINALE CHAMPIONSHIP RACE ===\n");
            run_career_race_event(app, &cs, cidx, "URA Finale", 20, 100, 30000, 0, 0);
        } else if (cs.scenario_id == SCEN_UNITY_CUP) {
            printf("\n  === UNITY CUP FINALE ===\n");
            run_career_race_event(app, &cs, 11, "Unity Cup Finale", 20, 100, 30000, 0, 0);
        }
        retire_and_archive_uma(app, &cs);
    }

    skill_deck_free(&cs.skills_head, &cs.skills_tail);
    history_free(&cs.hist_head, &cs.hist_cur);
}
