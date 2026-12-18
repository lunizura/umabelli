#include "physics.h"
#include "lists.h"
#include "math_util.h"
#include "roster.h"
#include <stdio.h>
#include <string.h>

DistanceType course_distance_type(int distance_m) {
    if (distance_m <= 1400) {
        return DIST_SPRINT;
    }
    if (distance_m <= 1800) {
        return DIST_MILE;
    }
    if (distance_m <= 2400) {
        return DIST_MEDIUM;
    }
    return DIST_LONG;
}

static double soft_cap_stat(int raw) {
    if (raw > STAT_SOFT_CAP) {
        return (double)STAT_SOFT_CAP + (double)(raw - STAT_SOFT_CAP) * 0.5;
    }
    return (double)raw;
}

static double race_mood_coef(MoodLevel m) {
    switch (m) {
        case MOOD_AWFUL:  return 0.96;
        case MOOD_BAD:    return 0.98;
        case MOOD_NORMAL: return 1.00;
        case MOOD_GOOD:   return 1.02;
        case MOOD_GREAT:  return 1.04;
        default:          return 1.00;
    }
}

static double dist_speed_mod(char grade) {
    switch (grade) {
        case 'S': return 1.05;
        case 'A': return 1.00;
        case 'B': return 0.90;
        case 'C': return 0.80;
        case 'D': return 0.60;
        case 'E': return 0.40;
        case 'F': return 0.20;
        default:  return 0.10;
    }
}

static double dist_accel_mod(char grade) {
    switch (grade) {
        case 'S': case 'A': case 'B': case 'C': case 'D': return 1.00;
        case 'E': return 0.60;
        case 'F': return 0.50;
        default:  return 0.40;
    }
}

static double surface_accel_mod(char grade) {
    switch (grade) {
        case 'S': return 1.05;
        case 'A': return 1.00;
        case 'B': return 0.90;
        case 'C': return 0.80;
        case 'D': return 0.70;
        case 'E': return 0.50;
        case 'F': return 0.30;
        default:  return 0.10;
    }
}

static double strategy_wit_mod(char grade) {
    switch (grade) {
        case 'S': return 1.10;
        case 'A': return 1.00;
        case 'B': return 0.85;
        case 'C': return 0.75;
        case 'D': return 0.60;
        case 'E': return 0.40;
        case 'F': return 0.20;
        default:  return 0.10;
    }
}

static double strat_speed_coef(RunningStyle st, int phase) {
    static const double tbl[5][3] = {
        { 1.000, 0.980, 0.962 }, /* Front */
        { 0.978, 0.991, 0.975 }, /* Pace */
        { 0.938, 0.998, 0.994 }, /* Late */
        { 0.931, 1.000, 1.000 }, /* End */
        { 1.063, 0.962, 0.950 }  /* Runaway */
    };
    int p = (phase >= 2) ? 2 : phase;
    return tbl[(int)st][p];
}

static double strat_accel_coef(RunningStyle st, int phase) {
    static const double tbl[5][3] = {
        { 1.000, 1.000, 0.996 },
        { 0.985, 1.000, 0.996 },
        { 0.975, 1.000, 1.000 },
        { 0.945, 1.000, 0.997 },
        { 1.170, 0.940, 0.956 }
    };
    int p = (phase >= 2) ? 2 : phase;
    return tbl[(int)st][p];
}

static double strat_hp_coef(RunningStyle st) {
    switch (st) {
        case STYLE_FRONT:   return 0.950;
        case STYLE_PACE:    return 0.890;
        case STYLE_LATE:    return 1.000;
        case STYLE_END:     return 0.995;
        case STYLE_RUNAWAY: return 0.860;
        default:            return 0.950;
    }
}

static double threshold_bonus_for_stat(double base_stat) {
    if (base_stat <= 300.0) return 0.05;
    if (base_stat <= 600.0) return 0.10;
    if (base_stat <= 900.0) return 0.15;
    return 0.20;
}

static double calc_course_speed_mod(const CourseSpec *course, const double base_stats[5]) {
    double sum = 0.0;
    int count = 0;
    if (course->thresh_stat1 >= 1 && course->thresh_stat1 <= 5) {
        sum += threshold_bonus_for_stat(base_stats[course->thresh_stat1 - 1]);
        count++;
    }
    if (course->thresh_stat2 >= 1 && course->thresh_stat2 <= 5) {
        sum += threshold_bonus_for_stat(base_stats[course->thresh_stat2 - 1]);
        count++;
    }
    if (count == 0) {
        return 1.0;
    }
    return 1.0 + (sum / (double)count);
}

static double course_slope_at(const CourseSpec *course, double dist_m) {
    int i;
    for (i = 0; i < course->slope_count; i++) {
        if (dist_m >= (double)course->slopes[i].start_m &&
            dist_m <= (double)course->slopes[i].end_m) {
            return course->slopes[i].slope_pct;
        }
    }
    return 0.0;
}

