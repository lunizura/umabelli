#ifndef UMABELLI_LISTS_H
#define UMABELLI_LISTS_H

#include "types.h"

/* Doubly Linked List #1: Career Turn History (Undo / Redo) */
void history_push(TurnSnapshotNode **head, TurnSnapshotNode **cur, const TurnSnapshotNode *snap);
int history_undo(TurnSnapshotNode **cur);
int history_redo(TurnSnapshotNode **cur);
TurnSnapshotNode *history_search_turn(TurnSnapshotNode *head, int turn);
void history_display(const TurnSnapshotNode *head, const TurnSnapshotNode *cur);
void history_free(TurnSnapshotNode **head, TurnSnapshotNode **cur);

/* Doubly Linked List #2: Equipped Skill Deck */
int skill_deck_insert(SkillNode **head, SkillNode **tail, const BuyableSkill *skill);
int skill_deck_delete_by_name(SkillNode **head, SkillNode **tail, const char *name, int *out_refund_sp);
SkillNode *skill_deck_search(SkillNode *head, const char *query);
void skill_deck_display(const SkillNode *head, const SkillNode *tail, int reverse);
int skill_deck_count(const SkillNode *head);
void skill_deck_free(SkillNode **head, SkillNode **tail);

/* Circular Linked List: Annual G1 Race Calendar */
void calendar_init_default(CalendarNode **tail, CalendarNode **cur);
int calendar_insert(CalendarNode **tail, int course_idx, int year, const char *label,
                    int is_custom, const char *custom_name);
int calendar_delete_by_name(CalendarNode **tail, CalendarNode **cur, const char *query);
CalendarNode *calendar_search(CalendarNode *tail, const char *query);
void calendar_advance(CalendarNode **cur);
void calendar_display(const CalendarNode *tail, const CalendarNode *cur);
void calendar_free(CalendarNode **tail, CalendarNode **cur);

/* Single Linked List: Persistent Hall of Fame Veterans */
int hof_insert(VeteranNode **head, const VeteranNode *v);
int hof_append(VeteranNode **head, const VeteranNode *v);
int hof_delete_by_uid(VeteranNode **head, int uid);
VeteranNode *hof_search_by_name(VeteranNode *head, const char *query);
const VeteranNode *hof_find_by_uid(const VeteranNode *head, int uid);
void hof_seed_defaults(VeteranNode **head, int *next_uid);
void hof_display(const VeteranNode *head);
void hof_free(VeteranNode **head);

/* Recursion #1: 3-generation Legacy Spark inheritance (Parent -> Grandparents -> Great-Grandparents) */
void calc_pedigree_spark_recursive(const VeteranNode *hof_head, int uid, int depth, StatBlock *out_bonus);
void print_pedigree_tree_recursive(const VeteranNode *hof_head, int uid, int depth);

/* Recursion #2: Top-down recursive MergeSort for Hall of Fame and race standings */
VeteranNode *merge_sort_veterans_recursive(VeteranNode *head);
void merge_sort_standings_recursive(int *order, const double *finish_times, int left, int right, int *tmp);

#endif
