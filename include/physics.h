#ifndef UMABELLI_PHYSICS_H
#define UMABELLI_PHYSICS_H

#include "types.h"

typedef void (*RaceFrameHook)(int keyframe_idx, double sim_time,
                              const RacerState *runners, int n_runners,
                              const CourseSpec *course,
                              const MonteCarloForecast *forecast,
                              const char *event_line, void *userdata);

DistanceType course_distance_type(int distance_m);
int calc_uma_rating(const StatBlock *st, int skill_count, int unique_lv);
void format_rank_grade(int rating, char *out_grade, int out_size);

void simulate_race(const RacerConfig *configs, int n_runners, int course_idx,
                   GroundCondition ground, int is_career_mode,
                   const MonteCarloForecast *forecast,
                   RaceFrameHook hook, void *userdata,
                   RaceResult *out_result);

void run_monte_carlo_forecast(const RacerConfig *configs, int n_runners,
                              int course_idx, GroundCondition ground,
                              int is_career_mode, int simulations,
                              MonteCarloForecast *out_forecast);

void format_race_time(double sec, char *out, int out_size);
void format_margin(double lead_disp_time, double my_disp_time, char *out, int out_size);

#endif