static double unique_level_scale(int lv, int is_spd) {
    static const double spd_tbl[6] = { 1.00, 1.01, 1.04, 1.07, 1.10, 1.13 };
    static const double oth_tbl[6] = { 1.00, 1.02, 1.04, 1.06, 1.08, 1.10 };
    int idx = lv - 1;
    if (idx < 0) idx = 0;
    if (idx > 5) idx = 5;
    return is_spd ? spd_tbl[idx] : oth_tbl[idx];
}

static double calc_phase_base_target(double base_speed, double adj_spd, char dist_grade,
                                     RunningStyle st, int phase) {
    double v = base_speed * strat_speed_coef(st, phase);
    if (phase >= 2) {
        v += uma_sqrt(500.0 * adj_spd) * dist_speed_mod(dist_grade) * 0.002;
    }
    return v;
}

static double calc_max_spurt_speed(double base_speed, double adj_spd, double adj_gut,
                                   char dist_grade, RunningStyle st) {
    double base_late = calc_phase_base_target(base_speed, adj_spd, dist_grade, st, 2);
    double spd_bonus = uma_sqrt(500.0 * adj_spd) * dist_speed_mod(dist_grade) * 0.002;
    double gut_bonus = uma_pow(450.0 * adj_gut, 0.597) * 0.0001;
    return (base_late + 0.01 * base_speed) * 1.05 + spd_bonus + gut_bonus;
}

static void init_runner(RacerState *r, const RacerConfig *cfg, const CourseSpec *course,
                        GroundCondition ground, int is_career_mode) {
    double m_coef = race_mood_coef(cfg->mood);
    double raw_eff[5];
    double base_st[5];
    double green_bonus[5] = { 0.0, 0.0, 0.0, 0.0, 0.0 };
    double single_mode = is_career_mode ? 400.0 : 0.0;
    double g_spd = (ground == GROUND_HEAVY) ? -50.0 : 0.0;
    double g_pwr = 0.0;
    double delay_mult = 1.0;
    double rush_base;
    double rush_mod = 0.0;
    char strat_grade;
    double wit_chance;
    int i;

    memset(r, 0, sizeof(*r));
    r->cfg = cfg;

    if (course->surface == SURF_TURF) {
        if (ground != GROUND_FIRM) {
            g_pwr = -50.0;
        }
    } else {
        g_pwr = (ground == GROUND_GOOD) ? -50.0 : -100.0;
    }

    raw_eff[0] = soft_cap_stat(cfg->stats.spd);
    raw_eff[1] = soft_cap_stat(cfg->stats.sta);
    raw_eff[2] = soft_cap_stat(cfg->stats.pwr);
    raw_eff[3] = soft_cap_stat(cfg->stats.gut);
    raw_eff[4] = soft_cap_stat(cfg->stats.wit);

    for (i = 0; i < 5; i++) {
        base_st[i] = uma_clamp(raw_eff[i] * m_coef, 1.0, (double)STAT_HARD_CAP);
    }
    r->base_wit_raw = base_st[4];

    /* Green passives evaluate real course, ground, and running-style conditions at gate init. */
    for (i = 0; i < cfg->skill_count; i++) {
        const BuyableSkill *sk = &cfg->skills[i];
        if (sk->is_green) {
            int cond_ok = 1;
            if (sk->id == 18) {
                cond_ok = (cfg->style == STYLE_FRONT || cfg->style == STYLE_RUNAWAY);
            } else if (sk->id == 19) {
                cond_ok = (ground == GROUND_FIRM);
            } else if (sk->id == 20) {
                cond_ok = ((course->distance_m % 400) == 0);
            } else if (sk->id == 21) {
                cond_ok = str_contains_ci(course->name, "Tokyo");
            } else if (sk->id == 22) {
                cond_ok = str_contains_ci(course->name, "Nakayama");
            } else if (sk->id == 23) {
                cond_ok = (!str_contains_ci(course->name, "Tokyo") &&
                           !str_contains_ci(course->name, "Chukyo"));
            }
            r->skill_eligible[i] = cond_ok;
            r->skill_fired[i] = cond_ok;
            if (!cond_ok) {
                continue;
            }
            if (sk->id == 9 || sk->id == 10) {
                delay_mult *= sk->value;
            } else if (sk->id == 11) {
                rush_mod += sk->value;
            } else if (sk->id == 18) {
                green_bonus[4] += sk->value;
            } else if (sk->id == 19) {
                green_bonus[2] += sk->value;
            } else if (sk->id == 20 || sk->id == 22) {
                green_bonus[1] += sk->value;
            } else {
                green_bonus[0] += sk->value;
            }
        } else {
            wit_chance = 100.0 - 9000.0 / r->base_wit_raw;
            if (wit_chance < 20.0) {
                wit_chance = 20.0;
            }
            r->skill_eligible[i] = (uma_rand_double() * 100.0 < wit_chance) ? 1 : 0;
        }
    }

    strat_grade = roster_style_aptitude(&cfg->card, cfg->style);
    r->adj_spd = uma_clamp(base_st[0] * calc_course_speed_mod(course, base_st) +
                           g_spd + single_mode + green_bonus[0], 1.0, (double)STAT_HARD_CAP);
    r->adj_sta = uma_clamp(base_st[1] + single_mode + green_bonus[1], 1.0, (double)STAT_HARD_CAP);
    r->adj_pwr = uma_clamp(base_st[2] + g_pwr + single_mode + green_bonus[2], 1.0, (double)STAT_HARD_CAP);
    r->adj_gut = uma_clamp(base_st[3] + single_mode + green_bonus[3], 1.0, (double)STAT_HARD_CAP);
    r->adj_wit = uma_clamp(base_st[4] * strategy_wit_mod(strat_grade) +
                           single_mode + green_bonus[4], 1.0, (double)STAT_HARD_CAP);

    r->max_hp = 0.8 * strat_hp_coef(cfg->style) * r->adj_sta + (double)course->distance_m;
    r->hp = r->max_hp;
    r->cur_spd = START_SPEED_MS;
    r->actual_spd = START_SPEED_MS;
    r->start_dash = 1;
    r->start_delay = uma_rand_range(0.0, 0.1) * delay_mult;
    r->pk_coef = 1.0;
    r->last_section = 0;

    rush_base = 6.5 / uma_log10(0.1 * r->adj_wit + 1.0);
    rush_base = rush_base * rush_base + rush_mod;
    if (rush_base < 1.0) {
        rush_base = 1.0;
    }
    if (uma_rand_double() * 100.0 < rush_base) {
        r->rush_section = uma_rand_int(2, 9);
    } else {
        r->rush_section = -1;
    }
}

