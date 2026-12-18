#ifndef UMABELLI_CAREER_H
#define UMABELLI_CAREER_H

#include "types.h"
#include "support.h"

void run_exhibition_race_wizard(AppContext *app);
void run_career_session(AppContext *app);

/* Engine helpers exposed for deterministic unit testing and scenario reuse. */
void career_init_state(CareerState *cs, const UmaCard *trainee, ScenarioId scen_id,
                       int max_turns, RunningStyle style, int extreme_burst);
void career_apply_deck_init_bonuses(CareerState *cs);
void career_apply_legacy_sparks(CareerState *cs, const VeteranNode *hof_head,
                                int is_april, StatBlock *out_applied);
int career_roll_turn_state(const AppContext *app, CareerState *cs, int verbose);
void career_push_snapshot(const AppContext *app, CareerState *cs, const char *desc);
void career_replace_snapshot(const AppContext *app, CareerState *cs, const char *desc);
void career_restore_snapshot(AppContext *app, CareerState *cs, const TurnSnapshotNode *snap);
void career_preview_training(const CareerState *cs, int fac_idx, TrainingOutcome *out);
void career_advance_turn_and_snapshot(const AppContext *app, CareerState *cs,
                                      const char *desc, int verbose);

#endif
