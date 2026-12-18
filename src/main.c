#include "career.h"
#include "hud.h"
#include "lists.h"
#include "math_util.h"
#include "physics.h"
#include "roster.h"
#include "scenario.h"
#include "support.h"
#include "telemetry.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define UMABELLI_VERSION "1.2.0"

static void menu_calendar_manager(AppContext *app) {
    int choice;
    do {
        calendar_display(app->cal_tail, app->cal_cur);
        printf("\n  [1] Advance Next Race (Rotate Circular List)\n");
        printf("  [2] Insert Custom/G1 Race\n");
        printf("  [3] Search Race\n");
        printf("  [4] Delete Race\n");
        printf("  [0] Back\n");
        choice = read_int_range("  Choice: ", 0, 4);

        if (choice == 1) {
            calendar_advance(&app->cal_cur);
            printf("  Rotated to next scheduled race.\n");
        } else if (choice == 2) {
            int i, cidx, yr;
            char label[32];
            char cname[48];
            for (i = 0; i < COURSE_COUNT; i++) {
                printf("  %2d. %s (%dm)\n", i + 1, G1_COURSES[i].name, G1_COURSES[i].distance_m);
            }
            cidx = read_int_range("  Base Course # (1..14): ", 1, COURSE_COUNT) - 1;
            yr = read_int_range("  Year (1=Junior, 2=Classic, 3=Senior): ", 1, 3);
            read_nonempty_string("  Season Label (e.g. Senior Dec): ", label, (int)sizeof(label));
            read_nonempty_string("  Race Title: ", cname, (int)sizeof(cname));
            calendar_insert(&app->cal_tail, cidx, yr, label, 1, cname);
            printf("  Inserted into circular G1 calendar.\n");
        } else if (choice == 3) {
            char q[48];
            CalendarNode *found;
            read_nonempty_string("  Search query: ", q, (int)sizeof(q));
            found = calendar_search(app->cal_tail, q);
            if (found != NULL) {
                printf("  Found: %s -> %s (%dm)\n",
                       found->season_label,
                       found->is_custom ? found->custom_name : G1_COURSES[found->course_idx].name,
                       G1_COURSES[found->course_idx].distance_m);
            } else {
                printf("  [!] Race not found.\n");
            }
        } else if (choice == 4) {
            char q[48];
            read_nonempty_string("  Race name/label to delete: ", q, (int)sizeof(q));
            printf("  %s\n", calendar_delete_by_name(&app->cal_tail, &app->cal_cur, q)
                           ? "Deleted." : "Not found.");
        }
    } while (choice != 0);
}

