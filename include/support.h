#ifndef UMABELLI_SUPPORT_H
#define UMABELLI_SUPPORT_H

#include "types.h"
#include <stddef.h>

extern const SupportCardSpec SUPPORT_CATALOG[SUPPORT_CATALOG_COUNT];

typedef struct {
    int stat_gain[5];
    int sp_gain;
    int energy_delta;
    int final_fail_pct;
    int num_cards;
    int rainbow_count;
    int is_rainbow_slot[SUPPORT_CARD_COUNT];
    double prod_rainbow;
    int sum_train_eff;
    int sum_mood_eff;
    int sum_ecr;
    int sum_fail_prot;
    int sum_wit_rec;
} TrainingOutcome;

int uma_char_id(int uma_id);
int support_rarity_min_level(SupportRarity r);
int support_rarity_max_level(SupportRarity r);
int support_level_for_lb(SupportRarity r, int lb);
const char *support_rarity_name(SupportRarity r);
const char *support_type_name(SupportType t);
const char *support_type_short(SupportType t);

int support_find_index_by_id(int id);
const SupportCardSpec *support_find_by_id(int id);
const SupportCardSpec *support_slot_spec(const SupportSlot *slot);

void support_calc_effective(const SupportSlot *slot, const SkillNode *skills_head,
                            int is_friendship, SupportEffStats *out);
double support_specialty_weight(const SupportCardSpec *spec, const SupportEffStats *eff);

int support_deck_validate(const SupportSlot deck[SUPPORT_CARD_COUNT], int trainee_id,
                          char *err_buf, size_t err_sz);
void support_build_default_deck(SupportSlot deck[SUPPORT_CARD_COUNT], int trainee_id,
                                ScenarioId scenario_id);

void support_roll_placement(const SupportSlot deck[SUPPORT_CARD_COUNT],
                            int out_grid[5][SUPPORT_CARD_COUNT],
                            int out_hint_grid[5][SUPPORT_CARD_COUNT],
                            int extra_hint_freq);

void support_calc_training(const SupportSlot deck[SUPPORT_CARD_COUNT],
                           const int support_grid[5][SUPPORT_CARD_COUNT],
                           const SkillNode *skills_head,
                           int fac_idx, const int base_vals[7], const int growth[5],
                           double mood_mult, double mode_scale, int base_fail,
                           int force_all_rainbow, int force_zero_fail,
                           int extra_train_eff, int extra_ecr,
                           TrainingOutcome *out);

int support_apply_stat_gain(int cur, int delta, int cap);
void support_clamp_stats(StatBlock *st, const StatBlock *caps);
void support_clamp_caps(StatBlock *caps);

int support_hint_discount_pct(int hint_lv);
int support_discounted_cost(int base_cost, int hint_lv);
int support_bond_gain(int has_hint, int charming);

int support_deck_race_bonus(const SupportSlot deck[SUPPORT_CARD_COUNT],
                            const SkillNode *skills_head, int extra_race_bonus);
int support_deck_fan_bonus(const SupportSlot deck[SUPPORT_CARD_COUNT]);
int support_apply_race_bonus(int base_val, int race_bonus_pct);
int support_apply_fan_bonus(int base_fans, int fan_bonus_pct);

void support_list_catalog_cli(const char *query);
int support_browse_and_pick(int *out_catalog_idx);
void support_print_deck(const SupportSlot deck[SUPPORT_CARD_COUNT]);
void support_build_deck_wizard(SupportSlot deck[SUPPORT_CARD_COUNT], int trainee_id,
                               ScenarioId scenario_id);

#endif
