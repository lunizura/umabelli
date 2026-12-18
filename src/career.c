#include "career.h"
#include "hud.h"
#include "lists.h"
#include "math_util.h"
#include "physics.h"
#include "roster.h"
#include "telemetry.h"
#include <stdio.h>
#include <string.h>

/* Exact URA Finale Lv1..Lv5 base training values: [Spd, Sta, Pwr, Gut, Wit, SP, Energy]. */
static const int URA_TRAIN_TABLE[5][5][7] = {
    /* Speed */
    { {11,0,6,0,0,4,-21}, {12,0,6,0,0,4,-22}, {13,0,6,0,0,4,-23}, {14,0,7,0,0,4,-25}, {15,0,8,0,0,4,-27} },
    /* Stamina */
    { {0,10,0,6,0,4,-19}, {0,11,0,6,0,4,-20}, {0,12,0,6,0,4,-21}, {0,13,0,7,0,4,-23}, {0,14,0,8,0,4,-25} },
    /* Power */
    { {0,6,9,0,0,4,-20}, {0,6,10,0,0,4,-21}, {0,6,11,0,0,4,-22}, {0,7,12,0,0,4,-24}, {0,8,13,0,0,4,-26} },
    /* Guts */
    { {5,0,5,8,0,4,-22}, {5,0,5,9,0,4,-23}, {5,0,5,10,0,4,-24}, {5,0,5,12,0,4,-26}, {6,0,5,13,0,4,-28} },
    /* Wit */
    { {2,0,0,0,10,5,5}, {2,0,0,0,11,5,5}, {3,0,0,0,12,5,5}, {3,0,0,0,13,5,5}, {4,0,0,0,14,5,5} }
};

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

static void randomize_support_matrix(CareerState *cs) {
    int f, s;
    for (f = 0; f < 5; f++) {
        for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
            cs->support_grid[f][s] = 0;
        }
    }
    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        int roll = uma_rand_int(0, 99);
        int target_fac;
        if (roll < 42) {
            target_fac = cs->deck[s].specialty_stat;
        } else {
            target_fac = uma_rand_int(0, 4);
        }
        cs->support_grid[target_fac][s] = 1;
    }
}