static void plan_last_spurt(RacerState *r, const CourseSpec *course,
                            double base_speed, char dist_grade) {
    double v_base2 = calc_phase_base_target(base_speed, r->adj_spd, dist_grade, r->cfg->style, 2);
    double v_max = calc_max_spurt_speed(base_speed, r->adj_spd, r->adj_gut, dist_grade, r->cfg->style);
    double rem_dist = (double)course->distance_m - 60.0 - r->dist_m;
    double guts_mod = 1.0 + 200.0 / uma_sqrt(600.0 * r->adj_gut);
    double v;
    double accept_p;

    r->spurt_planned = 1;
    if (rem_dist <= 10.0) {
        r->spurt_target_spd = v_max;
        r->in_spurt = 1;
        return;
    }

    accept_p = 15.0 + 0.05 * r->adj_wit;
    for (v = v_max; v >= v_base2; v -= 0.1) {
        double time_needed = rem_dist / v;
        double drain_rate = 20.0 * ((v - base_speed + 12.0) * (v - base_speed + 12.0)) / 144.0 * guts_mod;
        double hp_needed = time_needed * drain_rate;
        if (r->hp >= hp_needed) {
            if (v >= v_max - 0.05 || uma_rand_double() * 100.0 < accept_p) {
                r->spurt_target_spd = v;
                r->in_spurt = 1;
                return;
            }
        }
    }
    r->spurt_target_spd = v_base2;
    r->in_spurt = 1;
}

static void push_event_feed(RaceResult *res, char *latest_line, int latest_sz, const char *msg) {
    if (latest_line != NULL && latest_sz > 0) {
        strncpy(latest_line, msg, (size_t)(latest_sz - 1));
        latest_line[latest_sz - 1] = '\0';
    }
    if (res != NULL && res->event_feed_count < MAX_EVENT_FEED) {
        strncpy(res->event_feed[res->event_feed_count], msg, 79);
        res->event_feed[res->event_feed_count][79] = '\0';
        res->event_feed_count++;
    }
}