static void menu_hall_of_fame(AppContext *app) {
    int choice;
    do {
        hof_display(app->hof_head);
        printf("\n  [1] Sort by Rating (Recursive MergeSort)\n");
        printf("  [2] Inspect 3-Generation Pedigree Tree (Recursive)\n");
        printf("  [3] Search Veteran by Name\n");
        printf("  [4] Delete Veteran by UID\n");
        printf("  [5] Reset to Default 6 Legends\n");
        printf("  [0] Back\n");
        choice = read_int_range("  Choice: ", 0, 5);

        if (choice == 1) {
            app->hof_head = merge_sort_veterans_recursive(app->hof_head);
            hof_save_to_file(app->hof_head, "umabelli_hof.txt");
            printf("  Sorted via recursive MergeSort.\n");
        } else if (choice == 2) {
            int uid = read_int_range("  Enter Veteran UID: ", 1, 9999);
            const VeteranNode *v = hof_find_by_uid(app->hof_head, uid);
            if (v == NULL) {
                printf("  [!] UID not found.\n");
            } else {
                StatBlock bonus = { 0, 0, 0, 0, 0 };
                printf("\n  Pedigree for %s %s [UID %d]:\n", v->name, v->title, v->uid);
                print_pedigree_tree_recursive(app->hof_head, v->parent1_uid, 0);
                print_pedigree_tree_recursive(app->hof_head, v->parent2_uid, 0);
                calc_pedigree_spark_recursive(app->hof_head, v->parent1_uid, 0, &bonus);
                calc_pedigree_spark_recursive(app->hof_head, v->parent2_uid, 0, &bonus);
                printf("  Total Inherited Legacy Bonus: +%d SPD +%d STA +%d PWR +%d GUT +%d WIT\n",
                       bonus.spd, bonus.sta, bonus.pwr, bonus.gut, bonus.wit);
                press_enter_to_continue();
            }
        } else if (choice == 3) {
            char q[48];
            VeteranNode *v;
            read_nonempty_string("  Search name/title: ", q, (int)sizeof(q));
            v = hof_search_by_name(app->hof_head, q);
            if (v != NULL) {
                printf("  Found [UID %d]: %s %s | Rating: %d (%s)\n",
                       v->uid, v->name, v->title, v->rating, v->rank_grade);
            } else {
                printf("  [!] Not found.\n");
            }
        } else if (choice == 4) {
            int uid = read_int_range("  Enter UID to delete: ", 1, 9999);
            if (hof_delete_by_uid(&app->hof_head, uid)) {
                hof_save_to_file(app->hof_head, "umabelli_hof.txt");
                printf("  Deleted UID %d.\n", uid);
            } else {
                printf("  [!] UID not found.\n");
            }
        } else if (choice == 5) {
            hof_free(&app->hof_head);
            app->next_uid = 1;
            hof_seed_defaults(&app->hof_head, &app->next_uid);
            app->hof_head = merge_sort_veterans_recursive(app->hof_head);
            hof_save_to_file(app->hof_head, "umabelli_hof.txt");
            printf("  Restored default Hall of Fame legends.\n");
        }
    } while (choice != 0);
}

static void menu_hud_settings(HudConfig *hud) {
    int choice;
    do {
        printf("\n  === COGITATOR HUD SETTINGS ===\n");
        printf("  [1] Phosphor Palette (0=Green, 1=Amber, 2=Cyan, 3=Slate, 4=Plain)\n");
        printf("  [2] Race Playback (0=Animated, 1=Step-by-Step, 2=Instant Skip)\n");
        printf("  [3] Border Mode (0=Unicode Box-Drawing, 1=Plain ASCII)\n");
        printf("  [0] Back\n");
        choice = read_int_range("  Choice: ", 0, 3);
        if (choice == 1) {
            hud->palette = (HudPalette)read_int_range("  Palette (0..4): ", 0, 4);
        } else if (choice == 2) {
            hud->playback = (PlaybackMode)read_int_range("  Playback (0..2): ", 0, 2);
        } else if (choice == 3) {
            hud->ascii_mode = read_int_range("  ASCII Mode (0=Unicode, 1=ASCII): ", 0, 1);
        }
    } while (choice != 0);
}

static void menu_roster_and_custom(AppContext *app) {
    int choice;
    UmaCard tmp;
    do {
        printf("\n  === ROSTER & CUSTOM UMA ===\n");
        printf("  [1] Browse / Search All %d Global Cards\n", ROSTER_COUNT);
        printf("  [2] Create Custom Uma\n");
        printf("  [0] Back\n");
        choice = read_int_range("  Choice: ", 0, 2);
        if (choice == 1) {
            if (roster_browse_and_pick(&app->custom_uma, app->has_custom_uma, &tmp)) {
                printf("  Unique: %s | Growth: %d/%d/%d/%d/%d\n",
                       tmp.unique.name, tmp.growth.spd, tmp.growth.sta,
                       tmp.growth.pwr, tmp.growth.gut, tmp.growth.wit);
                press_enter_to_continue();
            }
        } else if (choice == 2) {
            roster_create_custom_uma(&app->custom_uma,
                                     app->custom_name, (int)sizeof(app->custom_name),
                                     app->custom_title, (int)sizeof(app->custom_title));
            app->has_custom_uma = 1;
        }
    } while (choice != 0);
}