static int calc_failure_rate(const CareerState *cs, int fac_idx) {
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

static void push_career_snapshot(const AppContext *app, CareerState *cs, const char *desc) {
    TurnSnapshotNode snap;
    const SkillNode *sn = cs->skills_head;
    int i;
    memset(&snap, 0, sizeof(snap));
    snap.turn = cs->turn;
    snap.stats = cs->stats;
    snap.energy = cs->energy;
    snap.mood = (int)cs->mood;
    snap.skill_pts = cs->skill_pts;
    snap.night_owl = cs->night_owl;
    snap.g1_wins = cs->g1_wins;
    snap.insp1_done = cs->insp1_done;
    snap.insp2_done = cs->insp2_done;
    snap.last_rolled_turn = cs->last_rolled_turn;
    snap.cal_cur_ref = app->cal_cur;
    for (i = 0; i < 5; i++) {
        snap.facility_lv[i] = cs->facility_lv[i];
        snap.facility_cnt[i] = cs->facility_cnt[i];
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        snap.support_bonds[i] = cs->deck[i].bond;
    }
    while (sn != NULL && snap.equipped_skill_count < MAX_EQUIPPED_SKILLS) {
        snap.equipped_skill_ids[snap.equipped_skill_count++] = sn->skill.id;
        sn = sn->next;
    }
    strncpy(snap.action_desc, desc, sizeof(snap.action_desc) - 1);
    history_push(&cs->hist_head, &cs->hist_cur, &snap);
}

static void restore_from_snapshot(AppContext *app, CareerState *cs, const TurnSnapshotNode *snap) {
    int i;
    cs->turn = snap->turn;
    cs->stats = snap->stats;
    cs->energy = snap->energy;
    cs->mood = (MoodLevel)snap->mood;
    cs->skill_pts = snap->skill_pts;
    cs->night_owl = snap->night_owl;
    cs->g1_wins = snap->g1_wins;
    cs->insp1_done = snap->insp1_done;
    cs->insp2_done = snap->insp2_done;
    cs->last_rolled_turn = snap->last_rolled_turn;
    if (snap->cal_cur_ref != NULL) {
        app->cal_cur = snap->cal_cur_ref;
    }
    for (i = 0; i < 5; i++) {
        cs->facility_lv[i] = snap->facility_lv[i];
        cs->facility_cnt[i] = snap->facility_cnt[i];
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        cs->deck[i].bond = snap->support_bonds[i];
    }
    skill_deck_free(&cs->skills_head, &cs->skills_tail);
    for (i = 0; i < snap->equipped_skill_count; i++) {
        const BuyableSkill *sk = find_buyable_skill_by_id(snap->equipped_skill_ids[i]);
        if (sk != NULL) {
            skill_deck_insert(&cs->skills_head, &cs->skills_tail, sk);
        }
    }
}

static void execute_training(const AppContext *app, CareerState *cs, int fac_idx) {
    int summer = is_summer_camp_turn(cs);
    int lv = summer ? 5 : cs->facility_lv[fac_idx];
    int fail_pct = calc_failure_rate(cs, fac_idx);
    int s;
    int num_cards = 0;
    double prod_friend = 1.0;
    double mode_scale = (cs->max_turns == CAREER_QUICK_TURNS) ? 2.8 : 1.0;
    double m_mult = training_mood_mult(cs->mood);
    int growth_arr[5];
    int *stat_ptrs[5];
    char note[96];

    stat_ptrs[0] = &cs->stats.spd;
    stat_ptrs[1] = &cs->stats.sta;
    stat_ptrs[2] = &cs->stats.pwr;
    stat_ptrs[3] = &cs->stats.gut;
    stat_ptrs[4] = &cs->stats.wit;

    if (uma_rand_int(1, 100) <= fail_pct) {
        *stat_ptrs[fac_idx] = (*stat_ptrs[fac_idx] > 10) ? *stat_ptrs[fac_idx] - 10 : 1;
        if (cs->mood > MOOD_AWFUL) {
            cs->mood = (MoodLevel)(cs->mood - 1);
        }
        printf("  [!] Training FAILED (%d%% risk)! -10 %s, Mood down.\n",
               fail_pct, stat_name(fac_idx));
        cs->turn++;
        snprintf(note, sizeof(note), "Train %s FAILED", stat_name(fac_idx));
        push_career_snapshot(app, cs, note);
        return;
    }

    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        if (cs->support_grid[fac_idx][s]) {
            num_cards++;
            if (cs->deck[s].specialty_stat == fac_idx && cs->deck[s].bond >= 80) {
                prod_friend *= cs->deck[s].friend_bonus;
            }
            cs->deck[s].bond += 7;
            if (cs->deck[s].bond > 100) cs->deck[s].bond = 100;
        }
    }

    growth_arr[0] = cs->trainee.growth.spd;
    growth_arr[1] = cs->trainee.growth.sta;
    growth_arr[2] = cs->trainee.growth.pwr;
    growth_arr[3] = cs->trainee.growth.gut;
    growth_arr[4] = cs->trainee.growth.wit;

    for (s = 0; s < 5; s++) {
        int base_g = URA_TRAIN_TABLE[fac_idx][lv - 1][s];
        if (base_g > 0) {
            double gain = (double)(base_g + num_cards) * (1.0 + m_mult * 1.15) *
                          prod_friend * (1.0 + 0.05 * (double)num_cards) *
                          (1.0 + (double)growth_arr[s] / 100.0) * mode_scale;
            int igain = (int)gain;
            if (igain > 120) igain = 120;
            *stat_ptrs[s] += igain;
            if (*stat_ptrs[s] > STAT_HARD_CAP) *stat_ptrs[s] = STAT_HARD_CAP;
        }
    }

    cs->skill_pts += (int)((double)URA_TRAIN_TABLE[fac_idx][lv - 1][5] * mode_scale);
    cs->energy += URA_TRAIN_TABLE[fac_idx][lv - 1][6];
    if (cs->energy < 0) cs->energy = 0;
    if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;

    if (!summer) {
        cs->facility_cnt[fac_idx]++;
        if (cs->facility_cnt[fac_idx] >= 4 && cs->facility_lv[fac_idx] < 5) {
            cs->facility_lv[fac_idx]++;
            cs->facility_cnt[fac_idx] = 0;
        }
    }

    printf("  Trained %s (Lv.%d%s, %d cards%s) -> EN:%d/100\n",
           stat_name(fac_idx), lv, summer ? " Summer" : "", num_cards,
           prod_friend > 1.01 ? " RAINBOW!" : "", cs->energy);
    cs->turn++;
    snprintf(note, sizeof(note), "Trained %s (%d cards)", stat_name(fac_idx), num_cards);
    push_career_snapshot(app, cs, note);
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
        cs->turn++;
        push_career_snapshot(app, cs, "Summer Camp Rest (+40 EN)");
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
    cs->turn++;
    push_career_snapshot(app, cs, note);
}