static void apply_skill_effects(RacerState *r, RacerState *all, int n_runners, int self_idx,
                                unsigned int flags, double spd_v, double acc_v, double hp_v,
                                double base_dur, int course_dist_m, int is_unique, int unique_lv,
                                RaceResult *res, char *latest_line, int latest_sz, const char *sk_name) {
    double dur = base_dur * ((double)course_dist_m / 1000.0);
    double s_scale = is_unique ? unique_level_scale(unique_lv, 1) : 1.0;
    double o_scale = is_unique ? unique_level_scale(unique_lv, 0) : 1.0;
    char msg[80];
    int j;

    if (flags & EFF_TGT_SPD) {
        r->active_tgt_spd_mod = spd_v * s_scale;
        r->skill_tgt_rem = dur;
    }
    if (flags & EFF_CUR_SPD_DEC) {
        r->active_cur_spd_mod = spd_v * o_scale;
        r->skill_cur_rem = dur;
    }
    if (flags & EFF_ACCEL) {
        r->active_accel_mod = acc_v * o_scale;
        r->skill_acc_rem = dur;
    }
    if (flags & EFF_REC_HP) {
        double heal = r->max_hp * (hp_v * o_scale);
        r->hp = uma_clamp(r->hp + heal, 0.0, r->max_hp);
        if (r->phase >= 2) {
            r->spurt_planned = 0;
        }
    }
    if (flags & EFF_SELF_HP) {
        r->hp = uma_clamp(r->hp + r->max_hp * hp_v, 1.0, r->max_hp);
    }
    if (flags & EFF_SELF_SLOW) {
        r->active_cur_spd_mod += hp_v;
    }
    if (flags & EFF_LANE) {
        r->cur_spd += uma_sqrt(0.0002 * r->adj_pwr);
    }
    if (flags & EFF_OPP_DEBUFF_HP) {
        for (j = 0; j < n_runners; j++) {
            if (j != self_idx && !all[j].finished) {
                all[j].hp = uma_clamp(all[j].hp - all[j].max_hp * 0.02, 0.0, all[j].max_hp);
            }
        }
    }
    if (flags & EFF_OPP_DEBUFF_SPD) {
        for (j = 0; j < n_runners; j++) {
            if (j != self_idx && !all[j].finished) {
                all[j].cur_spd = uma_clamp(all[j].cur_spd - 0.15, 3.0, 30.0);
            }
        }
    }
    if (flags & EFF_RAND_2_GOLD) {
        r->hp = uma_clamp(r->hp + r->max_hp * 0.055, 0.0, r->max_hp);
        r->active_accel_mod += 0.30;
        r->skill_acc_rem = (r->skill_acc_rem > dur) ? r->skill_acc_rem : dur;
    }

    if (r->cfg->is_player || is_unique) {
        snprintf(msg, sizeof(msg), "%s: %s", r->cfg->card.name, sk_name);
        strncpy(r->last_event, sk_name, sizeof(r->last_event) - 1);
        r->last_event[sizeof(r->last_event) - 1] = '\0';
        push_event_feed(res, latest_line, latest_sz, msg);
    }
}

