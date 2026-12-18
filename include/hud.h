#ifndef UMABELLI_HUD_H
#define UMABELLI_HUD_H

#include "types.h"

void hud_init_terminal(HudConfig *cfg);
void hud_shutdown_terminal(void);
void hud_apply_palette(const HudConfig *cfg);
void hud_reset_color(const HudConfig *cfg);
void hud_print_banner(const HudConfig *cfg, const char *subtitle);
void hud_print_box_line(const HudConfig *cfg, char kind, int width);
void hud_render_race_frame(int keyframe_idx, double sim_time,
                           const RacerState *runners, int n_runners,
                           const CourseSpec *course,
                           const MonteCarloForecast *forecast,
                           const char *event_line, void *userdata);
void hud_render_race_results(const HudConfig *cfg, const RaceResult *res,
                             const MonteCarloForecast *forecast);
void hud_render_career_dashboard(const HudConfig *cfg, const CareerState *cs);

#endif
