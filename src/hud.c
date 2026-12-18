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

void hud_render_career_dashboard(const HudConfig *cfg, const CareerState *cs) {
    const char *vb = vbar(cfg);
    char en_bar[48];
    char linebuf[128];
    int f, s;

    build_hp_bar((double)cs->energy, en_bar, (int)sizeof(en_bar), 10, cfg->ascii_mode);
    hud_apply_palette(cfg);
    hud_print_box_line(cfg, 'T', 84);
    snprintf(linebuf, sizeof(linebuf), "URA CAREER [%2d/%2d] | %-20.20s %-24.24s | G1:%2d",
             cs->turn, cs->max_turns, cs->trainee.name, cs->trainee.title, cs->g1_wins);
    printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    snprintf(linebuf, sizeof(linebuf), "SPD:%4d STA:%4d PWR:%4d GUT:%4d WIT:%4d | SP:%4d | MOOD: %-6s",
             cs->stats.spd, cs->stats.sta, cs->stats.pwr, cs->stats.gut, cs->stats.wit,
             cs->skill_pts, mood_name(cs->mood));
    printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    printf("  %s ENERGY:[%s] %3d/100%-12.12s                                          %s\n",
           vb, en_bar, cs->energy, cs->night_owl ? " [NIGHT OWL]" : "", vb);
    hud_print_box_line(cfg, 'M', 84);
    printf("  %s %-80.80s %s\n", vb, "2D SUPPORT MATRIX (Facility x 6 Support Cards)", vb);
    for (f = 0; f < 5; f++) {
        int card_cnt = 0;
        int rainbow = 0;
        char slots[48];
        int pos = 0;
        slots[0] = '\0';
        for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
            if (cs->support_grid[f][s] > 0) {
                int is_rb = (cs->deck[s].specialty_stat == f && cs->deck[s].bond >= 80);
                card_cnt++;
                if (is_rb) rainbow = 1;
                pos += snprintf(slots + pos, sizeof(slots) - (size_t)pos, "%sC%d%s ",
                                is_rb ? "*" : "", s + 1, is_rb ? "*" : "");
            }
        }
        snprintf(linebuf, sizeof(linebuf), "[%d] %-3s Lv.%d (%d cards) %-9s | %-38.38s",
                 f + 1, stat_name(f), cs->facility_lv[f], card_cnt,
                 rainbow ? "[RAINBOW]" : "",
                 slots[0] ? slots : "(empty)");
        printf("  %s %-80.80s %s\n", vb, linebuf, vb);
    }
    hud_print_box_line(cfg, 'B', 84);
    hud_reset_color(cfg);
}