void simulate_race(const RacerConfig *configs, int n_runners, int course_idx,
                   GroundCondition ground, int is_career_mode,
                   const MonteCarloForecast *forecast,
                   RaceFrameHook hook, void *userdata,
                   RaceResult *out_result) {
    const CourseSpec *course;
    DistanceType dtype;
    double base_speed;
    if (configs == NULL) {
        return;
    }
    if (course_idx < 0 || course_idx >= COURSE_COUNT) {
        course_idx = 0;
    }
    course = &G1_COURSES[course_idx];
    dtype = course_distance_type(course->distance_m);
    base_speed = 20.0 - ((double)course->distance_m - 2000.0) / 1000.0;
    double ground_hp_mod = 1.0;
    RacerState runners[MAX_RUNNERS];
    int order[MAX_RUNNERS];
    int tmp_order[MAX_RUNNERS];
    double sim_time = 0.0;
    int tick = 0;
    int keyframe = 0;
    int all_finished = 0;
    char latest_event[80];
    int i, j;

    if (n_runners < 1) n_runners = 1;
    if (n_runners > MAX_RUNNERS) n_runners = MAX_RUNNERS;

    if (course->surface == SURF_TURF && (ground == GROUND_SOFT || ground == GROUND_HEAVY)) {
        ground_hp_mod = 1.02;
    } else if (course->surface == SURF_DIRT && ground == GROUND_SOFT) {
        ground_hp_mod = 1.01;
    } else if (course->surface == SURF_DIRT && ground == GROUND_HEAVY) {
        ground_hp_mod = 1.02;
    }

    latest_event[0] = '\0';
    if (out_result != NULL) {
        memset(out_result, 0, sizeof(*out_result));
        out_result->course_idx = course_idx;
        out_result->ground = ground;
        out_result->n_runners = n_runners;
    }

    for (i = 0; i < n_runners; i++) {
        init_runner(&runners[i], &configs[i], course, ground, is_career_mode);
        order[i] = i;
    }
    push_event_feed(out_result, latest_event, (int)sizeof(latest_event),
                    "Gates open! Race telemetry active.");

    while (!all_finished && tick < 5000) {
        int leader_idx = 0;
        double leader_dist = -1.0;
        double sec_len = (double)course->distance_m / 24.0;
        int fronts_nearby = 0;

        for (i = 0; i < n_runners; i++) {
            if (runners[i].dist_m > leader_dist) {
                leader_dist = runners[i].dist_m;
                leader_idx = i;
            }
        }

        for (i = 0; i < n_runners; i++) {
            if (!runners[i].finished && runners[i].cfg->style == STYLE_FRONT) {
                if (uma_fabs(leader_dist - runners[i].dist_m) <= 3.75) {
                    fronts_nearby++;
                }
            }
        }

        all_finished = 1;
        for (i = 0; i < n_runners; i++) {
            RacerState *r = &runners[i];
            char d_grade;
            char s_grade;
            int sec;
            double slope;
            double slope_mod = 0.0;
            double base_accel = BASE_ACCEL_FLAT;
            double min_speed;
            double base_tgt;
            double status_hp_mod = 1.0;
            double downhill_hp_mod = 1.0;
            double guts_late_mod = 1.0;
            double accel_val;
            double eff_dt = DT_SEC;

            if (r->finished) {
                continue;
            }
            all_finished = 0;

            if (tick == 0 && r->start_delay >= DT_SEC) {
                continue;
            }
            if (tick == 0 && r->start_delay > 0.0) {
                eff_dt = DT_SEC - r->start_delay;
            }

            d_grade = roster_distance_aptitude(&r->cfg->card, dtype);
            s_grade = (course->surface == SURF_TURF) ? r->cfg->card.apt.turf : r->cfg->card.apt.dirt;

            sec = (int)(r->dist_m / sec_len) + 1;
            if (sec < 1) sec = 1;
            if (sec > 24) sec = 24;
            r->phase = (sec <= 4) ? 0 : (sec <= 16 ? 1 : (sec <= 20 ? 2 : 3));

            if (sec != r->last_section) {
                double max_pct = (r->adj_wit / 5500.0) * uma_log10(r->adj_wit * 0.1);
                double min_pct = max_pct - 0.65;
                r->sec_rng_pct = uma_rand_range(min_pct, max_pct);
                r->last_section = sec;

                if (r->rush_section == sec && !r->is_rushed) {
                    r->is_rushed = 1;
                    r->rushed_timer = 12.0;
                    r->rushed_cd = 3.0;
                    if (r->cfg->is_player) {
                        push_event_feed(out_result, latest_event, (int)sizeof(latest_event),
                                        "ALERT: Runner RUSHED (1.6x HP burn)!");
                    }
                }
            }

            /* Tick down active timers */
            if (r->skill_tgt_rem > 0.0) {
                r->skill_tgt_rem -= eff_dt;
                if (r->skill_tgt_rem <= 0.0) r->active_tgt_spd_mod = 0.0;
            }
            if (r->skill_cur_rem > 0.0) {
                r->skill_cur_rem -= eff_dt;
                if (r->skill_cur_rem <= 0.0) {
                    /* Natural decel transfers current-speed mod into cur_spd on expiry. */
                    r->cur_spd += r->active_cur_spd_mod;
                    r->active_cur_spd_mod = 0.0;
                }
            }
            if (r->skill_acc_rem > 0.0) {
                r->skill_acc_rem -= eff_dt;
                if (r->skill_acc_rem <= 0.0) r->active_accel_mod = 0.0;
            }

            if (r->is_rushed) {
                r->rushed_timer -= eff_dt;
                r->rushed_cd -= eff_dt;
                if (r->rushed_cd <= 0.0) {
                    r->rushed_cd = 3.0;
                    if (uma_rand_double() < 0.55) {
                        r->is_rushed = 0;
                    }
                }
                if (r->rushed_timer <= 0.0) {
                    r->is_rushed = 0;
                }
            }

            /* Activate Unique (100% no Wit check) and eligible buyable skills */
            if (!r->unique_fired && r->phase >= r->cfg->card.unique.trigger_phase &&
                r->dist_m >= 120.0) {
                r->unique_fired = 1;
                apply_skill_effects(r, runners, n_runners, i,
                                    r->cfg->card.unique.effect_flags,
                                    r->cfg->card.unique.spd_val,
                                    r->cfg->card.unique.accel_val,
                                    r->cfg->card.unique.hp_val,
                                    r->cfg->card.unique.duration_sec,
                                    course->distance_m, 1, r->cfg->unique_level,
                                    out_result, latest_event, (int)sizeof(latest_event),
                                    r->cfg->card.unique.name);
            }
            for (j = 0; j < r->cfg->skill_count; j++) {
                const BuyableSkill *sk = &r->cfg->skills[j];
                if (!sk->is_green && r->skill_eligible[j] && !r->skill_fired[j] &&
                    r->phase >= sk->trigger_phase && r->dist_m >= 60.0) {
                    r->skill_fired[j] = 1;
                    apply_skill_effects(r, runners, n_runners, i, sk->effect_flags,
                                        (sk->effect_flags & EFF_TGT_SPD) ? sk->value : 0.0,
                                        (sk->effect_flags & EFF_ACCEL) ? sk->value : 0.0,
                                        (sk->effect_flags & EFF_REC_HP) ? sk->value : 0.0,
                                        sk->duration_sec, course->distance_m, 0, 1,
                                        out_result, latest_event, (int)sizeof(latest_event),
                                        sk->name);
                }
            }

            /* 2nd Anni Charge Up / Conserve Power banking in sections 1..10 */
            if (r->adj_pwr > 1200.0 && sec <= 10 && !r->is_rushed && !r->in_spot_struggle) {
                double style_c = (r->cfg->style == STYLE_PACE) ? 0.75 :
                                 (r->cfg->style == STYLE_END ? 0.70 : 1.00);
                double pk_c = (r->pk_coef < 0.99) ? 6.7 : 4.2;
                r->conserved_power += pk_c * style_c * eff_dt;
            }

            /* Position Keep (Sections 1..10) */
            if (sec <= 10) {
                double gap = leader_dist - r->dist_m;
                if (r->cfg->style == STYLE_FRONT || r->cfg->style == STYLE_RUNAWAY) {
                    r->pk_coef = (i != leader_idx) ? 1.05 : 1.00;
                } else {
                    double cf = 0.0008 * ((double)course->distance_m - 1000.0) + 1.0;
                    double min_g = (r->cfg->style == STYLE_PACE) ? 3.0 :
                                   (r->cfg->style == STYLE_LATE ? 6.5 * cf : 7.5 * cf);
                    double max_g = (r->cfg->style == STYLE_PACE) ? 5.0 * cf :
                                   (r->cfg->style == STYLE_LATE ? 7.0 * cf : 8.0 * cf);
                    if (gap > max_g) {
                        r->pk_coef = 1.04;
                    } else if (gap < min_g && r->skill_tgt_rem <= 0.0) {
                        r->pk_coef = (r->phase == 0) ? 0.915 : 0.945;
                    } else {
                        r->pk_coef = 1.00;
                    }
                }
            } else {
                r->pk_coef = 1.00;
            }

            /* Spot Struggle (Early/Mid Front vs Front clash) */
            if (r->cfg->style == STYLE_FRONT && sec <= 8 && r->dist_m >= 150.0 && fronts_nearby >= 2) {
                if (!r->in_spot_struggle) {
                    r->in_spot_struggle = 1;
                    r->spot_timer = uma_sqrt(700.0 * r->adj_gut) * 0.012 *
                                    strategy_wit_mod(roster_style_aptitude(&r->cfg->card, r->cfg->style));
                    r->conserved_power *= 0.95;
                }
            }
            if (r->in_spot_struggle) {
                r->spot_timer -= eff_dt;
                if (r->spot_timer <= 0.0 || sec >= 9) {
                    r->in_spot_struggle = 0;
                }
            }

            /* Last Spurt Planning on entering Phase 2 */
            if (r->phase >= 2 && !r->spurt_planned) {
                plan_last_spurt(r, course, base_speed, d_grade);
                if (r->adj_pwr > 1200.0 && r->conserved_power > 0.0) {
                    static const double dist_c[4] = { 0.45, 1.0, 0.875, 0.80 };
                    double cdur = r->conserved_power * uma_sqrt((double)course->distance_m) *
                                  dist_c[(int)dtype] / 1450.0;
                    if (cdur >= 0.2) {
                        r->charge_accel_rem = cdur;
                        r->charge_accel_val = uma_sqrt((r->adj_pwr - 1200.0) * 130.0) * 0.001;
                    }
                }
                if (r->cfg->is_player) {
                    push_event_feed(out_result, latest_event, (int)sizeof(latest_event),
                                    "PHASE 3/4: LAST SPURT ENGAGED!");
                }
            }

            /* Dueling on final straight */
            if (!r->duel_used && r->dist_m >= (double)course->final_straight_m &&
                r->hp >= r->max_hp * 0.15) {
                int near_rival = 0;
                for (j = 0; j < n_runners; j++) {
                    if (j != i && !runners[j].finished &&
                        uma_fabs(runners[j].dist_m - r->dist_m) < 3.0 &&
                        uma_fabs(runners[j].cur_spd - r->cur_spd) < 0.6) {
                        near_rival = 1;
                        break;
                    }
                }
                if (near_rival) {
                    r->duel_sustain += eff_dt;
                    if (r->duel_sustain >= 2.0) {
                        r->in_duel = 1;
                        r->duel_used = 1;
                        if (r->cfg->is_player) {
                            push_event_feed(out_result, latest_event, (int)sizeof(latest_event),
                                            "DUELING! Final straight Guts clash!");
                        }
                    }
                } else {
                    r->duel_sustain = 0.0;
                }
            }
            if (r->in_duel && r->hp < r->max_hp * 0.05) {
                r->in_duel = 0;
            }

            /* Uphills reduce base acceleration and apply a Power-scaled speed penalty. */
            slope = course_slope_at(course, r->dist_m);
            if (slope > 1.0) {
                slope_mod = -(slope * 200.0 / r->adj_pwr);
                base_accel = BASE_ACCEL_UPHILL;
                r->in_downhill = 0;
            } else if (slope < -1.0) {
                r->downhill_check_cd -= eff_dt;
                if (!r->in_downhill && r->downhill_check_cd <= 0.0) {
                    r->downhill_check_cd = 1.0;
                    if (uma_rand_double() * 100.0 < r->adj_wit * 0.04) {
                        r->in_downhill = 1;
                    }
                }
                if (r->in_downhill) {
                    slope_mod = 0.3 + uma_fabs(slope) / 10.0;
                    downhill_hp_mod = 0.4;
                }
            } else {
                r->in_downhill = 0;
            }

            min_speed = 0.85 * base_speed + uma_sqrt(200.0 * r->adj_gut) * 0.001;
            base_tgt = (r->in_spurt && r->phase >= 2)
                       ? r->spurt_target_spd
                       : calc_phase_base_target(base_speed, r->adj_spd, d_grade, r->cfg->style, r->phase);

            r->target_spd = (base_tgt * r->pk_coef) +
                            (r->in_spurt ? 0.0 : base_speed * r->sec_rng_pct / 100.0) +
                            r->active_tgt_spd_mod + slope_mod;

            if (r->in_spot_struggle) {
                r->target_spd += uma_pow(500.0 * r->adj_gut, 0.6) * 0.0001;
            }
            if (r->in_duel) {
                r->target_spd += uma_pow(200.0 * r->adj_gut, 0.708) * 0.0001;
            }
            if (r->hp <= 0.0) {
                r->target_spd = min_speed;
            }
            r->target_spd = uma_clamp(r->target_spd, min_speed, MAX_SPEED_MS);

            if (r->start_dash && r->cur_spd >= 0.85 * base_speed) {
                r->cur_spd = 0.85 * base_speed;
                r->start_dash = 0;
            }

            if (r->cur_spd <= r->target_spd) {
                accel_val = base_accel * uma_sqrt(500.0 * r->adj_pwr) *
                            strat_accel_coef(r->cfg->style, r->phase) *
                            surface_accel_mod(s_grade) * dist_accel_mod(d_grade) +
                            r->active_accel_mod + (r->start_dash ? START_DASH_ACCEL : 0.0);
                if (r->charge_accel_rem > 0.0) {
                    accel_val += r->charge_accel_val;
                    r->charge_accel_rem -= eff_dt;
                }
                if (r->in_duel) {
                    accel_val += uma_pow(160.0 * r->adj_gut, 0.59) * 0.0001;
                }
                r->cur_spd += accel_val * eff_dt;
                if (r->cur_spd > r->target_spd) {
                    r->cur_spd = r->target_spd;
                }
            } else {
                double dec = (r->hp <= 0.0) ? -1.2 :
                             (r->pk_coef < 0.99 ? -0.5 :
                              (r->phase == 0 ? -1.2 : (r->phase == 1 ? -0.8 : -1.0)));
                r->cur_spd += dec * eff_dt;
                if (r->cur_spd < r->target_spd) {
                    r->cur_spd = r->target_spd;
                }
            }
            if (!r->start_dash && r->cur_spd < min_speed) {
                r->cur_spd = min_speed;
            }

            if (r->is_rushed) status_hp_mod = 1.6;
            else if (r->in_spot_struggle) status_hp_mod = 1.4;
            else if (r->pk_coef < 0.99) status_hp_mod = 0.6;

            if (r->phase >= 2) {
                guts_late_mod = 1.0 + 200.0 / uma_sqrt(600.0 * r->adj_gut);
            }

            r->hp -= (20.0 * ((r->cur_spd - base_speed + 12.0) * (r->cur_spd - base_speed + 12.0)) / 144.0) *
                     status_hp_mod * downhill_hp_mod * ground_hp_mod * guts_late_mod * eff_dt;
            if (r->hp < 0.0) {
                r->hp = 0.0;
            }

            r->actual_spd = uma_clamp(r->cur_spd + r->active_cur_spd_mod, 1.0, MAX_SPEED_MS);
            r->dist_m += r->actual_spd * eff_dt;

            if (r->dist_m >= (double)course->distance_m) {
                double overshoot = r->dist_m - (double)course->distance_m;
                double frac = (r->actual_spd > 0.0) ? overshoot / r->actual_spd : 0.0;
                r->dist_m = (double)course->distance_m;
                r->finished = 1;
                r->finish_time = sim_time + eff_dt - frac;
                r->disp_time = r->finish_time * DISPLAY_TIME_SCALE;
            }
        }

        if (out_result != NULL && (tick % 18 == 0) && out_result->sample_count < MAX_TICK_SAMPLES) {
            RaceTickSample *smp = &out_result->samples[out_result->sample_count++];
            smp->sim_time = sim_time;
            smp->phase = runners[0].phase;
            smp->dist_m = runners[0].dist_m;
            smp->speed = runners[0].actual_spd;
            smp->hp_pct = (runners[0].max_hp > 0.0) ? (runners[0].hp / runners[0].max_hp) * 100.0 : 0.0;
            strncpy(smp->event_note, runners[0].last_event, sizeof(smp->event_note) - 1);
            smp->event_note[sizeof(smp->event_note) - 1] = '\0';
            runners[0].last_event[0] = '\0';
        }

        if (hook != NULL && (tick % 18 == 0 || all_finished)) {
            hook(keyframe++, sim_time, runners, n_runners, course, forecast, latest_event, userdata);
        }

        sim_time += DT_SEC;
        tick++;
    }

    if (out_result != NULL) {
        for (i = 0; i < n_runners; i++) {
            if (!runners[i].finished) {
                runners[i].finish_time = sim_time + ((double)course->distance_m - runners[i].dist_m) / 15.0;
                runners[i].disp_time = runners[i].finish_time * DISPLAY_TIME_SCALE;
            }
            out_result->configs[i] = configs[i];
            strncpy(out_result->runner_names[i], configs[i].card.name, 47);
            out_result->runner_names[i][47] = '\0';
            out_result->actual_times[i] = runners[i].finish_time;
            out_result->display_times[i] = runners[i].disp_time;
            out_result->end_hp_pct[i] = (runners[i].max_hp > 0.0)
                                        ? (runners[i].hp / runners[i].max_hp) * 100.0 : 0.0;
            order[i] = i;
        }
        merge_sort_standings_recursive(order, out_result->display_times, 0, n_runners - 1, tmp_order);
        for (i = 0; i < n_runners; i++) {
            out_result->order[i] = order[i];
        }
    }
}

