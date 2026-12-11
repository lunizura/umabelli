#ifndef UMABELLI_ROSTER_H
#define UMABELLI_ROSTER_H

#include "types.h"

extern const UmaCard GLOBAL_ROSTER[ROSTER_COUNT];
extern const CourseSpec G1_COURSES[COURSE_COUNT];
extern const BuyableSkill BUYABLE_SKILLS[BUYABLE_SKILL_COUNT];
extern const SupportCard PRESET_SUPPORTS[SUPPORT_CARD_COUNT];

int roster_find_index_by_id(int id);
const UmaCard *roster_find_by_id(int id);
const BuyableSkill *find_buyable_skill_by_id(int id);
RunningStyle roster_best_style(const UmaCard *card);
char roster_distance_aptitude(const UmaCard *card, DistanceType dist);
char roster_style_aptitude(const UmaCard *card, RunningStyle style);
const char *style_name(RunningStyle style);
const char *mood_name(MoodLevel mood);
const char *ground_name(GroundCondition g);
const char *surface_name(SurfaceType s);
const char *stat_name(int idx);
int aptitude_rank_value(char grade);

int roster_browse_and_pick(const UmaCard *custom_uma, int has_custom, UmaCard *out_picked);
void roster_create_custom_uma(UmaCard *out_custom, char *name_buf, int name_sz,
                              char *title_buf, int title_sz);

#endif
