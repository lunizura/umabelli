#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

#include "hud.h"
#include "math_util.h"
#include "physics.h"
#include "roster.h"
#include "scenario.h"
#include "support.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
static int g_win_console_saved = 0;
static UINT g_win_orig_out_cp = 0;
static UINT g_win_orig_in_cp = 0;
static DWORD g_win_orig_out_mode = 0;
static int g_win_orig_mode_valid = 0;
#endif

void hud_init_terminal(HudConfig *cfg) {
    const char *no_color;
    const char *term;

    if (cfg == NULL) {
        return;
    }

#ifdef _WIN32
    {
        HANDLE h_out = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;

        if (h_out != INVALID_HANDLE_VALUE && h_out != NULL && GetConsoleMode(h_out, &mode)) {
            if (!g_win_console_saved) {
                g_win_orig_out_cp = GetConsoleOutputCP();
                g_win_orig_in_cp = GetConsoleCP();
                g_win_orig_out_mode = mode;
                g_win_orig_mode_valid = 1;
                g_win_console_saved = 1;
            }

            if (!SetConsoleOutputCP(CP_UTF8)) {
                cfg->ascii_mode = 1;
            }
            SetConsoleCP(CP_UTF8);

            if ((mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0) {
                if (!SetConsoleMode(h_out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
                    cfg->palette = PAL_PLAIN;
                    cfg->ascii_mode = 1;
                }
            }
        }
    }
#endif

    no_color = getenv("NO_COLOR");
    if (no_color != NULL && no_color[0] != '\0') {
        cfg->palette = PAL_PLAIN;
    }

    term = getenv("TERM");
    if (term != NULL && strcmp(term, "dumb") == 0) {
        cfg->palette = PAL_PLAIN;
        cfg->ascii_mode = 1;
    }
}

void hud_shutdown_terminal(void) {
#ifdef _WIN32
    if (g_win_console_saved) {
        fflush(stdout);
        if (g_win_orig_out_cp != 0) {
            SetConsoleOutputCP(g_win_orig_out_cp);
        }
        if (g_win_orig_in_cp != 0) {
            SetConsoleCP(g_win_orig_in_cp);
        }
        if (g_win_orig_mode_valid) {
            HANDLE h_out = GetStdHandle(STD_OUTPUT_HANDLE);
            if (h_out != INVALID_HANDLE_VALUE && h_out != NULL) {
                SetConsoleMode(h_out, g_win_orig_out_mode);
            }
        }
        g_win_console_saved = 0;
        g_win_orig_mode_valid = 0;
    }
#endif
}

static const char *palette_ansi(HudPalette p) {
    switch (p) {
        case PAL_GREEN: return "\033[32m";
        case PAL_AMBER: return "\033[33m";
        case PAL_CYAN:  return "\033[36m";
        case PAL_SLATE: return "\033[94m";
        default:        return "";
    }
}

static const char *accent_ansi(HudPalette p) {
    switch (p) {
        case PAL_GREEN: return "\033[92m";
        case PAL_AMBER: return "\033[93m";
        case PAL_CYAN:  return "\033[96m";
        case PAL_SLATE: return "\033[97m";
        default:        return "";
    }
}

void hud_apply_palette(const HudConfig *cfg) {
    if (cfg->palette == PAL_PLAIN) {
        return;
    }
    printf("%s", palette_ansi(cfg->palette));
}

void hud_reset_color(const HudConfig *cfg) {
    if (cfg->palette == PAL_PLAIN) {
        return;
    }
    printf("\033[0m");
}

void hud_print_box_line(const HudConfig *cfg, char kind, int width) {
    const char *l;
    const char *m;
    const char *r;
    int i;

    if (cfg->ascii_mode) {
        l = "+";
        m = (kind == '=') ? "=" : "-";
        r = "+";
    } else {
        if (kind == 'T') {
            l = "\xE2\x94\x8C"; m = "\xE2\x94\x80"; r = "\xE2\x94\x90";
        } else if (kind == 'B') {
            l = "\xE2\x94\x94"; m = "\xE2\x94\x80"; r = "\xE2\x94\x98";
        } else {
            l = "\xE2\x94\x9C"; m = "\xE2\x94\x80"; r = "\xE2\x94\xA4";
        }
    }

    printf("  %s", l);
    for (i = 0; i < width - 2; i++) {
        printf("%s", m);
    }
    printf("%s\n", r);
}

static const char *vbar(const HudConfig *cfg) {
    return cfg->ascii_mode ? "|" : "\xE2\x94\x82";
}

void hud_print_banner(const HudConfig *cfg, const char *subtitle) {
    const char *vb = vbar(cfg);
    hud_apply_palette(cfg);
    hud_print_box_line(cfg, 'T', 84);
    printf("  %s %s[URA]%s %-74.74s %s\n",
           vb, accent_ansi(cfg->palette),
           (cfg->palette == PAL_PLAIN ? "" : palette_ansi(cfg->palette)),
           "UMABELLI // TRACEN COGITATOR (GLOBAL 2ND ANNI ENGINE)", vb);
    printf("  %s %-80.80s %s\n", vb, subtitle, vb);
    hud_print_box_line(cfg, 'B', 84);
    hud_reset_color(cfg);
}

static void build_hp_bar(double pct, char *out, int out_size, int width, int ascii_mode) {
    double clamped_pct;
    int filled;
    int i;
    int pos = 0;
    int stride = ascii_mode ? 1 : 3;

    if (out == NULL || out_size <= 0) {
        return;
    }
    if (width < 0) width = 0;
    if (pct != pct) {
        clamped_pct = 0.0;
    } else {
        clamped_pct = uma_clamp(pct, 0.0, 100.0);
    }
    filled = (int)((clamped_pct / 100.0) * (double)width + 0.5);
    if (filled < 0) filled = 0;
    if (filled > width) filled = width;

    for (i = 0; i < width && pos + stride < out_size; i++) {
        if (ascii_mode) {
            out[pos++] = (i < filled) ? '#' : '.';
        } else {
            const char *g = (i < filled) ? "\xE2\x96\x88" : "\xE2\x96\x91";
            out[pos++] = g[0];
            out[pos++] = g[1];
            out[pos++] = g[2];
        }
    }
    out[pos] = '\0';
}

void hud_render_race_frame(int keyframe_idx, double sim_time,
                           const RacerState *runners, int n_runners,
                           const CourseSpec *course,
                           const MonteCarloForecast *forecast,
                           const char *event_line, void *userdata) {
    const HudConfig *cfg = (const HudConfig *)userdata;
    char track_canvas[MAX_RUNNERS][TRACK_COLS + 1];
    const char *vb;
    char hp_bar[48];
    char row[128];
    const char *phase_names[4] = { "EARLY-RACE", "MID-RACE", "LATE-RACE", "LAST SPURT" };
    int leader_idx = 0;
    int phase_idx;
    int i, c;
    double p0_hp_pct;

    if (cfg == NULL || cfg->playback == PLAY_INSTANT || runners == NULL ||
        n_runners <= 0 || course == NULL || course->distance_m <= 0) {
        return;
    }
    vb = vbar(cfg);
    if (n_runners > MAX_RUNNERS) {
        n_runners = MAX_RUNNERS;
    }

    for (i = 0; i < n_runners; i++) {
        if (runners[i].dist_m > runners[leader_idx].dist_m) {
            leader_idx = i;
        }
    }

    /* Render 2D track canvas using pure 1-byte ASCII tokens so column alignment stays exact. */
    for (i = 0; i < n_runners; i++) {
        double frac = runners[i].dist_m / (double)course->distance_m;
        int col;
        char tag = runners[i].cfg->card.name[0];
        if (frac != frac) {
            frac = 0.0;
        }
        frac = uma_clamp(frac, 0.0, 1.0);
        col = (int)(frac * (double)(TRACK_COLS - 4));
        if (col < 0) col = 0;
        if (col > TRACK_COLS - 4) col = TRACK_COLS - 4;
        for (c = 0; c < TRACK_COLS; c++) {
            track_canvas[i][c] = '.';
        }
        track_canvas[i][TRACK_COLS] = '\0';
        track_canvas[i][col] = '[';
        track_canvas[i][col + 1] = tag;
        track_canvas[i][col + 2] = ']';
        track_canvas[i][col + 3] = runners[i].in_spurt ? '>' : '-';
    }

    hud_apply_palette(cfg);
    if (keyframe_idx == 0 && cfg->palette != PAL_PLAIN) {
        printf("\033[2J\033[H");
    } else if (cfg->palette != PAL_PLAIN && cfg->playback == PLAY_ANIMATED) {
        printf("\033[H");
    }

    phase_idx = runners[leader_idx].phase;
    if (phase_idx < 0) phase_idx = 0;
    if (phase_idx > 3) phase_idx = 3;

    hud_print_box_line(cfg, 'T', 84);
    snprintf(row, sizeof(row), "%-43.43s %4dm %-4s | SIM:%5.1fs | %-10.10s",
             course->name, course->distance_m, surface_name(course->surface),
             sim_time, phase_names[phase_idx]);
    printf("  %s %-80.80s %s\n", vb, row, vb);
    hud_print_box_line(cfg, 'M', 84);

    for (i = 0; i < n_runners; i++) {
        const char *flag = runners[i].finished ? "FIN" :
                           (runners[i].is_rushed ? "RSH" :
                           (runners[i].in_duel ? "DUL" :
                           (runners[i].in_spurt ? "SPT" : style_name(runners[i].cfg->style))));
        int is_p = runners[i].cfg->is_player;
        double disp_dist = (runners[i].dist_m != runners[i].dist_m)
                           ? 0.0 : uma_clamp(runners[i].dist_m, 0.0, 9999.0);
        double disp_spd = (runners[i].actual_spd != runners[i].actual_spd)
                          ? 0.0 : uma_clamp(runners[i].actual_spd, 0.0, 99.9);
        int dist_i = (int)(disp_dist + 0.5);
        int spd_t = (int)(disp_spd * 10.0 + 0.5);
        printf("  %s %sL%d %c |%.48s| %4dm %2d.%dm/s %-5.5s     %s %s\n",
               vb,
               (is_p && cfg->palette != PAL_PLAIN) ? accent_ansi(cfg->palette) : "",
               i + 1, is_p ? '*' : ' ',
               track_canvas[i], dist_i, spd_t / 10, spd_t % 10, flag,
               (is_p && cfg->palette != PAL_PLAIN) ? palette_ansi(cfg->palette) : "",
               vb);
    }

    hud_print_box_line(cfg, 'M', 84);
    p0_hp_pct = (runners[0].max_hp > 0.0) ? (runners[0].hp / runners[0].max_hp) * 100.0 : 0.0;
    if (p0_hp_pct != p0_hp_pct) {
        p0_hp_pct = 0.0;
    }
    p0_hp_pct = uma_clamp(p0_hp_pct, 0.0, 100.0);
    build_hp_bar(p0_hp_pct, hp_bar, (int)sizeof(hp_bar), 10, cfg->ascii_mode);
    printf("  %s YOU: %-16.16s | HP:[%s] %3.0f%% | MC Win:%5.1f%% Top3:%5.1f%%         %s\n",
           vb, runners[0].cfg->card.name, hp_bar, p0_hp_pct,
           forecast ? forecast->win_prob[0] : 0.0,
           forecast ? forecast->top3_prob[0] : 0.0, vb);
    printf("  %s LOG: %-75.75s %s\n", vb,
           (event_line != NULL && event_line[0] != '\0') ? event_line : "Nominal stride telemetry.", vb);
    hud_print_box_line(cfg, 'B', 84);
    hud_reset_color(cfg);
    fflush(stdout);

    if (cfg->playback == PLAY_ANIMATED) {
        uma_sleep_ms(140);
    } else if (cfg->playback == PLAY_STEP) {
        char tmp[16];
        printf("  [Step] Press Enter for next telemetry frame...");
        fflush(stdout);
        read_line(tmp, (int)sizeof(tmp));
    }
}

void hud_render_race_results(const HudConfig *cfg, const RaceResult *res,
                             const MonteCarloForecast *forecast) {
    const CourseSpec *course;
    const char *vb;
    double lead_time;
    char row[128];
    int cidx;
    int n_runners;
    int i;

    if (cfg == NULL || res == NULL || res->n_runners <= 0) {
        return;
    }
    cidx = (res->course_idx >= 0 && res->course_idx < COURSE_COUNT) ? res->course_idx : 0;
    n_runners = (res->n_runners > MAX_RUNNERS) ? MAX_RUNNERS : res->n_runners;
    course = &G1_COURSES[cidx];
    vb = vbar(cfg);
    lead_time = res->display_times[res->order[0]];

    hud_apply_palette(cfg);
    hud_print_box_line(cfg, 'T', 84);
    snprintf(row, sizeof(row), "OFFICIAL PHOTO FINISH // %-33.33s (%dm %-4s, %-5s)",
             course->name, course->distance_m, surface_name(course->surface),
             ground_name(res->ground));
    printf("  %s %-80.80s %s\n", vb, row, vb);
    hud_print_box_line(cfg, 'M', 84);
    printf("  %s %-80.80s %s\n", vb,
           "Pos | Runner                 | Style | DispTime | Margin  | EndHP | MC Win%", vb);
    for (i = 0; i < n_runners; i++) {
        int idx = res->order[i];
        int is_p = res->configs[idx].is_player;
        const char *rname = res->runner_names[idx][0] ? res->runner_names[idx] : res->configs[idx].card.name;
        char tbuf[16];
        char mbuf[16];
        format_race_time(res->display_times[idx], tbuf, (int)sizeof(tbuf));
        format_margin(lead_time, res->display_times[idx], mbuf, (int)sizeof(mbuf));
        snprintf(row, sizeof(row), "%2d  | %c %-20.20s | %-5.5s |  %-7s | %-7s | %4.0f%% | %5.1f%%",
                 i + 1, is_p ? '*' : ' ', rname,
                 style_name(res->configs[idx].style),
                 tbuf, mbuf, res->end_hp_pct[idx],
                 forecast ? forecast->win_prob[idx] : 0.0);
        printf("  %s %s%-80.80s%s %s\n",
               vb,
               (is_p && cfg->palette != PAL_PLAIN) ? accent_ansi(cfg->palette) : "",
               row,
               (is_p && cfg->palette != PAL_PLAIN) ? palette_ansi(cfg->palette) : "",
               vb);
    }
    hud_print_box_line(cfg, 'B', 84);
    hud_reset_color(cfg);
}

static int hud_is_summer_camp(const CareerState *cs) {
    if (cs->max_turns == CAREER_QUICK_TURNS) {
        return (cs->turn == 8 || cs->turn == 14);
    }
    return (cs->turn >= 37 && cs->turn <= 40) || (cs->turn >= 61 && cs->turn <= 64);
}

void hud_render_career_dashboard(const HudConfig *cfg, const CareerState *cs) {
    const ScenarioSpec *sc;
    const char *vb;
    char en_bar[48];
    char linebuf[256];
    int summer;
    int lv6_active;
    int godolphin_active;
    int byerley_active;
    int f, s;

    if (cfg == NULL || cs == NULL) {
        return;
    }
    sc = scenario_get(cs->scenario_id);
    vb = vbar(cfg);
    summer = hud_is_summer_camp(cs);
    lv6_active = (cs->scenario_id == SCEN_GRANDMASTERS && cs->gm.active_wisdom == GM_DARLEY);
    godolphin_active = (cs->scenario_id == SCEN_GRANDMASTERS && cs->gm.active_wisdom == GM_GODOLPHIN);
    byerley_active = (cs->scenario_id == SCEN_GRANDMASTERS && cs->gm.active_wisdom == GM_BYERLEY);

    build_hp_bar((double)cs->energy, en_bar, (int)sizeof(en_bar), 10, cfg->ascii_mode);
    hud_apply_palette(cfg);
    hud_print_box_line(cfg, 'T', 84);
    snprintf(linebuf, sizeof(linebuf), "%-5s [%2d/%2d]%s | %-18.18s %-17.17s | G1:%2d | Fans:%d",
             sc->short_name, cs->turn, cs->max_turns, summer ? " SUM" : "",
             cs->trainee.name, cs->trainee.title, cs->g1_wins, cs->fans);
    printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    snprintf(linebuf, sizeof(linebuf),
             "SPD:%4d STA:%4d PWR:%4d GUT:%4d WIT:%4d | SP:%4d | MOOD: %-6s",
             cs->stats.spd, cs->stats.sta, cs->stats.pwr, cs->stats.gut, cs->stats.wit,
             cs->skill_pts, mood_name(cs->mood));
    printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    snprintf(linebuf, sizeof(linebuf),
             "CAPS %4d/%4d/%4d/%4d/%4d | RaceBonus:+%d%% | FanBonus:+%d%%",
             cs->stat_caps.spd, cs->stat_caps.sta, cs->stat_caps.pwr,
             cs->stat_caps.gut, cs->stat_caps.wit,
             support_deck_race_bonus(cs->deck, cs->skills_head,
                 lv6_active ? 35 : 0),
             support_deck_fan_bonus(cs->deck));
    printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    printf("  %s ENERGY:[%s] %3d/100%-12.12s%-11.11s                               %s\n",
           vb, en_bar, cs->energy,
           cs->night_owl ? " [NIGHT OWL]" : "",
           cs->charming ? " [CHARMING]" : "", vb);

    if (cs->scenario_id == SCEN_UNITY_CUP) {
        int avg = unity_overall_team_avg(&cs->unity);
        snprintf(linebuf, sizeof(linebuf),
                 "UNITY TEAM: Rank %c (Avg %3d) | Gauge:%3d/100 | Bursts:%d | Wins:%d/5%s",
                 unity_team_rank_letter(avg), avg, cs->unity.burst_gauge,
                 cs->unity.spirit_burst_count, cs->unity.team_wins,
                 cs->unity.extreme_burst_mode ? " [EXTREME]" : "");
        printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    } else if (cs->scenario_id == SCEN_GRANDMASTERS) {
        const char *w_label = "Collecting";
        if (cs->gm.active_wisdom != GM_NONE) {
            w_label = gm_goddess_name(cs->gm.active_wisdom);
        } else if (cs->gm.wisdom_ready != GM_NONE) {
            w_label = "READY! [14] Activate";
        }
        snprintf(linebuf, sizeof(linebuf),
                 "TABLET [%c%c%c%c|%c%c%c%c] (%d/8) | Ins R%d B%d Y%d | %-26.26s",
                 gm_goddess_char(cs->gm.tablet[0]), gm_goddess_char(cs->gm.tablet[1]),
                 gm_goddess_char(cs->gm.tablet[2]), gm_goddess_char(cs->gm.tablet[3]),
                 gm_goddess_char(cs->gm.tablet[4]), gm_goddess_char(cs->gm.tablet[5]),
                 gm_goddess_char(cs->gm.tablet[6]), gm_goddess_char(cs->gm.tablet[7]),
                 cs->gm.tablet_count,
                 cs->gm.insight_lv[0], cs->gm.insight_lv[1], cs->gm.insight_lv[2],
                 w_label);
        printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    }

    hud_print_box_line(cfg, 'M', 84);
    printf("  %s %-80.80s %s\n", vb,
           "SUPPORT MATRIX (*C#=Rainbow, !=Hint, F=Friend, G=Group, max 5/fac)", vb);
    for (f = 0; f < 5; f++) {
        int card_cnt = 0;
        int rainbow = 0;
        int any_hint = 0;
        int disp_lv = summer ? 5 : cs->facility_lv[f];
        char lv_buf[24];
        char slots[128];
        char scen_tag[32];
        char badge[24];
        size_t pos = 0;
        slots[0] = '\0';
        scen_tag[0] = '\0';

        for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
            if (cs->support_grid[f][s] > 0) {
                const SupportCardSpec *sp = support_slot_spec(&cs->deck[s]);
                int is_rb = 0;
                int is_hint = (cs->support_hint_grid[f][s] > 0) || godolphin_active;
                const char *role = "";
                if (sp != NULL) {
                    if (byerley_active ||
                        ((int)sp->type == f && cs->deck[s].bond >= 80) ||
                        (sp->type == SUP_TYPE_GROUP && cs->deck[s].bond >= 80)) {
                        is_rb = 1;
                    }
                    if (sp->type == SUP_TYPE_FRIEND) role = "F";
                    else if (sp->type == SUP_TYPE_GROUP) role = "G";
                }
                card_cnt++;
                if (is_rb) rainbow = 1;
                if (is_hint) any_hint = 1;
                if (pos < sizeof(slots) - 1) {
                    int n = snprintf(slots + pos, sizeof(slots) - pos, "%sC%d%s%s%s ",
                                     is_rb ? "*" : "", s + 1, role,
                                     is_hint ? "!" : "", is_rb ? "*" : "");
                    if (n > 0) {
                        pos += (size_t)n;
                        if (pos >= sizeof(slots)) {
                            pos = sizeof(slots) - 1;
                        }
                    }
                }
            }
        }

        if (lv6_active) {
            snprintf(lv_buf, sizeof(lv_buf), "Lv5+");
        } else {
            snprintf(lv_buf, sizeof(lv_buf), "Lv.%d", disp_lv);
        }

        if (cs->scenario_id == SCEN_UNITY_CUP) {
            if (cs->unity.spirit_burst_ready[f]) {
                snprintf(scen_tag, sizeof(scen_tag), "[BURST!]");
            } else if (cs->unity.spirit_flame[f] > 0) {
                snprintf(scen_tag, sizeof(scen_tag), "[FLM x%d]", cs->unity.spirit_flame[f]);
            }
        } else if (cs->scenario_id == SCEN_GRANDMASTERS) {
            snprintf(scen_tag, sizeof(scen_tag), "[Frag:%c]",
                     gm_goddess_char(cs->gm.fac_fragment[f]));
        }

        if (rainbow && any_hint) {
            snprintf(badge, sizeof(badge), "[RNBW!]");
        } else if (rainbow) {
            snprintf(badge, sizeof(badge), "[RAINBOW]");
        } else if (any_hint) {
            snprintf(badge, sizeof(badge), "[HINT]");
        } else {
            badge[0] = '\0';
        }

        snprintf(linebuf, sizeof(linebuf), "[%d] %-3s %-4s (%d) %-9s %-8s | %-38.38s",
                 f + 1, stat_name(f), lv_buf, card_cnt, badge, scen_tag,
                 slots[0] ? slots : "(empty)");
        printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    }
    hud_print_box_line(cfg, 'B', 84);
    hud_reset_color(cfg);
}