void run_monte_carlo_forecast(const RacerConfig *configs, int n_runners,
                              int course_idx, GroundCondition ground,
                              int is_career_mode, int simulations,
                              MonteCarloForecast *out_forecast) {
    int wins[MAX_RUNNERS] = { 0 };
    int top3[MAX_RUNNERS] = { 0 };
    double sum_t[MAX_RUNNERS] = { 0.0 };
    RaceResult res;
    int s, i;

    if (configs == NULL || out_forecast == NULL) {
        return;
    }
    if (n_runners < 1) n_runners = 1;
    if (n_runners > MAX_RUNNERS) n_runners = MAX_RUNNERS;
    if (simulations < 1) simulations = 1;
    memset(out_forecast, 0, sizeof(*out_forecast));
    out_forecast->simulations = simulations;

    for (s = 0; s < simulations; s++) {
        simulate_race(configs, n_runners, course_idx, ground, is_career_mode,
                      NULL, NULL, NULL, &res);
        wins[res.order[0]]++;
        for (i = 0; i < n_runners; i++) {
            if (i < 3) {
                top3[res.order[i]]++;
            }
            sum_t[i] += res.display_times[i];
        }
    }

    for (i = 0; i < n_runners; i++) {
        out_forecast->win_prob[i] = ((double)wins[i] / (double)simulations) * 100.0;
        out_forecast->top3_prob[i] = ((double)top3[i] / (double)simulations) * 100.0;
        out_forecast->avg_finish_time[i] = sum_t[i] / (double)simulations;
    }
}