static void execute_recreation(const AppContext *app, CareerState *cs) {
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
    cs->turn++;
    push_career_snapshot(app, cs, "Recreation (Mood/EN boost)");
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
        printf("  [5] Remove Equipped Skill (Delete DLL + SP Refund)\n");
        printf("  [0] Back to Training\n");
        choice = read_int_range("  Choice: ", 0, 5);
        if (choice == 1) {
            int pick, res;
            for (i = 0; i < BUYABLE_SKILL_COUNT; i++) {
                printf("  %2d. %-24s | %s | %3d SP\n",
                       i + 1, BUYABLE_SKILLS[i].name,
                       BUYABLE_SKILLS[i].is_gold ? "GOLD " : (BUYABLE_SKILLS[i].is_green ? "GREEN" : "WHITE"),
                       BUYABLE_SKILLS[i].cost_sp);
            }
            pick = read_int_range("  Skill # (0 to cancel): ", 0, BUYABLE_SKILL_COUNT);
            if (pick > 0) {
                const BuyableSkill *sk = &BUYABLE_SKILLS[pick - 1];
                if (cs->skill_pts < sk->cost_sp) {
                    printf("  [!] Not enough SP (%d < %d).\n", cs->skill_pts, sk->cost_sp);
                } else {
                    res = skill_deck_insert(&cs->skills_head, &cs->skills_tail, sk);
                    if (res == 1) {
                        char note[96];
                        cs->skill_pts -= sk->cost_sp;
                        printf("  Learned '%s'!\n", sk->name);
                        snprintf(note, sizeof(note), "Learned skill: %s", sk->name);
                        push_career_snapshot(app, cs, note);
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
                push_career_snapshot(app, cs, note);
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

static void run_career_g1_race(AppContext *app, CareerState *cs) {
    int course_idx = (app->cal_cur != NULL) ? app->cal_cur->course_idx : 9;
    const CourseSpec *course = &G1_COURSES[course_idx];
    GroundCondition ground = roll_career_ground();
    RacerConfig field[MAX_RUNNERS];
    MonteCarloForecast mc;
    RaceResult res;
    SkillNode *sn = cs->skills_head;
    int pos = 1;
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

    printf("\n  Entering G1: %s (%dm %s, %s)\n",
           course->name, course->distance_m, surface_name(course->surface), ground_name(ground));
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
        cs->g1_wins++;
        cs->stats.spd += 12;
        cs->stats.sta += 12;
        cs->skill_pts += 75;
        printf("  1st Place G1 Victory! +12 SPD/STA, +75 SP\n");
    } else if (pos <= 3) {
        cs->skill_pts += 45;
        printf("  Podium Finish (#%d)! +45 SP\n", pos);
    } else {
        cs->skill_pts += 25;
        printf("  Placed #%d. +25 SP\n", pos);
    }

    calendar_advance(&app->cal_cur);
    cs->turn++;
    push_career_snapshot(app, cs, "G1 Race Completed");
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

    printf("\n  === CAREER COMPLETE: %s %s ===\n", v.name, v.title);
    printf("  Final Rating: %d (Rank %s) | G1 Wins: %d\n", v.rating, v.rank_grade, cs->g1_wins);
    printf("  Rolled Blue Spark: %s %d* -> Archived to Hall of Fame [UID %d]!\n",
           stat_name(v.blue_spark_stat), v.blue_spark_stars, v.uid);
    press_enter_to_continue();
}

void run_ura_career_session(AppContext *app) {
    CareerState cs;
    UmaCard picked;
    StatBlock spark_bonus;
    int mode_pick, p1, p2, insp1_turn, insp2_turn;
    int i;

    if (!pick_uma_quick_or_browse(app, &picked)) {
        return;
    }

    memset(&cs, 0, sizeof(cs));
    cs.trainee = picked;
    cs.stats = picked.base;
    cs.energy = MAX_ENERGY;
    cs.mood = MOOD_NORMAL;
    cs.skill_pts = 120;
    cs.turn = 1;
    cs.last_rolled_turn = 0;
    cs.is_career_mode = 1;
    for (i = 0; i < 5; i++) {
        cs.facility_lv[i] = 1;
        cs.facility_cnt[i] = 0;
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        cs.deck[i] = PRESET_SUPPORTS[i];
    }

    mode_pick = read_int_range("  Career Mode (1=Quick 18-Turn Demo, 2=Full 78-Turn URA Finale): ", 1, 2);
    cs.max_turns = (mode_pick == 1) ? CAREER_QUICK_TURNS : CAREER_FULL_TURNS;
    cs.style = (RunningStyle)read_int_range("  Running Style (0=Front, 1=Pace, 2=Late, 3=End): ", 0, 3);

    hof_display(app->hof_head);
    p1 = read_int_range("  Select Legacy Parent 1 UID (0 for none): ", 0, 9999);
    p2 = read_int_range("  Select Legacy Parent 2 UID (0 for none): ", 0, 9999);
    cs.parent1_uid = p1;
    cs.parent2_uid = p2;

    memset(&spark_bonus, 0, sizeof(spark_bonus));
    calc_pedigree_spark_recursive(app->hof_head, p1, 0, &spark_bonus);
    calc_pedigree_spark_recursive(app->hof_head, p2, 0, &spark_bonus);
    cs.stats.spd += spark_bonus.spd;
    cs.stats.sta += spark_bonus.sta;
    cs.stats.pwr += spark_bonus.pwr;
    cs.stats.gut += spark_bonus.gut;
    cs.stats.wit += spark_bonus.wit;
    printf("  Initial Legacy Spark Inheritance Applied: +%d SPD +%d STA +%d PWR +%d GUT +%d WIT\n",
           spark_bonus.spd, spark_bonus.sta, spark_bonus.pwr, spark_bonus.gut, spark_bonus.wit);

    push_career_snapshot(app, &cs, "Career Start (Legacy Applied)");
    insp1_turn = (cs.max_turns == CAREER_QUICK_TURNS) ? 6 : 31;
    insp2_turn = (cs.max_turns == CAREER_QUICK_TURNS) ? 12 : 55;

    while (cs.turn <= cs.max_turns) {
        int action;

        /* Gate per-turn RNG and Inspiration so submenu visits never re-roll or farm bonuses. */
        if (cs.turn != cs.last_rolled_turn) {
            cs.last_rolled_turn = cs.turn;
            randomize_support_matrix(&cs);
            if (cs.night_owl && uma_rand_int(1, 100) <= 25 && cs.mood > MOOD_AWFUL) {
                cs.mood = (MoodLevel)(cs.mood - 1);
                printf("  [!] Night Owl penalty: Mood dropped to %s.\n", mood_name(cs.mood));
            }
        }

        if ((cs.turn == insp1_turn && !cs.insp1_done) || (cs.turn == insp2_turn && !cs.insp2_done)) {
            StatBlock april_bonus = { 0, 0, 0, 0, 0 };
            if (cs.turn == insp1_turn) cs.insp1_done = 1;
            else cs.insp2_done = 1;
            calc_pedigree_spark_recursive(app->hof_head, cs.parent1_uid, 0, &april_bonus);
            calc_pedigree_spark_recursive(app->hof_head, cs.parent2_uid, 0, &april_bonus);
            cs.stats.spd += april_bonus.spd / 2;
            cs.stats.sta += april_bonus.sta / 2;
            cs.stats.pwr += april_bonus.pwr / 2;
            cs.stats.gut += april_bonus.gut / 2;
            cs.stats.wit += april_bonus.wit / 2;
            cs.skill_pts += 45;
            printf("\n  *** APRIL INSPIRATION EVENT! Recursive 3-Gen Sparks Triggered! ***\n");
            push_career_snapshot(app, &cs, "April Inspiration Event");
        }

        hud_render_career_dashboard(&app->hud, &cs);
        printf("  [1] Train Speed (%d%% fail)  [2] Train Stamina (%d%%)  [3] Train Power (%d%%)\n",
               calc_failure_rate(&cs, 0), calc_failure_rate(&cs, 1), calc_failure_rate(&cs, 2));
        printf("  [4] Train Guts  (%d%% fail)  [5] Train Wit     (%d%%)\n",
               calc_failure_rate(&cs, 3), calc_failure_rate(&cs, 4));
        printf("  [6] Rest   [7] Recreation   [8] Skill Shop (DLL)   [9] Enter G1 Race\n");
        printf("  [10] Undo Turn (DLL)   [11] Redo Turn (DLL)   [12] View/Search History   [0] Retire/Exit\n");
        action = read_int_range("  Action: ", 0, 12);

        if (action >= 1 && action <= 5) {
            execute_training(app, &cs, action - 1);
        } else if (action == 6) {
            execute_rest(app, &cs);
        } else if (action == 7) {
            execute_recreation(app, &cs);
        } else if (action == 8) {
            manage_skill_shop(app, &cs);
        } else if (action == 9) {
            run_career_g1_race(app, &cs);
        } else if (action == 10) {
            if (history_undo(&cs.hist_cur)) {
                restore_from_snapshot(app, &cs, cs.hist_cur);
                printf("  Undone back to Turn %d (%s).\n", cs.turn, cs.hist_cur->action_desc);
            } else {
                printf("  [!] Already at earliest turn.\n");
            }
        } else if (action == 11) {
            if (history_redo(&cs.hist_cur)) {
                restore_from_snapshot(app, &cs, cs.hist_cur);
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
        } else if (action == 0) {
            int confirm = read_int_range("  Archive to Hall of Fame before quitting? (1=Yes, 0=Abandon): ", 0, 1);
            if (confirm == 1) {
                retire_and_archive_uma(app, &cs);
            }
            break;
        }
    }

    if (cs.turn > cs.max_turns) {
        printf("\n  === URA FINALE CHAMPIONSHIP RACE ===\n");
        run_career_g1_race(app, &cs);
        retire_and_archive_uma(app, &cs);
    }

    skill_deck_free(&cs.skills_head, &cs.skills_tail);
    history_free(&cs.hist_head, &cs.hist_cur);
}
