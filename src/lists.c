#include "lists.h"
#include "math_util.h"
#include "roster.h"
#include <stdio.h>
#include <string.h>

static void free_turn_branch(TurnSnapshotNode *start) {
    while (start != NULL) {
        TurnSnapshotNode *nxt = start->next;
        uma_free(start);
        start = nxt;
    }
}

void history_push(TurnSnapshotNode **head, TurnSnapshotNode **cur, const TurnSnapshotNode *snap) {
    TurnSnapshotNode *node = (TurnSnapshotNode *)uma_malloc(sizeof(TurnSnapshotNode));
    if (node == NULL) {
        return;
    }
    *node = *snap;
    node->prev = NULL;
    node->next = NULL;

    /* Discard any forward redo timeline if the player branches after an Undo. */
    if (*cur != NULL && (*cur)->next != NULL) {
        free_turn_branch((*cur)->next);
        (*cur)->next = NULL;
    }

    if (*head == NULL) {
        *head = node;
        *cur = node;
    } else if (*cur != NULL) {
        (*cur)->next = node;
        node->prev = *cur;
        *cur = node;
    } else {
        uma_free(node);
    }
}

int history_undo(TurnSnapshotNode **cur) {
    if (*cur == NULL || (*cur)->prev == NULL) {
        return 0;
    }
    *cur = (*cur)->prev;
    return 1;
}

int history_redo(TurnSnapshotNode **cur) {
    if (*cur == NULL || (*cur)->next == NULL) {
        return 0;
    }
    *cur = (*cur)->next;
    return 1;
}

