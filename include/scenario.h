#ifndef UMABELLI_SCENARIO_H
#define UMABELLI_SCENARIO_H

#include "types.h"

/*
 * Scenario registry (v1.2.0).
 * Currently includes 3 verified playable scenarios matching the Dec 2026 Global
 * 2nd Anniversary lineup: URA Finals, Unity Cup, and Grandmasters.
 * Extensible: add future scenarios (e.g., Trackblazer: Start of the Climax,
 * Brighter Together! Our Grand Concert) by appending to ScenarioId in types.h,
 * bumping SCENARIO_COUNT, and registering their ScenarioSpec in src/scenario.c.
 */
typedef struct {
    ScenarioId id;
    const char *short_name;
    const char *name;
    const char *release_date;
    StatBlock base_caps;
    int train_table[5][5][7]; /* [fac][lv-1][spd,sta,pwr,gut,wit,sp,en] */
    int has_lv6_override;
    int lv6_table[5][7];      /* Grandmasters Darley Arabian Red Wisdom boost */
    int facility_follows_team_rank;
    int has_goddess_tablet;
    int table_partial;
    const char *summary;
} ScenarioSpec;

extern const ScenarioSpec SCENARIOS[SCENARIO_COUNT];

const ScenarioSpec *scenario_get(ScenarioId id);
const int *scenario_training_row(const ScenarioSpec *spec, int fac_idx, int lv, int use_lv6);
void scenario_list_cli(void);

/* Unity Cup helpers */
void unity_init(UnityState *u, int extreme_burst_mode);
int unity_facility_level_for_stat(int team_avg_stat);
void unity_sync_facility_levels(const UnityState *u, int facility_lv[5]);
char unity_team_rank_letter(int avg_stat);
int unity_overall_team_avg(const UnityState *u);
void unity_roll_turn(UnityState *u);
int unity_team_race_for_turn(int turn, int max_turns);

/* Grandmasters helpers */
void gm_init(GrandmastersState *gm);
const char *gm_goddess_name(int color);
char gm_goddess_char(int color);
void gm_roll_turn_fragments(GrandmastersState *gm);
int gm_resolve_tablet_goddess(const int tablet[GM_TABLET_SLOTS], int *out_was_tie);
int gm_add_fragment(GrandmastersState *gm, int color, int *out_was_tie);
int gm_activate_wisdom(GrandmastersState *gm, int *io_energy, MoodLevel *io_mood);
int gm_permanent_train_bonus(const GrandmastersState *gm);
int gm_permanent_ecr(const GrandmastersState *gm);
int gm_permanent_hint_freq(const GrandmastersState *gm);
int gm_permanent_event_eff(const GrandmastersState *gm);
int gm_milestone_for_turn(int turn, int max_turns);
const char *gm_milestone_name(int idx);

#endif