static void print_cli_usage(const char *prog) {
    printf("UMABELLI // Tracen Cogitator v%s (Pure ISO C11)\n", UMABELLI_VERSION);
    printf("Usage: %s [options]\n\n", prog);
    printf("Display & Runtime Options:\n");
    printf("  -h, --help                 Show this help message and exit\n");
    printf("  -v, --version              Show version info and exit\n");
    printf("      --ascii                Use plain ASCII borders (+, -, |)\n");
    printf("      --no-color, --plain    Disable ANSI phosphor colors (also honors NO_COLOR)\n");
    printf("      --palette <name>       green | amber | cyan | slate | plain\n");
    printf("      --playback <mode>      animated | step | instant\n");
    printf("      --seed <uint>          Set deterministic RNG seed\n\n");
    printf("Headless & Inspection Options:\n");
    printf("      --list-courses         List all %d real JRA/NAR G1 courses and exit\n", COURSE_COUNT);
    printf("      --list-roster [query]  List all %d Global Umas (optionally filtered) and exit\n", ROSTER_COUNT);
    printf("      --list-supports [q]    List all %d Support Cards (optionally filtered) and exit\n", SUPPORT_CATALOG_COUNT);
    printf("      --list-scenarios       List all %d playable training scenarios and exit\n", SCENARIO_COUNT);
    printf("      --quick-sim            Run a headless exhibition race + Monte Carlo forecast\n");
    printf("      --course <0..%d>       Course index for --quick-sim (default: 11, Arima Kinen)\n", COURSE_COUNT - 1);
    printf("      --ground <cond>        firm | good | soft | heavy (default: firm)\n");
    printf("      --uma <id>             Player Uma card ID for --quick-sim (default: 100701)\n");
    printf("      --sims <N>             Monte Carlo iterations, 1..5000 (default: 200)\n");
    printf("      --csv <path>           Export tick-by-tick telemetry CSV after --quick-sim\n");
    printf("      --report <path>        Export race standings report TXT after --quick-sim\n");
}

static int parse_uint_arg(const char *s, unsigned int *out) {
    char *endp = NULL;
    unsigned long v;
    if (s == NULL || !isdigit((unsigned char)s[0])) {
        return 0;
    }
    errno = 0;
    v = strtoul(s, &endp, 10);
    if (errno == ERANGE || endp == NULL || *endp != '\0' || v > (unsigned long)UINT_MAX) {
        return 0;
    }
    *out = (unsigned int)v;
    return 1;
}

static int parse_palette_arg(const char *s, HudPalette *out) {
    if (str_equals_ci(s, "green")) { *out = PAL_GREEN; return 1; }
    if (str_equals_ci(s, "amber")) { *out = PAL_AMBER; return 1; }
    if (str_equals_ci(s, "cyan"))  { *out = PAL_CYAN;  return 1; }
    if (str_equals_ci(s, "slate")) { *out = PAL_SLATE; return 1; }
    if (str_equals_ci(s, "plain")) { *out = PAL_PLAIN; return 1; }
    return 0;
}

static int parse_playback_arg(const char *s, PlaybackMode *out) {
    if (str_equals_ci(s, "animated")) { *out = PLAY_ANIMATED; return 1; }
    if (str_equals_ci(s, "step"))     { *out = PLAY_STEP;     return 1; }
    if (str_equals_ci(s, "instant"))  { *out = PLAY_INSTANT;  return 1; }
    return 0;
}

static int parse_ground_arg(const char *s, GroundCondition *out) {
    if (str_equals_ci(s, "firm"))  { *out = GROUND_FIRM;  return 1; }
    if (str_equals_ci(s, "good"))  { *out = GROUND_GOOD;  return 1; }
    if (str_equals_ci(s, "soft"))  { *out = GROUND_SOFT;  return 1; }
    if (str_equals_ci(s, "heavy")) { *out = GROUND_HEAVY; return 1; }
    return 0;
}

static void cli_list_courses(void) {
    int i;
    printf("ID | Course                             | Dist  | Surf | Slopes | Straight\n");
    printf("---+------------------------------------+-------+------+--------+---------\n");
    for (i = 0; i < COURSE_COUNT; i++) {
        const CourseSpec *c = &G1_COURSES[i];
        printf("%2d | %-34.34s | %4dm | %-4s | %6d | %4dm\n",
               i, c->name, c->distance_m, surface_name(c->surface),
               c->slope_count, c->final_straight_m);
    }
}