TurnSnapshotNode *history_search_turn(TurnSnapshotNode *head, int turn) {
    TurnSnapshotNode *p = head;
    while (p != NULL) {
        if (p->turn == turn) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

void history_display(const TurnSnapshotNode *head, const TurnSnapshotNode *cur) {
    const TurnSnapshotNode *p = head;
    printf("\n  === CAREER TIMELINE (Doubly Linked List) ===\n");
    if (p == NULL) {
        printf("  (No turn snapshots recorded.)\n");
        return;
    }
    while (p != NULL) {
        printf("  %s Turn %2d | SPD:%4d STA:%4d PWR:%4d GUT:%4d WIT:%4d | EN:%3d | %s\n",
               (p == cur) ? "->" : "  ",
               p->turn, p->stats.spd, p->stats.sta, p->stats.pwr, p->stats.gut, p->stats.wit,
               p->energy, p->action_desc);
        p = p->next;
    }
}

void history_free(TurnSnapshotNode **head, TurnSnapshotNode **cur) {
    free_turn_branch(*head);
    *head = NULL;
    *cur = NULL;
}

int skill_deck_insert(SkillNode **head, SkillNode **tail, const BuyableSkill *skill) {
    SkillNode *p = *head;
    SkillNode *node;
    int count = 0;

    while (p != NULL) {
        if (p->skill.id == skill->id || strcmp(p->skill.name, skill->name) == 0) {
            return 0;
        }
        count++;
        p = p->next;
    }
    if (count >= MAX_EQUIPPED_SKILLS) {
        return -1;
    }

    node = (SkillNode *)uma_malloc(sizeof(SkillNode));
    if (node == NULL) {
        return -1;
    }
    node->skill = *skill;
    node->prev = *tail;
    node->next = NULL;

    if (*tail != NULL) {
        (*tail)->next = node;
    } else {
        *head = node;
    }
    *tail = node;
    return 1;
}

/* Prefer exact case-insensitive match before substring fallback to avoid accidental deletes. */
int skill_deck_delete_by_name(SkillNode **head, SkillNode **tail, const char *name, int *out_refund_sp) {
    int pass;
    if (name == NULL || name[0] == '\0') {
        return 0;
    }
    for (pass = 0; pass < 2; pass++) {
        SkillNode *p = *head;
        while (p != NULL) {
            int hit = (pass == 0) ? str_equals_ci(p->skill.name, name)
                                  : str_contains_ci(p->skill.name, name);
            if (hit) {
                if (out_refund_sp != NULL) {
                    *out_refund_sp = p->skill.cost_sp;
                }
                if (p->prev != NULL) {
                    p->prev->next = p->next;
                } else {
                    *head = p->next;
                }
                if (p->next != NULL) {
                    p->next->prev = p->prev;
                } else {
                    *tail = p->prev;
                }
                uma_free(p);
                return 1;
            }
            p = p->next;
        }
    }
    return 0;
}

SkillNode *skill_deck_search(SkillNode *head, const char *query) {
    SkillNode *p = head;
    while (p != NULL) {
        if (str_contains_ci(p->skill.name, query)) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

void skill_deck_display(const SkillNode *head, const SkillNode *tail, int reverse) {
    const SkillNode *p = reverse ? tail : head;
    int idx = 1;
    printf("\n  === EQUIPPED SKILL DECK (%s Traversal) ===\n", reverse ? "Reverse" : "Forward");
    if (p == NULL) {
        printf("  (No skills equipped yet.)\n");
        return;
    }
    while (p != NULL) {
        printf("  %2d. %-24s | %s | Cost:%3d SP | Phase:%d\n",
               idx++, p->skill.name,
               p->skill.is_gold ? "GOLD " : (p->skill.is_green ? "GREEN" : "WHITE"),
               p->skill.cost_sp, p->skill.trigger_phase);
        p = reverse ? p->prev : p->next;
    }
}

int skill_deck_count(const SkillNode *head) {
    int c = 0;
    while (head != NULL) {
        c++;
        head = head->next;
    }
    return c;
}

void skill_deck_free(SkillNode **head, SkillNode **tail) {
    SkillNode *p = *head;
    while (p != NULL) {
        SkillNode *nxt = p->next;
        uma_free(p);
        p = nxt;
    }
    *head = NULL;
    *tail = NULL;
}

int calendar_insert(CalendarNode **tail, int course_idx, int year, const char *label,
                    int is_custom, const char *custom_name) {
    CalendarNode *node = (CalendarNode *)uma_malloc(sizeof(CalendarNode));
    if (node == NULL) {
        return 0;
    }
    node->course_idx = course_idx;
    node->year = year;
    node->is_custom = is_custom;
    strncpy(node->season_label, label, sizeof(node->season_label) - 1);
    node->season_label[sizeof(node->season_label) - 1] = '\0';
    if (custom_name != NULL) {
        strncpy(node->custom_name, custom_name, sizeof(node->custom_name) - 1);
        node->custom_name[sizeof(node->custom_name) - 1] = '\0';
    } else {
        node->custom_name[0] = '\0';
    }

    if (*tail == NULL) {
        node->next = node;
        *tail = node;
    } else {
        node->next = (*tail)->next;
        (*tail)->next = node;
        *tail = node;
    }
    return 1;
}

void calendar_init_default(CalendarNode **tail, CalendarNode **cur) {
    calendar_free(tail, cur);
    calendar_insert(tail, 4,  2, "Classic Feb (Mile Dirt)", 0, "");
    calendar_insert(tail, 9,  2, "Classic May (Derby)",     0, "");
    calendar_insert(tail, 8,  2, "Classic Jun (Takarazuka)",0, "");
    calendar_insert(tail, 12, 2, "Classic Oct (Kikuka)",    0, "");
    calendar_insert(tail, 10, 2, "Classic Nov (Japan Cup)", 0, "");
    calendar_insert(tail, 11, 2, "Classic Dec (Arima)",     0, "");
    calendar_insert(tail, 13, 3, "Senior Apr (Tenno Spr)",  0, "");
    calendar_insert(tail, 2,  3, "Senior Jun (Yasuda)",     0, "");
    calendar_insert(tail, 0,  3, "Senior Sep (Sprinters)",  0, "");
    calendar_insert(tail, 7,  3, "Senior Oct (Tenno Aut)",  0, "");
    calendar_insert(tail, 11, 3, "Senior Dec (Arima Finale)",0, "");
    *cur = (*tail != NULL) ? (*tail)->next : NULL;
}

static const char *cal_node_title(const CalendarNode *n) {
    if (n->is_custom && n->custom_name[0] != '\0') {
        return n->custom_name;
    }
    if (n->course_idx >= 0 && n->course_idx < COURSE_COUNT) {
        return G1_COURSES[n->course_idx].name;
    }
    return "Unknown Race";
}

int calendar_delete_by_name(CalendarNode **tail, CalendarNode **cur, const char *query) {
    CalendarNode *head;
    int pass;

    if (*tail == NULL || query == NULL || query[0] == '\0') {
        return 0;
    }
    head = (*tail)->next;

    for (pass = 0; pass < 2; pass++) {
        CalendarNode *prev = *tail;
        CalendarNode *p = head;
        do {
            const char *title = cal_node_title(p);
            int hit = (pass == 0)
                      ? (str_equals_ci(title, query) || str_equals_ci(p->season_label, query))
                      : (str_contains_ci(title, query) || str_contains_ci(p->season_label, query));
            if (hit) {
                if (p == p->next) {
                    *tail = NULL;
                    *cur = NULL;
                } else {
                    prev->next = p->next;
                    if (p == *tail) {
                        *tail = prev;
                    }
                    if (p == *cur) {
                        *cur = p->next;
                    }
                }
                uma_free(p);
                return 1;
            }
            prev = p;
            p = p->next;
        } while (p != head);
    }

    return 0;
}

CalendarNode *calendar_search(CalendarNode *tail, const char *query) {
    CalendarNode *head;
    CalendarNode *p;
    if (tail == NULL) {
        return NULL;
    }
    head = tail->next;
    p = head;
    do {
        if (str_contains_ci(cal_node_title(p), query) || str_contains_ci(p->season_label, query)) {
            return p;
        }
        p = p->next;
    } while (p != head);
    return NULL;
}

void calendar_advance(CalendarNode **cur) {
    if (*cur != NULL) {
        *cur = (*cur)->next;
    }
}

void calendar_display(const CalendarNode *tail, const CalendarNode *cur) {
    const CalendarNode *head;
    const CalendarNode *p;
    int idx = 1;
    printf("\n  === G1 RACE CALENDAR (Circular Linked List) ===\n");
    if (tail == NULL) {
        printf("  (Calendar is empty.)\n");
        return;
    }
    head = tail->next;
    p = head;
    do {
        int cidx = (p->course_idx >= 0 && p->course_idx < COURSE_COUNT) ? p->course_idx : 0;
        const CourseSpec *c = &G1_COURSES[cidx];
        printf("  %s %2d. %-25s | %-30s | %dm %s\n",
               (p == cur) ? "->" : "  ",
               idx++, p->season_label, cal_node_title(p),
               c->distance_m, surface_name(c->surface));
        p = p->next;
    } while (p != head);
}

void calendar_free(CalendarNode **tail, CalendarNode **cur) {
    CalendarNode *head;
    CalendarNode *p;
    if (*tail == NULL) {
        *cur = NULL;
        return;
    }
    head = (*tail)->next;
    (*tail)->next = NULL;
    p = head;
    while (p != NULL) {
        CalendarNode *nxt = p->next;
        uma_free(p);
        p = nxt;
    }
    *tail = NULL;
    *cur = NULL;
}

int hof_insert(VeteranNode **head, const VeteranNode *v) {
    VeteranNode *node = (VeteranNode *)uma_malloc(sizeof(VeteranNode));
    if (node == NULL) {
        return 0;
    }
    *node = *v;
    node->next = *head;
    *head = node;
    return 1;
}

/* Append preserves existing file sort order when reloading Hall of Fame from disk. */
int hof_append(VeteranNode **head, const VeteranNode *v) {
    VeteranNode *node = (VeteranNode *)uma_malloc(sizeof(VeteranNode));
    VeteranNode *p;
    if (node == NULL) {
        return 0;
    }
    *node = *v;
    node->next = NULL;
    if (*head == NULL) {
        *head = node;
        return 1;
    }
    p = *head;
    while (p->next != NULL) {
        p = p->next;
    }
    p->next = node;
    return 1;
}

int hof_delete_by_uid(VeteranNode **head, int uid) {
    VeteranNode *prev = NULL;
    VeteranNode *p = *head;
    while (p != NULL) {
        if (p->uid == uid) {
            if (prev != NULL) {
                prev->next = p->next;
            } else {
                *head = p->next;
            }
            uma_free(p);
            return 1;
        }
        prev = p;
        p = p->next;
    }
    return 0;
}

VeteranNode *hof_search_by_name(VeteranNode *head, const char *query) {
    VeteranNode *p = head;
    while (p != NULL) {
        if (str_contains_ci(p->name, query) || str_contains_ci(p->title, query)) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

const VeteranNode *hof_find_by_uid(const VeteranNode *head, int uid) {
    const VeteranNode *p = head;
    while (p != NULL) {
        if (p->uid == uid) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

static VeteranNode make_seed_vet(int uid, int card_id, const char *name, const char *title,
                                 StatBlock st, int rating, const char *grade,
                                 int spark_stat, int spark_stars, int p1, int p2) {
    VeteranNode v;
    memset(&v, 0, sizeof(v));
    v.uid = uid;
    v.card_id = card_id;
    strncpy(v.name, name, sizeof(v.name) - 1);
    strncpy(v.title, title, sizeof(v.title) - 1);
    v.final_stats = st;
    v.rating = rating;
    strncpy(v.rank_grade, grade, sizeof(v.rank_grade) - 1);
    v.blue_spark_stat = spark_stat;
    v.blue_spark_stars = spark_stars;
    v.parent1_uid = p1;
    v.parent2_uid = p2;
    return v;
}

void hof_seed_defaults(VeteranNode **head, int *next_uid) {
    VeteranNode v1, v2, v3, v4, v5, v6;
    StatBlock s1 = { 1080, 920, 890, 560, 740 };
    StatBlock s2 = { 1140, 780, 950, 610, 820 };
    StatBlock s3 = { 1190, 860, 1020, 640, 890 };
    StatBlock s4 = { 1160, 910, 1040, 610, 760 };
    StatBlock s5 = { 880, 1120, 780, 790, 910 };
    StatBlock s6 = { 1210, 1010, 1050, 680, 720 };

    v1 = make_seed_vet(1, 101701, "Symboli Rudolf", "[Emperor's Path]", s1, 13420, "S", 1, 3, 0, 0);
    v2 = make_seed_vet(2, 100401, "Maruzensky", "[Formula R]", s2, 13850, "S", 0, 3, 0, 0);
    v3 = make_seed_vet(3, 100301, "Tokai Teio", "[Peak Joy]", s3, 14680, "S+", 0, 3, 1, 2);
    v4 = make_seed_vet(4, 100601, "Oguri Cap", "[Starlight Beat]", s4, 14350, "S+", 2, 2, 0, 0);
    v5 = make_seed_vet(5, 104501, "Super Creek", "[Murmuring Stream]", s5, 13910, "S", 1, 3, 0, 0);
    v6 = make_seed_vet(6, 100701, "Gold Ship", "[Red Strife]", s6, 15120, "SS", 1, 3, 4, 5);

    hof_insert(head, &v1);
    hof_insert(head, &v2);
    hof_insert(head, &v4);
    hof_insert(head, &v5);
    hof_insert(head, &v3);
    hof_insert(head, &v6);
    if (*next_uid <= 6) {
        *next_uid = 7;
    }
}

void hof_display(const VeteranNode *head) {
    const VeteranNode *p = head;
    printf("\n  === HALL OF FAME VETERANS (Single Linked List) ===\n");
    if (p == NULL) {
        printf("  (No veterans archived yet.)\n");
        return;
    }
    printf("  UID | Grade | Rating | Name                   Title                    | Spd/Sta/Pwr/Gut/Wit     | Spark\n");
    printf("  ----+-------+--------+-------------------------------------------------+-------------------------+---------\n");
    while (p != NULL) {
        printf("  %3d | %-5s | %6d | %-22.22s %-24.24s | %4d/%4d/%4d/%4d/%4d | %s %d*\n",
               p->uid, p->rank_grade, p->rating, p->name, p->title,
               p->final_stats.spd, p->final_stats.sta, p->final_stats.pwr,
               p->final_stats.gut, p->final_stats.wit,
               stat_name(p->blue_spark_stat), p->blue_spark_stars);
        p = p->next;
    }
}

void hof_free(VeteranNode **head) {
    VeteranNode *p = *head;
    while (p != NULL) {
        VeteranNode *nxt = p->next;
        uma_free(p);
        p = nxt;
    }
    *head = NULL;
}

void calc_pedigree_spark_recursive(const VeteranNode *hof_head, int uid, int depth, StatBlock *out_bonus) {
    const VeteranNode *node;
    int base_pts;
    double weight;
    int add;

    if (uid <= 0 || depth > 2 || out_bonus == NULL) {
        return;
    }
    node = hof_find_by_uid(hof_head, uid);
    if (node == NULL) {
        return;
    }

    base_pts = (node->blue_spark_stars >= 3) ? 28 : (node->blue_spark_stars == 2 ? 18 : 10);
    weight = (depth == 0) ? 1.0 : (depth == 1 ? 0.5 : 0.25);
    add = (int)((double)base_pts * weight);

    switch (node->blue_spark_stat) {
        case 0: out_bonus->spd += add; break;
        case 1: out_bonus->sta += add; break;
        case 2: out_bonus->pwr += add; break;
        case 3: out_bonus->gut += add; break;
        case 4: out_bonus->wit += add; break;
        default: break;
    }

    calc_pedigree_spark_recursive(hof_head, node->parent1_uid, depth + 1, out_bonus);
    calc_pedigree_spark_recursive(hof_head, node->parent2_uid, depth + 1, out_bonus);
}

void print_pedigree_tree_recursive(const VeteranNode *hof_head, int uid, int depth) {
    const VeteranNode *node;
    int i;
    if (uid <= 0 || depth > 2) {
        return;
    }
    node = hof_find_by_uid(hof_head, uid);
    if (node == NULL) {
        return;
    }

    printf("  ");
    for (i = 0; i < depth; i++) {
        printf("    ");
    }
    printf("%s [UID %d] %s %s (%s %d* | %s)\n",
           depth == 0 ? "[Parent]" : (depth == 1 ? "+- [Grandparent]" : "+- [Great-GP]"),
           node->uid, node->name, node->title,
           stat_name(node->blue_spark_stat), node->blue_spark_stars, node->rank_grade);

    print_pedigree_tree_recursive(hof_head, node->parent1_uid, depth + 1);
    print_pedigree_tree_recursive(hof_head, node->parent2_uid, depth + 1);
}

static VeteranNode *split_veterans_mid(VeteranNode *head) {
    VeteranNode *slow = head;
    VeteranNode *fast = head->next;
    VeteranNode *mid;

    while (fast != NULL && fast->next != NULL) {
        slow = slow->next;
        fast = fast->next->next;
    }
    mid = slow->next;
    slow->next = NULL;
    return mid;
}

static VeteranNode *merge_veteran_halves(VeteranNode *a, VeteranNode *b) {
    VeteranNode dummy;
    VeteranNode *tail = &dummy;
    dummy.next = NULL;

    while (a != NULL && b != NULL) {
        if (a->rating >= b->rating) {
            tail->next = a;
            a = a->next;
        } else {
            tail->next = b;
            b = b->next;
        }
        tail = tail->next;
    }
    tail->next = (a != NULL) ? a : b;
    return dummy.next;
}

VeteranNode *merge_sort_veterans_recursive(VeteranNode *head) {
    VeteranNode *right;
    VeteranNode *sorted_left;
    VeteranNode *sorted_right;

    if (head == NULL || head->next == NULL) {
        return head;
    }
    right = split_veterans_mid(head);
    sorted_left = merge_sort_veterans_recursive(head);
    sorted_right = merge_sort_veterans_recursive(right);
    return merge_veteran_halves(sorted_left, sorted_right);
}

void merge_sort_standings_recursive(int *order, const double *finish_times, int left, int right, int *tmp) {
    int mid, i, j, k;
    if (left >= right) {
        return;
    }
    mid = left + (right - left) / 2;
    merge_sort_standings_recursive(order, finish_times, left, mid, tmp);
    merge_sort_standings_recursive(order, finish_times, mid + 1, right, tmp);

    i = left;
    j = mid + 1;
    k = left;
    while (i <= mid && j <= right) {
        if (finish_times[order[i]] <= finish_times[order[j]]) {
            tmp[k++] = order[i++];
        } else {
            tmp[k++] = order[j++];
        }
    }
    while (i <= mid) {
        tmp[k++] = order[i++];
    }
    while (j <= right) {
        tmp[k++] = order[j++];
    }
    for (i = left; i <= right; i++) {
        order[i] = tmp[i];
    }
}
