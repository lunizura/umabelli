#include "career.h"
#include "hud.h"
#include "lists.h"
#include "math_util.h"
#include "physics.h"
#include "roster.h"
#include "telemetry.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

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

int main(void) {
    AppContext app;
    int choice;

    memset(&app, 0, sizeof(app));
    app.next_uid = 1;
    app.hud.palette = PAL_GREEN;
    app.hud.playback = PLAY_ANIMATED;
    app.hud.ascii_mode = 0;

    uma_rng_seed((unsigned int)time(NULL));
    calendar_init_default(&app.cal_tail, &app.cal_cur);
    if (hof_load_from_file(&app.hof_head, &app.next_uid, "umabelli_hof.txt") == 0) {
        hof_seed_defaults(&app.hof_head, &app.next_uid);
        app.hof_head = merge_sort_veterans_recursive(app.hof_head);
    }

    do {
        hud_print_banner(&app.hud, "118 Global Umas | 14 G1 Courses | Monte Carlo N=200 | Pure ISO C11");
        printf("  [1] Start New URA Career (Quick 18-Turn / Full 78-Turn)\n");
        printf("  [2] Quick G1 Exhibition Race (Instant Monte Carlo + Track Sim)\n");
        printf("  [3] Browse 118 Global Umas & Custom Creator\n");
        printf("  [4] G1 Race Calendar Manager (Circular Linked List)\n");
        printf("  [5] Hall of Fame & 3-Gen Pedigree (SLL + Recursive MergeSort)\n");
        printf("  [6] Export Last Race Forensic Telemetry (CSV / TXT)\n");
        printf("  [7] HUD Settings (Palette / Playback / ASCII Fallback)\n");
        printf("  [0] Exit\n");

        choice = read_int_range("\n  Select Menu [0..7]: ", 0, 7);
        switch (choice) {
            case 1:
                run_ura_career_session(&app);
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
            case 0:
                break;
        }
    } while (choice != 0);

    hof_free(&app.hof_head);
    calendar_free(&app.cal_tail, &app.cal_cur);
    printf("\n  Shutdown clean. Live heap allocations: %d\n", uma_mem_live_count());
    return 0;
}