static void cli_list_roster(const char *query) {
    int i;
    int shown = 0;
    printf("ID     | R | Name                   | Title                    | T/D | S/M/M/L | F/P/L/E\n");
    printf("-------+---+------------------------+--------------------------+-----+---------+--------\n");
    for (i = 0; i < ROSTER_COUNT; i++) {
        const UmaCard *u = &GLOBAL_ROSTER[i];
        if (query != NULL && query[0] != '\0' &&
            !str_contains_ci(u->name, query) && !str_contains_ci(u->title, query)) {
            continue;
        }
        printf("%6d | %d | %-22.22s | %-24.24s | %c/%c | %c/%c/%c/%c | %c/%c/%c/%c\n",
               u->id, u->rarity, u->name, u->title,
               u->apt.turf, u->apt.dirt,
               u->apt.sprint, u->apt.mile, u->apt.medium, u->apt.long_dist,
               u->apt.front, u->apt.pace, u->apt.late, u->apt.end_closer);
        shown++;
    }
    printf("Total shown: %d / %d\n", shown, ROSTER_COUNT);
}

static int run_headless_quick_sim(const HudConfig *hud, int course_idx, GroundCondition ground,
                                  int uma_id, int sims, unsigned int seed,
                                  const char *csv_path, const char *report_path) {
    const UmaCard *player = roster_find_by_id(uma_id);
    const CourseSpec *course = &G1_COURSES[course_idx];
    DistanceType dtype = course_distance_type(course->distance_m);
    RacerConfig field[MAX_RUNNERS];
    int used_ids[MAX_RUNNERS];
    MonteCarloForecast mc;
    RaceResult res;
    int i, j;
    char subtitle[96];

    if (player == NULL) {
        fprintf(stderr, "Error: unknown Uma card ID %d. Use --list-roster to inspect IDs.\n", uma_id);
        return 2;
    }

    memset(field, 0, sizeof(field));
    field[0].card = *player;
    field[0].style = roster_best_style(player);
    field[0].mood = MOOD_GREAT;
    field[0].unique_level = 4;
    field[0].is_player = 1;
    field[0].stats.spd = 1150 + player->base.spd - 85;
    field[0].stats.sta = (int)((double)course->distance_m * 0.30) + 290;
    field[0].stats.pwr = 1050 + player->base.pwr - 85;
    field[0].stats.gut = 640;
    field[0].stats.wit = 720;
    field[0].skill_count = 3;
    field[0].skills[0] = BUYABLE_SKILLS[0];
    field[0].skills[1] = BUYABLE_SKILLS[3];
    field[0].skills[2] = BUYABLE_SKILLS[6];
    used_ids[0] = player->id;

    for (i = 1; i < MAX_RUNNERS; i++) {
        int picked = -1;
        int tries;
        for (tries = 0; tries < 250; tries++) {
            int cand = uma_rand_int(0, ROSTER_COUNT - 1);
            const UmaCard *u = &GLOBAL_ROSTER[cand];
            char sa = (course->surface == SURF_TURF) ? u->apt.turf : u->apt.dirt;
            char da = roster_distance_aptitude(u, dtype);
            int dup = 0;
            for (j = 0; j < i; j++) {
                if (used_ids[j] == u->id) { dup = 1; break; }
            }
            if (!dup && aptitude_rank_value(sa) >= 5 && aptitude_rank_value(da) >= 4) {
                picked = cand;
                break;
            }
        }
        if (picked < 0) {
            for (tries = 0; tries < ROSTER_COUNT; tries++) {
                int cand = (i * 13 + tries) % ROSTER_COUNT;
                int dup = 0;
                for (j = 0; j < i; j++) {
                    if (used_ids[j] == GLOBAL_ROSTER[cand].id) { dup = 1; break; }
                }
                if (!dup) { picked = cand; break; }
            }
        }
        used_ids[i] = GLOBAL_ROSTER[picked].id;
        field[i].card = GLOBAL_ROSTER[picked];
        field[i].style = roster_best_style(&field[i].card);
        field[i].mood = (MoodLevel)uma_rand_int(MOOD_NORMAL, MOOD_GREAT);
        field[i].unique_level = 4;
        field[i].is_player = 0;
        field[i].stats.spd = 1120 + uma_rand_int(-40, 40);
        field[i].stats.sta = (int)((double)course->distance_m * 0.29) + 270 + uma_rand_int(-30, 45);
        field[i].stats.pwr = 1020 + uma_rand_int(-40, 40);
        field[i].stats.gut = 620 + uma_rand_int(-30, 40);
        field[i].stats.wit = 700 + uma_rand_int(-30, 45);
        field[i].skill_count = 2;
        field[i].skills[0] = BUYABLE_SKILLS[0];
        field[i].skills[1] = BUYABLE_SKILLS[4];
    }

    snprintf(subtitle, sizeof(subtitle),
             "HEADLESS QUICK-SIM | Seed:%u | Monte Carlo N=%d | ISO C11", seed, sims);
    hud_print_banner(hud, subtitle);

    run_monte_carlo_forecast(field, MAX_RUNNERS, course_idx, ground, 0, sims, &mc);
    printf("\n  Pre-Race Monte Carlo Forecast (N=%d):\n", sims);
    for (i = 0; i < MAX_RUNNERS; i++) {
        char tbuf[16];
        format_race_time(mc.avg_finish_time[i], tbuf, (int)sizeof(tbuf));
        printf("    L%d %c %-20.20s | Win: %5.1f%% | Top-3: %5.1f%% | Avg: %s\n",
               i + 1, field[i].is_player ? '*' : ' ', field[i].card.name,
               mc.win_prob[i], mc.top3_prob[i], tbuf);
    }
    printf("\n");

    simulate_race(field, MAX_RUNNERS, course_idx, ground, 0, &mc, NULL, NULL, &res);
    hud_render_race_results(hud, &res, &mc);

    if (res.event_feed_count > 0) {
        int lim = (res.event_feed_count < 8) ? res.event_feed_count : 8;
        printf("\n  Key Telemetry Events:\n");
        for (i = 0; i < lim; i++) {
            printf("    - %s\n", res.event_feed[i]);
        }
    }

    if (csv_path != NULL) {
        int ok = telemetry_export_race_csv(&res, csv_path);
        printf("  CSV export (%s): %s\n", csv_path, ok ? "OK" : "FAIL");
        if (!ok) return 1;
    }
    if (report_path != NULL) {
        int ok = telemetry_export_report_txt(&res, report_path);
        printf("  Report export (%s): %s\n", report_path, ok ? "OK" : "FAIL");
        if (!ok) return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    AppContext app;
    int choice;
    int i;
    int quick_sim = 0;
    int list_courses = 0;
    int list_roster = 0;
    int list_supports = 0;
    int list_scenarios = 0;
    const char *roster_query = NULL;
    const char *support_query = NULL;
    int course_idx = 11; /* Arima Kinen (Nakayama 2500m Turf) */
    GroundCondition ground = GROUND_FIRM;
    int uma_id = 100701; /* Gold Ship */
    int sims = 200;
    int has_seed = 0;
    unsigned int seed = 0u;
    int has_palette_override = 0;
    HudPalette palette_override = PAL_GREEN;
    int has_ascii_override = 0;
    int has_playback_override = 0;
    PlaybackMode playback_override = PLAY_ANIMATED;
    const char *csv_path = NULL;
    const char *report_path = NULL;

    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            print_cli_usage(argv[0]);
            return 0;
        } else if (strcmp(arg, "-v") == 0 || strcmp(arg, "--version") == 0) {
            printf("umabelli %s (ISO C11, %d Global Umas, %d Supports, %d Scenarios, %d G1 Courses)\n",
                   UMABELLI_VERSION, ROSTER_COUNT, SUPPORT_CATALOG_COUNT, SCENARIO_COUNT, COURSE_COUNT);
            return 0;
        } else if (strcmp(arg, "--ascii") == 0) {
            has_ascii_override = 1;
        } else if (strcmp(arg, "--no-color") == 0 || strcmp(arg, "--plain") == 0) {
            has_palette_override = 1;
            palette_override = PAL_PLAIN;
        } else if (strcmp(arg, "--palette") == 0) {
            if (i + 1 >= argc || !parse_palette_arg(argv[++i], &palette_override)) {
                fprintf(stderr, "Error: --palette requires one of: green, amber, cyan, slate, plain\n");
                return 2;
            }
            has_palette_override = 1;
        } else if (strcmp(arg, "--playback") == 0) {
            if (i + 1 >= argc || !parse_playback_arg(argv[++i], &playback_override)) {
                fprintf(stderr, "Error: --playback requires one of: animated, step, instant\n");
                return 2;
            }
            has_playback_override = 1;
        } else if (strcmp(arg, "--seed") == 0) {
            if (i + 1 >= argc || !parse_uint_arg(argv[++i], &seed)) {
                fprintf(stderr, "Error: --seed requires a non-negative integer\n");
                return 2;
            }
            has_seed = 1;
        } else if (strcmp(arg, "--list-courses") == 0) {
            list_courses = 1;
        } else if (strcmp(arg, "--list-roster") == 0) {
            list_roster = 1;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                roster_query = argv[++i];
            }
        } else if (strcmp(arg, "--list-supports") == 0) {
            list_supports = 1;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                support_query = argv[++i];
            }
        } else if (strcmp(arg, "--list-scenarios") == 0) {
            list_scenarios = 1;
        } else if (strcmp(arg, "--quick-sim") == 0) {
            quick_sim = 1;
        } else if (strcmp(arg, "--course") == 0) {
            unsigned int val = 0;
            if (i + 1 >= argc || !parse_uint_arg(argv[++i], &val) || val >= (unsigned int)COURSE_COUNT) {
                fprintf(stderr, "Error: --course requires an integer in 0..%d\n", COURSE_COUNT - 1);
                return 2;
            }
            course_idx = (int)val;
        } else if (strcmp(arg, "--ground") == 0) {
            if (i + 1 >= argc || !parse_ground_arg(argv[++i], &ground)) {
                fprintf(stderr, "Error: --ground requires one of: firm, good, soft, heavy\n");
                return 2;
            }
        } else if (strcmp(arg, "--uma") == 0) {
            unsigned int val = 0;
            if (i + 1 >= argc || !parse_uint_arg(argv[++i], &val)) {
                fprintf(stderr, "Error: --uma requires a numeric card ID\n");
                return 2;
            }
            uma_id = (int)val;
        } else if (strcmp(arg, "--sims") == 0) {
            unsigned int val = 0;
            if (i + 1 >= argc || !parse_uint_arg(argv[++i], &val) || val < 1u || val > 5000u) {
                fprintf(stderr, "Error: --sims requires an integer in 1..5000\n");
                return 2;
            }
            sims = (int)val;
        } else if (strcmp(arg, "--csv") == 0) {
            if (i + 1 >= argc || argv[i + 1][0] == '\0' || argv[i + 1][0] == '-') {
                fprintf(stderr, "Error: --csv requires a non-empty file path\n");
                return 2;
            }
            csv_path = argv[++i];
        } else if (strcmp(arg, "--report") == 0) {
            if (i + 1 >= argc || argv[i + 1][0] == '\0' || argv[i + 1][0] == '-') {
                fprintf(stderr, "Error: --report requires a non-empty file path\n");
                return 2;
            }
            report_path = argv[++i];
        } else {
            fprintf(stderr, "Error: unknown option '%s'. Try --help.\n", arg);
            return 2;
        }
    }

    if (list_courses) {
        cli_list_courses();
    }
    if (list_roster) {
        cli_list_roster(roster_query);
    }
    if (list_supports) {
        support_list_catalog_cli(support_query);
    }
    if (list_scenarios) {
        scenario_list_cli();
    }
    if (list_courses || list_roster || list_supports || list_scenarios) {
        return 0;
    }
    if (!quick_sim && (csv_path != NULL || report_path != NULL)) {
        fprintf(stderr, "Error: --csv and --report require --quick-sim\n");
        return 2;
    }

    memset(&app, 0, sizeof(app));
    app.next_uid = 1;
    app.hud.palette = PAL_GREEN;
    app.hud.playback = PLAY_ANIMATED;
    app.hud.ascii_mode = 0;

    hud_init_terminal(&app.hud);
    if (has_palette_override) {
        app.hud.palette = palette_override;
    }
    if (has_ascii_override) {
        app.hud.ascii_mode = 1;
    }
    if (has_playback_override) {
        app.hud.playback = playback_override;
    }

    if (!has_seed) {
        seed = (unsigned int)time(NULL);
    }
    uma_rng_seed(seed);

    if (quick_sim) {
        int rc = run_headless_quick_sim(&app.hud, course_idx, ground, uma_id, sims, seed, csv_path, report_path);
        hud_shutdown_terminal();
        return rc;
    }
    calendar_init_default(&app.cal_tail, &app.cal_cur);
    if (hof_load_from_file(&app.hof_head, &app.next_uid, "umabelli_hof.txt") == 0) {
        hof_seed_defaults(&app.hof_head, &app.next_uid);
        app.hof_head = merge_sort_veterans_recursive(app.hof_head);
    }

    do {
        hud_print_banner(&app.hud, "118 Umas | 22 Supports | 3 Scenarios | 14 G1 Courses | Pure ISO C11");
        printf("  [1] Start New Career (URA Finals / Unity Cup / Grandmasters)\n");
        printf("  [2] Quick G1 Exhibition Race (Instant Monte Carlo + Track Sim)\n");
        printf("  [3] Browse 118 Global Umas & Custom Creator\n");
        printf("  [4] G1 Race Calendar Manager (Circular Linked List)\n");
        printf("  [5] Hall of Fame & 3-Gen Pedigree (SLL + Recursive MergeSort)\n");
        printf("  [6] Export Last Race Forensic Telemetry (CSV / TXT)\n");
        printf("  [7] HUD Settings (Palette / Playback / ASCII Fallback)\n");
        printf("  [8] Browse Support Card Catalog (%d Cards: SSR / SR / R)\n", SUPPORT_CATALOG_COUNT);
        printf("  [0] Exit\n");

        choice = read_int_range("\n  Select Menu [0..8]: ", 0, 8);
        switch (choice) {
            case 1:
                run_career_session(&app);
                break;
            case 2:
                run_exhibition_race_wizard(&app);
                break;
            case 3:
                menu_roster_and_custom(&app);
                break;
            case 4:
                menu_calendar_manager(&app);
                break;
            case 5:
                menu_hall_of_fame(&app);
                break;
            case 6:
                if (!app.has_last_race) {
                    printf("  [!] Run a race first before exporting telemetry.\n");
                } else {
                    int ok_csv = telemetry_export_race_csv(&app.last_race, "umabelli_telemetry.csv");
                    int ok_txt = telemetry_export_report_txt(&app.last_race, "umabelli_report.txt");
                    printf("  Exported: umabelli_telemetry.csv (%s), umabelli_report.txt (%s)\n",
                           ok_csv ? "OK" : "FAIL", ok_txt ? "OK" : "FAIL");
                }
                break;
            case 7:
                menu_hud_settings(&app.hud);
                break;
            case 8: {
                int cidx = -1;
                if (support_browse_and_pick(&cidx)) {
                    const SupportCardSpec *sp = &SUPPORT_CATALOG[cidx];
                    printf("  [%s %s] %s %s (Lv.%d-%d)\n",
                           support_rarity_name(sp->rarity), support_type_name(sp->type),
                           sp->name, sp->title,
                           support_rarity_min_level(sp->rarity),
                           support_rarity_max_level(sp->rarity));
                    printf("  MLB: FB %d%% | TE %d%% | Mood %d%% | SP %d | Race %d%% | Fan %d%%\n",
                           sp->friend_bonus, sp->train_eff, sp->mood_eff,
                           sp->spec_prio, sp->race_bonus, sp->fan_bonus);
                    printf("  Unique: %s\n", sp->uniq_desc);
                    press_enter_to_continue();
                }
                break;
            }
            case 0:
                break;
        }
    } while (choice != 0);

    hof_free(&app.hof_head);
    calendar_free(&app.cal_tail, &app.cal_cur);
    printf("\n  Shutdown clean. Live heap allocations: %d\n", uma_mem_live_count());
    hud_shutdown_terminal();
    return 0;
}