int calc_uma_rating(const StatBlock *st, int skill_count, int unique_lv) {
    int stat_sum = st->spd + st->sta + st->pwr + st->gut + st->wit;
    return stat_sum * 2 + skill_count * 420 + unique_lv * 340;
}

void format_rank_grade(int rating, char *out_grade, int out_size) {
    const char *g;
    if (rating >= 15800) g = "UG";
    else if (rating >= 14500) g = "SS";
    else if (rating >= 13500) g = "S+";
    else if (rating >= 12000) g = "S";
    else if (rating >= 10500) g = "A+";
    else if (rating >= 9000)  g = "A";
    else if (rating >= 7500)  g = "B+";
    else if (rating >= 6000)  g = "B";
    else g = "C";
    strncpy(out_grade, g, (size_t)(out_size - 1));
    out_grade[out_size - 1] = '\0';
}

void format_race_time(double sec, char *out, int out_size) {
    int total_cs;
    int mins;
    int secs;
    int cs;
    if (out == NULL || out_size <= 0) {
        return;
    }
    if (sec < 0.0 || sec != sec) {
        sec = 0.0;
    }
    total_cs = (int)(sec * 100.0 + 0.5);
    mins = total_cs / 6000;
    secs = (total_cs % 6000) / 100;
    cs = total_cs % 100;
    snprintf(out, (size_t)out_size, "%d:%02d.%02d", mins, secs, cs);
}

void format_margin(double lead_disp_time, double my_disp_time, char *out, int out_size) {
    double dt = my_disp_time - lead_disp_time;
    double dist = dt * 15.0;
    if (dt <= 0.005) {
        snprintf(out, (size_t)out_size, "---");
    } else if (dist <= 0.25) {
        snprintf(out, (size_t)out_size, "Nose");
    } else if (dist <= 0.50) {
        snprintf(out, (size_t)out_size, "Head");
    } else if (dist <= 0.90) {
        snprintf(out, (size_t)out_size, "Neck");
    } else {
        snprintf(out, (size_t)out_size, "%.1f L", dist / BASHIN_M);
    }
}
