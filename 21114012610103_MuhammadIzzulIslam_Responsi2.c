/* UMABELLI // Tracen Cogitator - Responsi 2 Konsep Pemrograman */
/* NIM: 21114012610103 | Nama: Muhammad Izzul Islam */

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Module declarations: include/types.h */
#define ROSTER_COUNT 118
#define COURSE_COUNT 14
#define BUYABLE_SKILL_COUNT 24
#define SUPPORT_CARD_COUNT 6
#define MAX_RUNNERS 6
#define MAX_SLOPES 6
#define MAX_EQUIPPED_SKILLS 12
#define MAX_TICK_SAMPLES 160
#define MAX_EVENT_FEED 32

#define TRACK_COLS 48
#define DT_SEC 0.0666
#define BASHIN_M 2.5
#define START_SPEED_MS 3.0
#define MAX_SPEED_MS 30.0
#define START_DASH_ACCEL 24.0
#define BASE_ACCEL_FLAT 0.0006
#define BASE_ACCEL_UPHILL 0.0004
#define DISPLAY_TIME_SCALE 1.18
#define STAT_SOFT_CAP 1200
#define STAT_HARD_CAP 2000
#define MAX_ENERGY 100
#define CAREER_QUICK_TURNS 18
#define CAREER_FULL_TURNS 78

typedef enum {
    SURF_TURF = 0,
    SURF_DIRT = 1
} SurfaceType;

typedef enum {
    DIST_SPRINT = 0,
    DIST_MILE = 1,
    DIST_MEDIUM = 2,
    DIST_LONG = 3
} DistanceType;

typedef enum {
    STYLE_FRONT = 0,
    STYLE_PACE = 1,
    STYLE_LATE = 2,
    STYLE_END = 3,
    STYLE_RUNAWAY = 4
} RunningStyle;

typedef enum {
    GROUND_FIRM = 0,
    GROUND_GOOD = 1,
    GROUND_SOFT = 2,
    GROUND_HEAVY = 3
} GroundCondition;

typedef enum {
    MOOD_AWFUL = 0,
    MOOD_BAD = 1,
    MOOD_NORMAL = 2,
    MOOD_GOOD = 3,
    MOOD_GREAT = 4
} MoodLevel;

typedef enum {
    EFF_NONE = 0,
    EFF_TGT_SPD = 1 << 0,
    EFF_CUR_SPD_DEC = 1 << 1,
    EFF_ACCEL = 1 << 2,
    EFF_REC_HP = 1 << 3,
    EFF_LANE = 1 << 4,
    EFF_SELF_HP = 1 << 5,
    EFF_SELF_SLOW = 1 << 6,
    EFF_OPP_DEBUFF_HP = 1 << 7,
    EFF_OPP_DEBUFF_SPD = 1 << 8,
    EFF_RAND_2_GOLD = 1 << 9
} SkillEffectFlags;

typedef enum {
    PAL_GREEN = 0,
    PAL_AMBER = 1,
    PAL_CYAN = 2,
    PAL_SLATE = 3,
    PAL_PLAIN = 4
} HudPalette;

typedef enum {
    PLAY_ANIMATED = 0,
    PLAY_STEP = 1,
    PLAY_INSTANT = 2
} PlaybackMode;

typedef struct {
    int spd;
    int sta;
    int pwr;
    int gut;
    int wit;
} StatBlock;

typedef struct {
    char turf;
    char dirt;
    char sprint;
    char mile;
    char medium;
    char long_dist;
    char front;
    char pace;
    char late;
    char end_closer;
} AptitudeSet;

typedef struct {
    const char *name;
    const char *base_name;
    unsigned int effect_flags;
    double spd_val;
    double accel_val;
    double hp_val;
    double duration_sec;
    int trigger_phase;
} UniqueSkillSpec;

typedef struct {
    int id;
    const char *name;
    const char *title;
    int rarity;
    AptitudeSet apt;
    StatBlock base;
    StatBlock growth;
    UniqueSkillSpec unique;
} UmaCard;

typedef struct {
    int start_m;
    int end_m;
    double slope_pct;
} SlopeSegment;

typedef struct {
    int id;
    const char *name;
    int distance_m;
    SurfaceType surface;
    int thresh_stat1;
    int thresh_stat2;
    int final_straight_m;
    int slope_count;
    SlopeSegment slopes[MAX_SLOPES];
} CourseSpec;

typedef struct {
    int id;
    const char *name;
    int cost_sp;
    int is_gold;
    int is_green;
    unsigned int effect_flags;
    double value;
    double duration_sec;
    int trigger_phase;
} BuyableSkill;

typedef struct {
    const char *name;
    int specialty_stat;
    double friend_bonus;
    int bond;
} SupportCard;

typedef struct SkillNode {
    BuyableSkill skill;
    struct SkillNode *prev;
    struct SkillNode *next;
} SkillNode;

typedef struct TurnSnapshotNode {
    int turn;
    StatBlock stats;
    int energy;
    int mood;
    int skill_pts;
    int facility_lv[5];
    int facility_cnt[5];
    int support_bonds[SUPPORT_CARD_COUNT];
    int night_owl;
    int g1_wins;
    int insp1_done;
    int insp2_done;
    int last_rolled_turn;
    int equipped_skill_ids[MAX_EQUIPPED_SKILLS];
    int equipped_skill_count;
    struct CalendarNode *cal_cur_ref;
    char action_desc[96];
    struct TurnSnapshotNode *prev;
    struct TurnSnapshotNode *next;
} TurnSnapshotNode;

typedef struct CalendarNode {
    int course_idx;
    int year;
    char season_label[32];
    int is_custom;
    char custom_name[48];
    struct CalendarNode *next;
} CalendarNode;

typedef struct VeteranNode {
    int uid;
    int card_id;
    char name[48];
    char title[48];
    StatBlock final_stats;
    int rating;
    char rank_grade[4];
    int blue_spark_stat;
    int blue_spark_stars;
    int parent1_uid;
    int parent2_uid;
    struct VeteranNode *next;
} VeteranNode;

typedef struct {
    UmaCard card;
    StatBlock stats;
    RunningStyle style;
    MoodLevel mood;
    int unique_level;
    int is_player;
    int skill_count;
    BuyableSkill skills[MAX_EQUIPPED_SKILLS];
} RacerConfig;

typedef struct {
    const RacerConfig *cfg;
    double adj_spd;
    double adj_sta;
    double adj_pwr;
    double adj_gut;
    double adj_wit;
    double base_wit_raw;
    double max_hp;
    double hp;
    double dist_m;
    double cur_spd;
    double actual_spd;
    double target_spd;
    double finish_time;
    double disp_time;
    double start_delay;
    double spurt_target_spd;
    double conserved_power;
    double charge_accel_rem;
    double charge_accel_val;
    double rushed_timer;
    double rushed_cd;
    double pk_cd;
    double pk_coef;
    double spot_timer;
    double duel_timer;
    double duel_sustain;
    double active_tgt_spd_mod;
    double active_cur_spd_mod;
    double active_accel_mod;
    double skill_tgt_rem;
    double skill_cur_rem;
    double skill_acc_rem;
    double downhill_timer;
    double downhill_check_cd;
    double sec_rng_pct;
    int last_section;
    int phase;
    int finished;
    int is_rushed;
    int rush_section;
    int in_spurt;
    int spurt_planned;
    int in_spot_struggle;
    int in_duel;
    int duel_used;
    int in_downhill;
    int start_dash;
    int unique_fired;
    int skill_eligible[MAX_EQUIPPED_SKILLS];
    int skill_fired[MAX_EQUIPPED_SKILLS];
    char last_event[64];
} RacerState;

typedef struct {
    double sim_time;
    int phase;
    double dist_m;
    double speed;
    double hp_pct;
    char event_note[48];
} RaceTickSample;

typedef struct {
    int course_idx;
    GroundCondition ground;
    int n_runners;
    RacerConfig configs[MAX_RUNNERS];
    char runner_names[MAX_RUNNERS][48];
    double actual_times[MAX_RUNNERS];
    double display_times[MAX_RUNNERS];
    double end_hp_pct[MAX_RUNNERS];
    int order[MAX_RUNNERS];
    int sample_count;
    RaceTickSample samples[MAX_TICK_SAMPLES];
    char event_feed[MAX_EVENT_FEED][80];
    int event_feed_count;
} RaceResult;

typedef struct {
    int simulations;
    double win_prob[MAX_RUNNERS];
    double top3_prob[MAX_RUNNERS];
    double avg_finish_time[MAX_RUNNERS];
} MonteCarloForecast;

typedef struct {
    HudPalette palette;
    PlaybackMode playback;
    int ascii_mode;
} HudConfig;

typedef struct {
    UmaCard trainee;
    RunningStyle style;
    StatBlock stats;
    int energy;
    MoodLevel mood;
    int skill_pts;
    int turn;
    int max_turns;
    int is_career_mode;
    int facility_lv[5];
    int facility_cnt[5];
    int support_grid[5][SUPPORT_CARD_COUNT];
    SupportCard deck[SUPPORT_CARD_COUNT];
    int parent1_uid;
    int parent2_uid;
    int night_owl;
    int g1_wins;
    int last_rolled_turn;
    int insp1_done;
    int insp2_done;
    SkillNode *skills_head;
    SkillNode *skills_tail;
    TurnSnapshotNode *hist_head;
    TurnSnapshotNode *hist_cur;
} CareerState;

typedef struct {
    VeteranNode *hof_head;
    int next_uid;
    CalendarNode *cal_tail;
    CalendarNode *cal_cur;
    HudConfig hud;
    RaceResult last_race;
    int has_last_race;
    UmaCard custom_uma;
    char custom_name[48];
    char custom_title[48];
    int has_custom_uma;
} AppContext;

/* Module declarations: include/math_util.h */
double uma_fabs(double x);
double uma_clamp(double v, double lo, double hi);
double uma_sqrt(double x);
double uma_ln(double x);
double uma_exp(double x);
double uma_pow(double base, double exp_val);
double uma_log10(double x);

void uma_rng_seed(unsigned int seed);
unsigned int uma_rand_u32(void);
double uma_rand_double(void);
double uma_rand_range(double lo, double hi);
int uma_rand_int(int lo, int hi);

void uma_sleep_ms(int ms);

void *uma_malloc(size_t bytes);
void uma_free(void *ptr);
int uma_mem_live_count(void);

int read_line(char *buf, int size);
int read_int_range(const char *prompt, int lo, int hi);
void read_nonempty_string(const char *prompt, char *out, int size);
int str_equals_ci(const char *a, const char *b);
int str_contains_ci(const char *haystack, const char *needle);
void press_enter_to_continue(void);

/* Module declarations: include/roster.h */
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

/* Module declarations: include/lists.h */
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

/* Module declarations: include/physics.h */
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

/* Module declarations: include/hud.h */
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

/* Module declarations: include/telemetry.h */
int hof_save_to_file(const VeteranNode *head, const char *path);
int hof_load_from_file(VeteranNode **head, int *next_uid, const char *path);
int telemetry_export_race_csv(const RaceResult *res, const char *csv_path);
int telemetry_export_report_txt(const RaceResult *res, const char *txt_path);

/* Module declarations: include/career.h */
void run_exhibition_race_wizard(AppContext *app);
void run_ura_career_session(AppContext *app);

/* Module implementation: src/math_util.c */
static unsigned int g_rng_state = 0x5EED1234u;
static int g_mem_allocs = 0;
static int g_mem_frees = 0;

double uma_fabs(double x) {
    return (x < 0.0) ? -x : x;
}

double uma_clamp(double v, double lo, double hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

double uma_sqrt(double x) {
    double g;
    int i;
    if (x <= 0.0) {
        return 0.0;
    }
    g = (x >= 1.0) ? x * 0.5 : 1.0;
    for (i = 0; i < 32; i++) {
        g = 0.5 * (g + x / g);
    }
    return g;
}

/* Range reduction into [sqrt(0.5), sqrt(2)] followed by an atanh series keeps ln accurate without -lm. */
double uma_ln(double x) {
    const double LN2 = 0.69314718055994530942;
    const double SQRT2 = 1.41421356237309504880;
    int k = 0;
    double y, y2, term, sum;
    int n;

    if (x <= 0.0) {
        return -1e30;
    }
    while (x > SQRT2) {
        x *= 0.5;
        k++;
    }
    while (x < SQRT2 * 0.5) {
        x *= 2.0;
        k--;
    }

    y = (x - 1.0) / (x + 1.0);
    y2 = y * y;
    term = y;
    sum = 0.0;
    for (n = 1; n <= 23; n += 2) {
        sum += term / (double)n;
        term *= y2;
    }
    return 2.0 * sum + (double)k * LN2;
}

double uma_exp(double x) {
    const double LN2 = 0.69314718055994530942;
    int k;
    double r, term, sum, scale;
    int i;

    if (x > 700.0) {
        return 1e300;
    }
    if (x < -700.0) {
        return 0.0;
    }

    k = (int)(x / LN2 + (x >= 0.0 ? 0.5 : -0.5));
    r = x - (double)k * LN2;
    term = 1.0;
    sum = 1.0;
    for (i = 1; i <= 18; i++) {
        term *= r / (double)i;
        sum += term;
    }

    scale = 1.0;
    if (k > 0) {
        for (i = 0; i < k; i++) {
            scale *= 2.0;
        }
    } else if (k < 0) {
        for (i = 0; i < -k; i++) {
            scale *= 0.5;
        }
    }
    return sum * scale;
}

double uma_pow(double base, double exp_val) {
    if (base <= 0.0) {
        if (exp_val == 0.0) {
            return 1.0;
        }
        return 0.0;
    }
    return uma_exp(exp_val * uma_ln(base));
}

double uma_log10(double x) {
    const double INV_LN10 = 0.43429448190325182765;
    if (x <= 0.0) {
        return 0.0;
    }
    return uma_ln(x) * INV_LN10;
}

void uma_rng_seed(unsigned int seed) {
    g_rng_state = (seed == 0u) ? 0x5EED1234u : seed;
}

unsigned int uma_rand_u32(void) {
    unsigned int x = g_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng_state = x;
    return x;
}

double uma_rand_double(void) {
    return (double)(uma_rand_u32() & 0x00FFFFFFu) / (double)0x01000000u;
}

double uma_rand_range(double lo, double hi) {
    return lo + (hi - lo) * uma_rand_double();
}

int uma_rand_int(int lo, int hi) {
    unsigned int span;
    if (hi <= lo) {
        return lo;
    }
    span = (unsigned int)(hi - lo + 1);
    return lo + (int)(uma_rand_u32() % span);
}

/* Busy-wait delay using standard clock() to stay strictly within ISO C11 headers. */
void uma_sleep_ms(int ms) {
    clock_t start;
    double target;
    if (ms <= 0) {
        return;
    }
    start = clock();
    target = ((double)ms / 1000.0) * (double)CLOCKS_PER_SEC;
    while ((double)(clock() - start) < target) {
    }
}

/* Allocation counter wrapper verifies balanced malloc/free pairs across modules. */
void *uma_malloc(size_t bytes) {
    void *p = malloc(bytes);
    if (p != NULL) {
        g_mem_allocs++;
    }
    return p;
}

void uma_free(void *ptr) {
    if (ptr != NULL) {
        g_mem_frees++;
        free(ptr);
    }
}

int uma_mem_live_count(void) {
    return g_mem_allocs - g_mem_frees;
}

int read_line(char *buf, int size) {
    int len;
    int ch;
    if (buf == NULL || size <= 1) {
        return 0;
    }
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        len--;
        if (len > 0 && buf[len - 1] == '\r') {
            buf[len - 1] = '\0';
        }
    } else {
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    return 1;
}

int read_int_range(const char *prompt, int lo, int hi) {
    char buf[64];
    char *endp;
    long val;
    do {
        if (prompt != NULL) {
            printf("%s", prompt);
        }
        if (!read_line(buf, (int)sizeof(buf))) {
            return lo;
        }
        if (buf[0] == '\0') {
            printf("  [!] Empty input. Enter a number between %d and %d.\n", lo, hi);
            continue;
        }
        val = strtol(buf, &endp, 10);
        while (*endp != '\0' && isspace((unsigned char)*endp)) {
            endp++;
        }
        if (*endp != '\0' || val < (long)lo || val > (long)hi) {
            printf("  [!] Invalid input. Enter an integer in [%d..%d].\n", lo, hi);
            continue;
        }
        return (int)val;
    } while (1);
}

void read_nonempty_string(const char *prompt, char *out, int size) {
    char buf[128];
    int i, j;
    do {
        if (prompt != NULL) {
            printf("%s", prompt);
        }
        if (!read_line(buf, (int)sizeof(buf))) {
            strncpy(out, "Default", (size_t)(size - 1));
            out[size - 1] = '\0';
            return;
        }
        i = 0;
        while (buf[i] != '\0' && isspace((unsigned char)buf[i])) {
            i++;
        }
        j = (int)strlen(buf) - 1;
        while (j >= i && isspace((unsigned char)buf[j])) {
            buf[j] = '\0';
            j--;
        }
        if (buf[i] == '\0') {
            printf("  [!] Input cannot be empty.\n");
            continue;
        }
        strncpy(out, buf + i, (size_t)(size - 1));
        out[size - 1] = '\0';
        return;
    } while (1);
}

int str_equals_ci(const char *a, const char *b) {
    int i = 0;
    if (a == NULL || b == NULL) {
        return 0;
    }
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

int str_contains_ci(const char *haystack, const char *needle) {
    int hlen, nlen, i, j;
    if (haystack == NULL || needle == NULL) {
        return 0;
    }
    if (needle[0] == '\0') {
        return 1;
    }
    hlen = (int)strlen(haystack);
    nlen = (int)strlen(needle);
    if (nlen > hlen) {
        return 0;
    }
    for (i = 0; i <= hlen - nlen; i++) {
        int match = 1;
        for (j = 0; j < nlen; j++) {
            if (tolower((unsigned char)haystack[i + j]) != tolower((unsigned char)needle[j])) {
                match = 0;
                break;
            }
        }
        if (match) {
            return 1;
        }
    }
    return 0;
}

void press_enter_to_continue(void) {
    char tmp[16];
    printf("\n  Press [Enter] to continue...");
    read_line(tmp, (int)sizeof(tmp));
}

/* Module implementation: src/roster.c */
#define APT(tu, di, sp, mi, me, lo, fr, pa, la, en) \
    { (tu), (di), (sp), (mi), (me), (lo), (fr), (pa), (la), (en) }

#define SB(sp, st, pw, gu, wi) { (sp), (st), (pw), (gu), (wi) }

#define UNQ(nm, bn, fl, spv, acv, hpv, dur, ph) \
    { (nm), (bn), (fl), (spv), (acv), (hpv), (dur), (ph) }

/* All 118 Global trainee cards (Jun 2025 launch through Dec 1, 2026 Mr. C.B. & Twin Turbo). */
const UmaCard GLOBAL_ROSTER[ROSTER_COUNT] = {
    { 100101, "Special Week", "[Special Dreamer]", 3,
      APT('A','G','F','C','A','A','G','A','A','C'), SB(83,88,98,90,91), SB(0,20,0,0,10),
      UNQ("Shooting Star", "", EFF_CUR_SPD_DEC | EFF_ACCEL, 0.25, 0.20, 0.0, 5.0, 2) },
    { 100201, "Silence Suzuka", "[Innocent Silence]", 3,
      APT('A','G','D','A','A','E','A','C','E','G'), SB(101,84,77,100,88), SB(20,0,0,10,0),
      UNQ("The View from the Lead Is Mine!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 100301, "Tokai Teio", "[Peak Joy]", 3,
      APT('A','G','F','E','A','B','D','A','C','E'), SB(90,89,83,92,96), SB(20,10,0,0,0),
      UNQ("Sky-High Teio Step", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100401, "Maruzensky", "[Formula R]", 3,
      APT('A','D','B','A','B','C','A','E','G','G'), SB(96,68,86,100,100), SB(10,0,0,0,20),
      UNQ("Red Shift/LP1211-M", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 100601, "Oguri Cap", "[Starlight Beat]", 3,
      APT('A','B','E','A','A','B','F','A','A','D'), SB(101,66,106,84,93), SB(20,0,10,0,0),
      UNQ("Triumphant Pulse", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 100701, "Gold Ship", "[Red Strife]", 2,
      APT('A','G','G','C','A','A','G','B','B','A'), SB(82,96,100,77,70), SB(0,20,10,0,0),
      UNQ("Anchors Aweigh!", "Warning Shot!", EFF_TGT_SPD, 0.25, 0.0, 0.0, 6.0, 1) },
    { 100801, "Vodka", "[Wild Top Gear]", 2,
      APT('A','G','F','A','A','F','C','B','A','F'), SB(96,61,105,75,88), SB(10,0,20,0,0),
      UNQ("Cut and Drive!", "Xceleration", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100901, "Daiwa Scarlet", "[Peak Blue]", 2,
      APT('A','G','F','A','A','B','A','A','E','G'), SB(84,77,79,95,90), SB(10,0,0,20,0),
      UNQ("Resplendent Red Ace", "Red Ace", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 101001, "Taiki Shuttle", "[Wild Frontier]", 3,
      APT('A','B','A','A','E','G','C','A','E','G'), SB(96,71,98,93,92), SB(20,0,0,0,10),
      UNQ("Shooting for Victory!", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 101101, "Grass Wonder", "[Stone-Piercing Blue]", 2,
      APT('A','G','G','A','B','A','F','A','A','F'), SB(91,70,99,74,91), SB(20,0,10,0,0),
      UNQ("Where There's a Will, There's a Way", "Focused Mind", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101301, "Mejiro McQueen", "[Frontline Elegance]", 3,
      APT('A','E','G','F','A','A','B','A','D','F'), SB(71,111,71,103,94), SB(0,20,0,0,10),
      UNQ("The Duty of Dignity Calls", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 101401, "El Condor Pasa", "[El Numero 1]", 2,
      APT('A','B','F','A','A','B','E','A','A','C'), SB(85,76,80,93,91), SB(20,0,0,0,10),
      UNQ("Victoria por plancha", "Corazon Ardiente", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 3) },
    { 101501, "TM Opera O", "[O Sole Suo!]", 3,
      APT('A','E','G','E','A','A','C','A','A','G'), SB(75,108,75,102,90), SB(0,20,0,0,10),
      UNQ("This Dance Is for Vittoria!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101701, "Symboli Rudolf", "[Emperor's Path]", 3,
      APT('A','G','E','C','A','A','B','A','A','C'), SB(86,91,83,96,94), SB(0,20,0,10,0),
      UNQ("Behold Thine Emperor's Divine Might", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 101801, "Air Groove", "[Empress Road]", 2,
      APT('A','G','C','B','A','E','D','A','A','G'), SB(86,81,81,86,91), SB(10,0,20,0,0),
      UNQ("Blazing Pride", "Empress's Pride", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 102401, "Mayano Top Gun", "[Scramble Zone]", 2,
      APT('A','E','D','D','A','A','A','A','B','B'), SB(73,100,67,95,90), SB(0,20,0,10,0),
      UNQ("Flashy Landing", "1st Place Kiss", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 102701, "Mejiro Ryan", "[Down the Line]", 1,
      APT('A','G','E','C','A','B','F','A','A','F'), SB(87,66,95,71,81), SB(0,0,20,0,10),
      UNQ("Let's Pump Some Iron!", "Feel the Burn!", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 103001, "Rice Shower", "[Rosy Dreams]", 3,
      APT('A','G','E','C','A','A','B','A','C','G'), SB(71,117,70,102,90), SB(0,10,0,20,0),
      UNQ("Blue Rose Closer", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 103201, "Agnes Tachyon", "[tach-nology]", 1,
      APT('A','G','G','D','A','B','E','A','B','F'), SB(82,76,76,79,87), SB(20,0,0,10,0),
      UNQ("U=ma2", "Introduction to Physiology", EFF_REC_HP | EFF_TGT_SPD, 0.25, 0.0, 0.055, 5.0, 1) },
    { 103501, "Winning Ticket", "[Get to Winning!]", 1,
      APT('A','G','G','F','A','B','G','B','A','G'), SB(87,68,91,74,80), SB(0,10,20,0,0),
      UNQ("Our Ticket to Win!", "V Is for Victory!", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104101, "Sakura Bakushin O", "[Blossom in Learning]", 1,
      APT('A','G','A','B','G','G','A','A','F','G'), SB(87,54,93,85,81), SB(20,0,0,0,10),
      UNQ("Genius x Bakushin = Victory", "Class Rep + Speed = Bakushin", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 104501, "Super Creek", "[Murmuring Stream]", 2,
      APT('A','G','G','G','A','A','D','A','B','G'), SB(65,100,71,100,89), SB(0,10,0,0,20),
      UNQ("Pure Heart", "Clear Heart", EFF_REC_HP, 0.0, 0.0, 0.075, 0.0, 1) },
    { 105201, "Haru Urara", "[Bestest Prize]", 1,
      APT('G','A','A','B','G','G','G','G','A','B'), SB(83,58,89,86,84), SB(0,0,10,20,0),
      UNQ("Super-Duper Climax", "Super-Duper Stoked", EFF_REC_HP, 0.0, 0.0, 0.055, 0.0, 2) },
    { 105601, "Matikanefukukitaru", "[Rising Fortune]", 1,
      APT('A','F','F','C','A','A','G','B','A','F'), SB(77,81,88,81,73), SB(0,20,10,0,0),
      UNQ("I See Victory in My Future!", "Luck Be with Me!", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 106001, "Nice Nature", "[Poinsettia Ribbon]", 1,
      APT('A','G','G','C','A','A','F','B','A','D'), SB(86,72,89,69,84), SB(0,0,20,0,10),
      UNQ("Just a Little Farther!", "I Can Win Sometimes, Right?", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106101, "King Halo", "[King of Emeralds]", 1,
      APT('A','G','A','B','B','C','G','B','A','D'), SB(87,60,93,73,87), SB(0,0,20,10,0),
      UNQ("Prideful King", "Call Me King", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 102601, "Mihono Bourbon", "[MB-19890425]", 3,
      APT('A','G','C','B','A','B','A','E','G','G'), SB(96,72,92,102,88), SB(0,20,10,0,0),
      UNQ("G00 1st. Foo;", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102301, "Biwa Hayahide", "[pf. Winning Equation...]", 3,
      APT('A','F','F','C','A','A','E','A','B','E'), SB(85,93,82,93,97), SB(0,0,0,10,20),
      UNQ("Win Q.E.D.", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100302, "Tokai Teio", "[Beyond the Horizon]", 3,
      APT('A','G','F','E','A','B','D','A','C','E'), SB(89,102,80,86,93), SB(10,10,0,10,0),
      UNQ("Certain Victory", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 101302, "Mejiro McQueen", "[End of the Skies]", 3,
      APT('A','E','G','F','A','A','B','A','D','F'), SB(74,110,72,108,86), SB(0,10,10,0,10),
      UNQ("Legacy of the Strong", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 103801, "Curren Chan", "[Fille Eclair]", 3,
      APT('A','F','A','D','G','G','B','A','E','G'), SB(97,58,107,91,97), SB(10,0,20,0,0),
      UNQ("#LookatCurren", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 1) },
    { 105001, "Narita Taishin", "[Nevertheless]", 3,
      APT('A','G','F','D','A','A','G','F','B','A'), SB(96,82,99,79,94), SB(10,0,0,20,0),
      UNQ("Nemesis", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104601, "Smart Falcon", "[LOVE 4EVER]", 3,
      APT('E','A','B','A','A','E','A','D','G','G'), SB(94,85,85,100,86), SB(20,0,10,0,0),
      UNQ("SPARKLY STARDOM", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 1) },
    { 101601, "Narita Brian", "[Maverick]", 3,
      APT('A','G','F','B','A','A','G','A','A','D'), SB(93,89,100,89,79), SB(10,20,0,0,0),
      UNQ("Shadow Break", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 101802, "Air Groove", "[Quercus Civilis]", 3,
      APT('A','G','C','B','A','E','D','A','A','G'), SB(94,82,91,88,95), SB(10,0,10,10,0),
      UNQ("Eternal Moments", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 102402, "Mayano Top Gun", "[Sunlight Bouquet]", 3,
      APT('A','E','D','D','A','A','A','A','B','B'), SB(83,100,82,90,95), SB(10,10,0,0,10),
      UNQ("Flowery Maneuver", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 102001, "Seiun Sky", "[Reeling in the Big One]", 3,
      APT('A','G','G','C','A','A','A','B','D','E'), SB(98,98,88,83,83), SB(0,10,0,0,20),
      UNQ("Angling and Scheming", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 101201, "Hishi Amazon", "[Azure Amazon]", 3,
      APT('A','E','D','A','A','B','G','B','C','A'), SB(93,84,105,82,86), SB(0,0,20,10,0),
      UNQ("You and Me! One-on-One!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101102, "Grass Wonder", "[Saintly Jade Cleric]", 3,
      APT('A','G','G','A','B','A','F','A','A','F'), SB(91,83,97,79,100), SB(0,15,0,0,15),
      UNQ("Superior Heal", "", EFF_REC_HP, 0.0, 0.0, 0.055, 0.0, 1) },
    { 101402, "El Condor Pasa", "[Kukulkan Warrior]", 3,
      APT('A','B','F','A','A','B','E','A','A','C'), SB(100,75,91,97,87), SB(15,0,0,15,0),
      UNQ("Condor's Fury", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 100501, "Fuji Kiseki", "[Shooting Star Revue]", 3,
      APT('A','F','B','A','B','E','C','A','C','G'), SB(96,88,97,82,87), SB(0,0,20,0,10),
      UNQ("Lights of Vaudeville", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 104001, "Gold City", "[Authentic / 1928]", 3,
      APT('A','D','F','A','B','B','F','A','A','F'), SB(89,92,94,92,83), SB(0,0,10,20,0),
      UNQ("KEEP IT REAL.", "", EFF_ACCEL, 0.0, 0.30, 0.0, 6.0, 2) },
    { 100102, "Special Week", "[Hopp'n Happy Heart]", 3,
      APT('A','G','F','C','A','A','G','A','A','C'), SB(77,90,103,98,82), SB(0,10,10,10,0),
      UNQ("Dazzl'n Diver", "", EFF_REC_HP, 0.0, 0.0, 0.055, 0.0, 1) },
    { 100402, "Maruzensky", "[Hot Summer Night]", 3,
      APT('A','D','B','A','B','C','A','E','G','G'), SB(100,69,93,87,101), SB(15,0,0,0,15),
      UNQ("A Kiss for Courage", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 1) },
    { 105801, "Meisho Doto", "[Turbulent Blue]", 3,
      APT('A','E','G','F','A','A','F','A','B','E'), SB(93,95,85,96,81), SB(0,20,0,10,0),
      UNQ("I Never Goof Up!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103701, "Eishin Flash", "[Meisterschaft]", 3,
      APT('A','G','G','F','A','A','G','B','A','C'), SB(100,83,93,82,92), SB(0,0,10,0,20),
      UNQ("Schwarzes Schwert", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 105602, "Matikanefukukitaru", "[Lucky Tidings]", 3,
      APT('A','F','F','C','A','A','G','B','A','F'), SB(87,100,94,94,75), SB(0,10,0,10,10),
      UNQ("Bountiful Harvest", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102801, "Hishi Akebono", "[Buono Alla Moda]", 3,
      APT('A','F','A','B','F','G','B','A','C','G'), SB(99,60,108,91,92), SB(0,0,20,10,0),
      UNQ("YUMMY SPEED!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 1) },
    { 101901, "Agnes Digital", "[Full-Color Fangirling]", 3,
      APT('A','A','F','A','A','G','G','A','A','B'), SB(85,91,83,100,91), SB(8,8,7,0,7),
      UNQ("OMG! The Final Sprint!", "", EFF_TGT_SPD | EFF_LANE, 0.35, 0.0, 0.0, 5.0, 2) },
    { 103002, "Rice Shower", "[Vampire Makeover!]", 3,
      APT('A','G','E','C','A','A','B','A','C','G'), SB(76,121,67,97,89), SB(0,15,15,0,0),
      UNQ("Every Rose Has Its Fangs", "", EFF_REC_HP | EFF_OPP_DEBUFF_HP | EFF_TGT_SPD, 0.20, 0.0, 0.055, 5.0, 1) },
    { 104502, "Super Creek", "[Chiffon-Wrapped Mummy]", 3,
      APT('A','G','G','G','A','A','D','A','B','G'), SB(74,106,75,98,97), SB(14,8,0,8,0),
      UNQ("Give Mummy a Hug", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103901, "Kawakami Princess", "[Princess of Pink]", 3,
      APT('A','G','D','B','A','F','G','C','A','D'), SB(100,71,107,82,90), SB(0,0,10,20,0),
      UNQ("A Princess Must Seize Victory!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102501, "Manhattan Cafe", "[Creeping Shadow]", 3,
      APT('A','G','G','F','B','A','G','C','A','C'), SB(83,98,94,86,89), SB(0,30,0,0,0),
      UNQ("Chasing After You", "", EFF_TGT_SPD | EFF_OPP_DEBUFF_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 101702, "Symboli Rudolf", "[Archer by Moonlight]", 3,
      APT('A','G','E','C','A','A','B','A','A','C'), SB(83,87,90,90,100), SB(8,14,0,0,8),
      UNQ("Arrows Whistle, Shadows Disperse", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 104002, "Gold City", "[Autumn Cosmos]", 3,
      APT('A','D','F','A','B','B','F','A','A','F'), SB(86,98,86,98,82), SB(8,0,8,0,14),
      UNQ("Dancing in the Leaves", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 104801, "Tosen Jordan", "[Jokester Vibes]", 3,
      APT('A','G','G','F','A','B','C','A','B','G'), SB(89,98,75,101,87), SB(10,0,10,10,0),
      UNQ("Pop & Polish", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 105901, "Mejiro Dober", "[Off the Line]", 3,
      APT('A','G','E','A','A','F','C','B','A','G'), SB(96,85,97,75,97), SB(10,0,0,0,20),
      UNQ("Moving Past, and Beyond", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 100602, "Oguri Cap", "[Ashen Miracle]", 3,
      APT('A','B','E','A','A','B','F','A','A','D'), SB(94,91,111,76,78), SB(15,15,0,0,0),
      UNQ("Festive Miracle", "", EFF_TGT_SPD | EFF_ACCEL | EFF_REC_HP, 0.25, 0.30, 0.035, 5.0, 3) },
    { 102302, "Biwa Hayahide", "[Rouge Caroler]", 3,
      APT('A','F','F','C','A','A','E','A','B','E'), SB(83,99,76,96,96), SB(0,12,12,0,6),
      UNQ("Presents from X", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 102201, "Fine Motion", "[Noble Seamair]", 3,
      APT('A','G','F','A','A','C','D','A','E','C'), SB(96,84,95,88,87), SB(0,0,15,0,15),
      UNQ("Fairy Tale", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 1) },
    { 102101, "Tamamo Cross", "[Fast as Lightning]", 3,
      APT('A','F','G','E','A','A','G','A','A','A'), SB(83,95,105,83,84), SB(0,20,10,0,0),
      UNQ("White Lightning Comin' Through!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 101502, "TM Opera O", "[New Year, Same Radiance!]", 3,
      APT('A','E','G','E','A','A','C','A','A','G'), SB(87,102,74,88,99), SB(14,8,0,0,8),
      UNQ("Barcarole of Blessings", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 105202, "Haru Urara", "[New Year New Urara!]", 3,
      APT('G','A','A','A','G','G','G','G','A','B'), SB(94,54,106,98,98), SB(0,0,20,10,0),
      UNQ("114th Time's the Charm", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106901, "Sakura Chiyono O", "[Strength in Full Bloom]", 3,
      APT('A','G','E','A','A','E','B','A','F','G'), SB(93,96,78,93,90), SB(10,0,0,10,10),
      UNQ("Ambition to Surpass the Sakura", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102602, "Mihono Bourbon", "[CODE: ICING]", 3,
      APT('A','G','C','B','A','B','A','E','G','G'), SB(100,68,92,96,94), SB(10,10,10,0,0),
      UNQ("Operation Cacao", "", EFF_TGT_SPD | EFF_REC_HP, 0.25, 0.0, 0.035, 5.0, 1) },
    { 103702, "Eishin Flash", "[Precise Chocolatier]", 3,
      APT('A','G','G','F','A','A','G','B','A','C'), SB(94,88,84,82,102), SB(0,8,8,0,14),
      UNQ("Guten Appetit", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 107101, "Mejiro Ardan", "[Crystalline]", 3,
      APT('A','F','E','B','A','D','C','A','D','G'), SB(92,89,89,80,100), SB(10,0,0,0,20),
      UNQ("A Lifelong Dream, A Moment's Flight", "", EFF_TGT_SPD | EFF_SELF_HP, 0.45, 0.0, -0.010, 5.0, 3) },
    { 103301, "Admire Vega", "[Starry Nocturne]", 3,
      APT('A','G','F','C','A','C','G','G','B','A'), SB(96,79,108,69,98), SB(10,0,20,0,0),
      UNQ("Shooting Star of Dioskouroi", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106201, "Matikanetannhauser", "[Clippety-Tippety-Clop]", 2,
      APT('A','G','G','D','A','A','F','A','A','E'), SB(79,91,82,88,85), SB(0,20,0,10,0),
      UNQ("Go, Go, Mun!", "Ready, Go!", EFF_REC_HP | EFF_TGT_SPD, 0.25, 0.0, 0.055, 5.0, 1) },
    { 106801, "Kitasan Black", "[Gilded Shrine to Glory]", 3,
      APT('A','G','E','C','A','A','A','B','C','G'), SB(97,100,79,86,88), SB(20,10,0,0,0),
      UNQ("Victory Cheer!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 106701, "Satono Diamond", "[Natural Brilliance]", 3,
      APT('A','G','G','C','A','A','G','B','A','D'), SB(91,88,93,83,95), SB(0,15,0,0,15),
      UNQ("Eternal Encompassing Shine", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 107401, "Mejiro Bright", "[Brunissage Line]", 3,
      APT('A','G','F','C','A','A','G','D','A','A'), SB(89,107,87,75,92), SB(0,14,0,8,8),
      UNQ("Lovely Spring Breeze", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 6.0, 2) },
    { 100502, "Fuji Kiseki", "[Succes Etoile]", 3,
      APT('A','F','B','A','B','E','C','A','C','G'), SB(98,77,102,78,95), SB(8,0,14,0,8),
      UNQ("Ravissant", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 102002, "Seiun Sky", "[Soiree des Chatons]", 3,
      APT('A','G','G','C','A','A','A','B','D','E'), SB(101,89,84,88,88), SB(8,0,8,14,0),
      UNQ("Break It Down!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 105101, "Nishino Flower", "[Layered Petals]", 3,
      APT('A','F','A','A','E','G','F','A','A','G'), SB(93,81,95,86,95), SB(15,0,15,0,0),
      UNQ("Budding Blossom", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 107201, "Yaeno Muteki", "[Blazed Head, Covered Fists]", 3,
      APT('A','E','G','B','A','E','F','A','A','G'), SB(92,81,97,97,83), SB(0,0,20,10,0),
      UNQ("Peerless Dance of Flowering Flames", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106002, "Nice Nature", "[Run & Win]", 3,
      APT('A','G','G','C','A','A','F','B','A','D'), SB(86,86,94,86,98), SB(0,10,10,0,10),
      UNQ("Go Go Goal!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 106102, "King Halo", "[Cheerleader in Noble White]", 3,
      APT('A','G','A','B','B','C','G','B','A','D'), SB(100,62,110,89,89), SB(10,0,10,10,0),
      UNQ("Louder! Tracen Cheer!", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 103101, "Ines Fujin", "[Always Electrifying]", 3,
      APT('A','G','G','A','A','C','A','C','G','G'), SB(100,96,72,98,84), SB(15,0,0,15,0),
      UNQ("All Charged! It's Go Time!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106401, "Mejiro Palmer", "[Line Breakthrough]", 3,
      APT('A','G','G','F','A','A','A','E','F','G'), SB(92,103,76,91,88), SB(10,10,0,10,0),
      UNQ("Keep Pushing Ahead", "", EFF_REC_HP | EFF_TGT_SPD, 0.25, 0.0, 0.035, 5.0, 1) },
    { 102202, "Fine Motion", "[Titania]", 3,
      APT('A','G','F','A','A','C','D','A','E','C'), SB(89,78,89,94,100), SB(0,0,0,10,20),
      UNQ("Best Day Ever", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103802, "Curren Chan", "[Ma Cherie of the New Moon]", 3,
      APT('A','F','A','D','G','G','B','A','E','G'), SB(100,54,109,85,102), SB(10,0,10,0,10),
      UNQ("One True Color", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103401, "Inari One", "[Edomurasaki]", 3,
      APT('A','A','F','B','A','A','G','B','B','A'), SB(88,100,109,74,79), SB(0,10,20,0,0),
      UNQ("Now We're Cruisin'!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104401, "Sweep Tosho", "[Platanus Witch]", 3,
      APT('A','G','E','A','A','D','G','G','A','A'), SB(101,85,110,65,89), SB(10,0,20,0,0),
      UNQ("Victory belongs to me-Strelitzia!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101002, "Taiki Shuttle", "[Bubblegum Memories]", 3,
      APT('A','B','A','A','E','G','C','A','E','G'), SB(102,71,107,92,78), SB(0,0,30,0,0),
      UNQ("Joyful Voyage!", "", EFF_TGT_SPD | EFF_CUR_SPD_DEC, 0.35, 0.0, 0.0, 5.0, 1) },
    { 105902, "Mejiro Dober", "[Sapphire Sojourn]", 3,
      APT('A','G','E','A','A','F','C','B','A','G'), SB(94,78,92,86,100), SB(20,0,0,0,10),
      UNQ("Wherever This Wonder Leads", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 103601, "Air Shakur", "[unsigned]", 3,
      APT('A','G','G','E','A','A','G','C','A','A'), SB(99,85,95,69,102), SB(0,0,0,0,30),
      UNQ("trigger:BEAT", "", EFF_TGT_SPD | EFF_LANE, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100103, "Special Week", "[Ruler of Japan]", 3,
      APT('A','G','F','C','A','A','G','A','A','C'), SB(96,82,94,82,96), SB(10,10,0,0,10),
      UNQ("Dreams Donned with Pride!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100702, "Gold Ship", "[RUN! RUIN! LAUNCHER!]", 3,
      APT('A','G','G','C','A','A','G','B','B','A'), SB(79,93,112,73,93), SB(0,0,20,0,10),
      UNQ("564 Escapades", "", EFF_TGT_SPD | EFF_RAND_2_GOLD, 0.25, 0.0, 0.0, 5.0, 1) },
    { 101303, "Mejiro McQueen", "[Fair Lady of the Waves]", 3,
      APT('A','E','G','F','A','A','B','A','D','F'), SB(82,85,82,113,88), SB(8,8,0,0,14),
      UNQ("Your Smile Sparkles as the Waves", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 105301, "Bamboo Memory", "[Iron Ambition]", 3,
      APT('A','D','A','A','C','G','G','E','A','C'), SB(98,74,104,92,82), SB(10,0,10,10,0),
      UNQ("Red-Hot Discipline!", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 109801, "Copano Rickey", "[Eightfold Fortune]", 3,
      APT('F','A','C','A','A','G','A','A','C','G'), SB(93,87,93,87,90), SB(0,0,10,0,20),
      UNQ("Luck Runs My Way", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 104602, "Smart Falcon", "[Twilight Triumph]", 3,
      APT('E','A','B','A','A','E','A','D','G','G'), SB(99,82,82,104,83), SB(20,0,0,10,0),
      UNQ("alpha-star*", "", EFF_TGT_SPD | EFF_REC_HP, 0.25, 0.0, 0.035, 5.0, 2) },
    { 103502, "Winning Ticket", "[Dream Deliverer]", 3,
      APT('A','G','G','F','A','B','G','B','A','G'), SB(101,73,109,87,80), SB(8,0,14,8,0),
      UNQ("Ticket to Your Dreams!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 105002, "Narita Taishin", "[Difference Engineer]", 3,
      APT('A','G','F','D','A','A','G','F','B','A'), SB(90,84,93,82,101), SB(0,8,0,8,14),
      UNQ("Hephaestus", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 102901, "Yukino Bijin", "[Darl'n Snowflake]", 3,
      APT('A','B','D','A','A','E','C','A','F','G'), SB(95,86,83,95,91), SB(10,0,0,20,0),
      UNQ("Snow Bright, Snow Flight", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104201, "Seeking the Pearl", "[Rocket Star]", 3,
      APT('A','F','A','A','E','G','C','A','A','B'), SB(99,65,104,93,89), SB(10,0,0,0,20),
      UNQ("I'm Possible!", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 101902, "Agnes Digital", "[Fanatic Jiangshi]", 3,
      APT('A','A','F','A','A','G','G','A','A','B'), SB(85,91,98,105,71), SB(7,7,8,8,0),
      UNQ("THE MOE AAAA Thanks for My Life", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 105802, "Meisho Doto", "[Dot-o'-Lantern]", 3,
      APT('A','E','G','F','A','A','F','A','B','E'), SB(89,89,75,103,94), SB(0,0,15,0,15),
      UNQ("Spooky, Scary, Happy", "", EFF_TGT_SPD | EFF_OPP_DEBUFF_SPD, 0.30, 0.0, 0.0, 5.0, 2) },
    { 108701, "Aston Machan", "[Flare]", 3,
      APT('A','G','A','B','G','G','A','A','G','G'), SB(99,73,97,98,83), SB(20,0,0,10,0),
      UNQ("Silent Letter", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 107801, "Yamanin Zephyr", "[Fluttertail Spirit]", 3,
      APT('A','D','B','A','A','G','E','A','C','G'), SB(97,83,81,97,92), SB(10,0,0,10,10),
      UNQ("Sunny Breeze", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 102102, "Tamamo Cross", "[Raging Thunder]", 3,
      APT('A','F','G','E','A','A','G','A','A','A'), SB(92,83,94,92,89), SB(14,8,0,8,0),
      UNQ("Lightning Flare", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 103402, "Inari One", "[Golden Dream]", 3,
      APT('A','A','F','B','A','A','G','B','B','A'), SB(95,88,98,78,91), SB(14,0,8,0,8),
      UNQ("Firelight", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 104901, "Nakayama Festa", "[Desperate Measures]", 3,
      APT('A','G','G','C','A','B','G','A','A','D'), SB(97,92,99,75,87), SB(10,10,10,0,0),
      UNQ("Laugh at the Odds", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 110001, "Wonder Acute", "[Butterfly Sting]", 3,
      APT('G','A','D','A','A','E','C','A','C','E'), SB(84,82,84,101,99), SB(0,0,0,15,15),
      UNQ("Never Say Never", "", EFF_TGT_SPD | EFF_CUR_SPD_DEC, 0.35, 0.0, 0.0, 5.0, 3) },
    { 100802, "Vodka", "[Fiery Aqua Vitae]", 3,
      APT('A','G','F','A','A','E','C','B','A','F'), SB(98,82,99,81,90), SB(20,0,0,10,0),
      UNQ("Into High Gear!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 100902, "Daiwa Scarlet", "[Nuit Etoilee de Scarlet]", 3,
      APT('A','G','F','B','A','A','A','A','E','G'), SB(88,82,100,98,82), SB(20,0,0,0,10),
      UNQ("Queen's Lumination", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 2) },
    { 104701, "Zenno Rob Roy", "[Heroic Author]", 3,
      APT('A','G','G','E','A','A','G','A','A','E'), SB(88,97,91,74,100), SB(0,10,0,0,20),
      UNQ("Raise My Soul's Blade!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 101602, "Narita Brian", "[Ravenous Wolf]", 3,
      APT('A','G','F','B','A','A','G','A','A','D'), SB(93,98,82,97,80), SB(10,10,0,10,0),
      UNQ("Free from the Ashes", "", EFF_TGT_SPD, 0.45, 0.0, 0.0, 5.0, 3) },
    { 106702, "Satono Diamond", "[Jade's Prosperity]", 3,
      APT('A','G','G','C','A','A','G','B','A','D'), SB(88,95,82,92,93), SB(15,15,0,0,0),
      UNQ("Rain Cloud Bolt", "", EFF_TGT_SPD | EFF_REC_HP, 0.25, 0.0, 0.035, 5.0, 1) },
    { 106802, "Kitasan Black", "[Crane's Ambition]", 3,
      APT('A','G','E','C','A','A','A','B','C','G'), SB(99,85,88,82,96), SB(10,0,10,0,10),
      UNQ("Bring on the Banquet!", "", EFF_CUR_SPD_DEC | EFF_ACCEL, 0.25, 0.20, 0.0, 5.0, 2) },
    { 109901, "Hokko Tarumae", "[Starry Lightship]", 3,
      APT('G','A','F','A','A','E','B','A','G','G'), SB(95,95,78,85,97), SB(10,10,0,0,10),
      UNQ("Shine On, Tomakomai!", "", EFF_ACCEL, 0.0, 0.40, 0.0, 4.0, 2) },
    { 106501, "Daitaku Helios", "[Fun Party Night]", 3,
      APT('A','G','B','A','B','E','A','A','G','G'), SB(100,89,97,87,77), SB(15,0,15,0,0),
      UNQ("Hands in the Air Like Ya Don't Care!", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 1) },
    { 102702, "Mejiro Ryan", "[Marguerite Latte]", 3,
      APT('A','G','E','C','A','B','F','A','A','F'), SB(102,74,100,90,84), SB(20,0,0,0,10),
      UNQ("A Warm Cup for You", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 2) },
    { 103102, "Ines Fujin", "[Melt Your Heart]", 3,
      APT('A','G','G','A','A','C','A','C','G','G'), SB(102,95,72,85,96), SB(14,0,0,8,8),
      UNQ("Fresh Parlor", "", EFF_TGT_SPD | EFF_REC_HP, 0.25, 0.0, 0.035, 5.0, 1) },
    { 104301, "Shinko Windy", "[Wicked Punk]", 3,
      APT('F','A','C','A','B','G','G','A','B','F'), SB(99,76,107,81,87), SB(10,0,10,10,0),
      UNQ("Ding Dong, Boo!", "", EFF_TGT_SPD | EFF_ACCEL, 0.25, 0.30, 0.0, 5.0, 3) },
    { 105701, "Mr. C.B.", "[Clear Bliss]", 3,
      APT('A','G','G','B','A','A','G','E','A','A'), SB(101,86,92,83,88), SB(10,10,0,0,10),
      UNQ("Lyrical Journey", "", EFF_TGT_SPD, 0.35, 0.0, 0.0, 5.0, 3) },
    { 106601, "Twin Turbo", "[Turbo Engine! Full Throttle!]", 1,
      APT('A','F','G','A','A','E','A','G','G','G'), SB(99,71,78,86,66), SB(30,0,0,0,0),
      UNQ("Turbo BLAST!", "Engines LIT!", EFF_TGT_SPD | EFF_SELF_SLOW, 0.15, 0.0, -0.05, 13.0, 1) }
};

/* 14 iconic G1 race courses with exact geometry and SlopePer % hills. */
const CourseSpec G1_COURSES[COURSE_COUNT] = {
    { 10501, "Sprinters Stakes (Nakayama)", 1200, SURF_TURF, 0, 0, 890, 2,
      { {0, 200, -1.5}, {1025, 1135, 2.0} } },
    { 10701, "Takamatsunomiya Kinen (Chukyo)", 1200, SURF_TURF, 0, 0, 788, 2,
      { {100, 875, -1.0}, {875, 975, 2.0} } },
    { 10602, "Yasuda Kinen (Tokyo)", 1600, SURF_TURF, 2, 4, 1075, 3,
      { {325, 400, 2.0}, {450, 700, -1.5}, {1150, 1300, 1.5} } },
    { 10805, "Mile Championship (Kyoto)", 1600, SURF_TURF, 1, 0, 1197, 3,
      { {450, 550, 2.0}, {550, 775, 1.0}, {775, 925, -2.0} } },
    { 10611, "February Stakes (Tokyo)", 1600, SURF_DIRT, 1, 2, 1099, 2,
      { {575, 775, -1.0}, {1100, 1350, 1.5} } },
    { 10708, "Champions Cup (Chukyo)", 1800, SURF_DIRT, 2, 0, 1390, 3,
      { {0, 50, 1.5}, {825, 1425, -1.5}, {1425, 1575, 1.5} } },
    { 11103, "Tokyo Daishoten (Ohi)", 2000, SURF_DIRT, 2, 0, 1614, 0,
      { {0, 0, 0.0} } },
    { 10604, "Tenno Sho Autumn (Tokyo)", 2000, SURF_TURF, 0, 0, 1475, 3,
      { {725, 800, 2.0}, {850, 1100, -1.5}, {1550, 1700, 1.5} } },
    { 10906, "Takarazuka Kinen (Hanshin)", 2200, SURF_TURF, 1, 0, 1844, 4,
      { {0, 290, -1.0}, {295, 420, 2.0}, {1400, 1995, -1.0}, {2000, 2125, 2.0} } },
    { 10606, "Tokyo Yushun / Derby (Tokyo)", 2400, SURF_TURF, 0, 0, 1875, 4,
      { {0, 40, 1.5}, {1125, 1200, 2.0}, {1250, 1500, -1.5}, {1950, 2100, 1.5} } },
    { 10607, "Japan Cup (Tokyo)", 2400, SURF_TURF, 0, 0, 1875, 4,
      { {0, 40, 1.5}, {1125, 1200, 2.0}, {1250, 1500, -1.5}, {1950, 2100, 1.5} } },
    { 10506, "Arima Kinen (Nakayama)", 2500, SURF_TURF, 2, 4, 2190, 4,
      { {621, 731, 2.0}, {825, 1025, 1.5}, {1125, 1525, -1.5}, {2325, 2435, 2.0} } },
    { 10810, "Kikuka Sho (Kyoto)", 3000, SURF_TURF, 3, 5, 2597, 6,
      { {11, 111, 2.0}, {111, 336, 1.0}, {336, 486, -2.0}, {1850, 1950, 2.0}, {1950, 2175, 1.0}, {2175, 2325, -2.0} } },
    { 10811, "Tenno Sho Spring (Kyoto)", 3200, SURF_TURF, 0, 0, 2797, 6,
      { {208, 308, 2.0}, {308, 533, 1.0}, {533, 683, -2.0}, {2050, 2150, 2.0}, {2150, 2375, 1.0}, {2375, 2525, -2.0} } }
};

const BuyableSkill BUYABLE_SKILLS[BUYABLE_SKILL_COUNT] = {
    {  1, "Swinging Maestro",      170, 1, 0, EFF_REC_HP,       0.055, 0.0, 1 },
    {  2, "Corner Recovery",        90, 0, 0, EFF_REC_HP,       0.015, 0.0, 1 },
    {  3, "Breath of Fresh Air",   170, 1, 0, EFF_REC_HP,       0.055, 0.0, 1 },
    {  4, "Professor of Curvature",180, 1, 0, EFF_TGT_SPD,      0.35,  2.4, 1 },
    {  5, "Corner Adept",          100, 0, 0, EFF_TGT_SPD,      0.15,  2.4, 1 },
    {  6, "Groundwork",            110, 0, 0, EFF_ACCEL,        0.20,  3.0, 0 },
    {  7, "No Stopping Me!",       180, 1, 0, EFF_ACCEL,        0.40,  3.0, 2 },
    {  8, "Straightaway Spurt",    110, 0, 0, EFF_ACCEL,        0.20,  0.9, 2 },
    {  9, "Concentration",         140, 1, 1, EFF_NONE,         0.40,  0.0, 0 },
    { 10, "Focus",                  80, 0, 1, EFF_NONE,         0.90,  0.0, 0 },
    { 11, "Self-Control",           90, 0, 1, EFF_NONE,        -3.00,  0.0, 0 },
    { 12, "Homestretch Haste",     100, 0, 0, EFF_TGT_SPD,      0.15,  3.0, 3 },
    { 13, "In Body and Mind",      180, 1, 0, EFF_TGT_SPD,      0.35,  3.0, 3 },
    { 14, "On Your Left!",         180, 1, 0, EFF_ACCEL,        0.40,  1.8, 2 },
    { 15, "Rushing Gale!",         160, 1, 0, EFF_ACCEL,        0.40,  3.0, 1 },
    { 16, "Beeline Burst",         160, 1, 0, EFF_TGT_SPD,      0.35,  2.4, 3 },
    { 17, "Pace Chaser Corners",   100, 0, 0, EFF_TGT_SPD,      0.15,  3.0, 1 },
    { 18, "Front Runner Savvy",     80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 19, "Firm Conditions",        80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 20, "Standard Distance",      80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 21, "Tokyo Racecourse",       80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 22, "Nakayama Racecourse",    80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 23, "Right-Handed",           80, 0, 1, EFF_NONE,        40.00,  0.0, 0 },
    { 24, "Lone Wolf",              70, 0, 1, EFF_NONE,        40.00,  0.0, 0 }
};

const SupportCard PRESET_SUPPORTS[SUPPORT_CARD_COUNT] = {
    { "Kitasan Black [SSR]", 0, 1.25, 65 },
    { "Super Creek [SSR]",   1, 1.20, 65 },
    { "Vodka [SSR]",         2, 1.20, 65 },
    { "Haru Urara [SSR]",    3, 1.20, 60 },
    { "Fine Motion [SSR]",   4, 1.25, 65 },
    { "Biko Pegasus [SSR]",  0, 1.20, 60 }
};

int aptitude_rank_value(char grade) {
    switch (grade) {
        case 'S': return 7;
        case 'A': return 6;
        case 'B': return 5;
        case 'C': return 4;
        case 'D': return 3;
        case 'E': return 2;
        case 'F': return 1;
        default:  return 0;
    }
}

int roster_find_index_by_id(int id) {
    int i;
    for (i = 0; i < ROSTER_COUNT; i++) {
        if (GLOBAL_ROSTER[i].id == id) {
            return i;
        }
    }
    return -1;
}

const UmaCard *roster_find_by_id(int id) {
    int idx = roster_find_index_by_id(id);
    return (idx >= 0) ? &GLOBAL_ROSTER[idx] : NULL;
}

const BuyableSkill *find_buyable_skill_by_id(int id) {
    int i;
    for (i = 0; i < BUYABLE_SKILL_COUNT; i++) {
        if (BUYABLE_SKILLS[i].id == id) {
            return &BUYABLE_SKILLS[i];
        }
    }
    return NULL;
}

char roster_distance_aptitude(const UmaCard *card, DistanceType dist) {
    switch (dist) {
        case DIST_SPRINT: return card->apt.sprint;
        case DIST_MILE:   return card->apt.mile;
        case DIST_MEDIUM: return card->apt.medium;
        case DIST_LONG:   return card->apt.long_dist;
        default:          return 'C';
    }
}

char roster_style_aptitude(const UmaCard *card, RunningStyle style) {
    switch (style) {
        case STYLE_FRONT:   return card->apt.front;
        case STYLE_RUNAWAY: return card->apt.front;
        case STYLE_PACE:    return card->apt.pace;
        case STYLE_LATE:    return card->apt.late;
        case STYLE_END:     return card->apt.end_closer;
        default:            return 'C';
    }
}

RunningStyle roster_best_style(const UmaCard *card) {
    char grades[4];
    int best = 0;
    int i;
    grades[0] = card->apt.front;
    grades[1] = card->apt.pace;
    grades[2] = card->apt.late;
    grades[3] = card->apt.end_closer;
    for (i = 1; i < 4; i++) {
        if (aptitude_rank_value(grades[i]) > aptitude_rank_value(grades[best])) {
            best = i;
        }
    }
    return (RunningStyle)best;
}

const char *style_name(RunningStyle style) {
    switch (style) {
        case STYLE_FRONT:   return "Front";
        case STYLE_PACE:    return "Pace";
        case STYLE_LATE:    return "Late";
        case STYLE_END:     return "End";
        case STYLE_RUNAWAY: return "Runaway";
        default:            return "Pace";
    }
}

const char *mood_name(MoodLevel mood) {
    switch (mood) {
        case MOOD_AWFUL:  return "Awful";
        case MOOD_BAD:    return "Bad";
        case MOOD_NORMAL: return "Normal";
        case MOOD_GOOD:   return "Good";
        case MOOD_GREAT:  return "Great";
        default:          return "Normal";
    }
}

const char *ground_name(GroundCondition g) {
    switch (g) {
        case GROUND_FIRM:  return "Firm";
        case GROUND_GOOD:  return "Good";
        case GROUND_SOFT:  return "Soft";
        case GROUND_HEAVY: return "Heavy";
        default:           return "Firm";
    }
}

const char *surface_name(SurfaceType s) {
    return (s == SURF_DIRT) ? "Dirt" : "Turf";
}

const char *stat_name(int idx) {
    switch (idx) {
        case 0: return "SPD";
        case 1: return "STA";
        case 2: return "PWR";
        case 3: return "GUT";
        case 4: return "WIT";
        default: return "SPD";
    }
}

static void print_roster_row(int num, const UmaCard *u) {
    printf("  %3d | %-22.22s %-24.24s | %d* | %c%c|%c%c%c%c|%c%c%c%c | %3d/%3d/%3d/%3d/%3d\n",
           num, u->name, u->title, u->rarity,
           u->apt.turf, u->apt.dirt,
           u->apt.sprint, u->apt.mile, u->apt.medium, u->apt.long_dist,
           u->apt.front, u->apt.pace, u->apt.late, u->apt.end_closer,
           u->base.spd, u->base.sta, u->base.pwr, u->base.gut, u->base.wit);
}

int roster_browse_and_pick(const UmaCard *custom_uma, int has_custom, UmaCard *out_picked) {
    char query[48];
    int filter_dist = -1;
    int filter_style = -1;
    int filter_rarity = 0;
    int matches[ROSTER_COUNT];
    int match_count = 0;
    int page = 0;
    int page_size = 15;
    int choice;
    int i;

    query[0] = '\0';
    do {
        int total_pages;
        int start, end;
        match_count = 0;
        for (i = 0; i < ROSTER_COUNT; i++) {
            const UmaCard *u = &GLOBAL_ROSTER[i];
            if (query[0] != '\0' && !str_contains_ci(u->name, query) &&
                !str_contains_ci(u->title, query) && !str_contains_ci(u->unique.name, query)) {
                continue;
            }
            if (filter_rarity > 0 && u->rarity != filter_rarity) {
                continue;
            }
            if (filter_dist >= 0 && aptitude_rank_value(roster_distance_aptitude(u, (DistanceType)filter_dist)) < 6) {
                continue;
            }
            if (filter_style >= 0 && aptitude_rank_value(roster_style_aptitude(u, (RunningStyle)filter_style)) < 6) {
                continue;
            }
            matches[match_count++] = i;
        }

        total_pages = (match_count + page_size - 1) / page_size;
        if (total_pages < 1) {
            total_pages = 1;
        }
        if (page >= total_pages) {
            page = total_pages - 1;
        }
        if (page < 0) {
            page = 0;
        }

        printf("\n  === GLOBAL ROSTER BROWSER (Showing %d / %d Cards) ===\n", match_count, ROSTER_COUNT);
        printf("  Filters -> Query: \"%s\" | Rarity: %s | Dist(A+): %d | Style(A+): %d\n",
               query[0] ? query : "ALL",
               filter_rarity == 0 ? "ALL" : (filter_rarity == 3 ? "3*" : (filter_rarity == 2 ? "2*" : "1*")),
               filter_dist, filter_style);
        printf("  #   | Name                   Title                    | *  | TuDi|SpMiMeLo|FrPaLaEn | Base Spd/Sta/Pwr/Gut/Wit\n");
        printf("  ----+-------------------------------------------------+----+--------------------+-------------------------\n");

        start = page * page_size;
        end = start + page_size;
        if (end > match_count) {
            end = match_count;
        }
        for (i = start; i < end; i++) {
            print_roster_row(i + 1, &GLOBAL_ROSTER[matches[i]]);
        }
        if (has_custom && custom_uma != NULL) {
            printf("  %3d | [CUSTOM] %-13.13s %-24.24s | %d* | %c%c|%c%c%c%c|%c%c%c%c | %3d/%3d/%3d/%3d/%3d\n",
                   match_count + 1, custom_uma->name, custom_uma->title, custom_uma->rarity,
                   custom_uma->apt.turf, custom_uma->apt.dirt,
                   custom_uma->apt.sprint, custom_uma->apt.mile, custom_uma->apt.medium, custom_uma->apt.long_dist,
                   custom_uma->apt.front, custom_uma->apt.pace, custom_uma->apt.late, custom_uma->apt.end_closer,
                   custom_uma->base.spd, custom_uma->base.sta, custom_uma->base.pwr, custom_uma->base.gut, custom_uma->base.wit);
        }

        printf("\n  Page %d/%d | [1] Select #  [2] Next Page  [3] Prev Page  [4] Search Name/Skill\n", page + 1, total_pages);
        printf("  [5] Filter Distance(A+)  [6] Filter Style(A+)  [7] Filter Rarity  [8] Reset  [0] Back\n");
        choice = read_int_range("  Choice: ", 0, 8);

        switch (choice) {
            case 1: {
                int max_pick = match_count + (has_custom ? 1 : 0);
                int idx;
                if (max_pick == 0) {
                    printf("  [!] No matching cards.\n");
                    break;
                }
                idx = read_int_range("  Enter card # from list: ", 1, max_pick);
                if (has_custom && idx == match_count + 1) {
                    *out_picked = *custom_uma;
                } else {
                    *out_picked = GLOBAL_ROSTER[matches[idx - 1]];
                }
                printf("  Selected: %s %s (Unique: %s)\n", out_picked->name, out_picked->title, out_picked->unique.name);
                return 1;
            }
            case 2:
                if (page + 1 < total_pages) {
                    page++;
                }
                break;
            case 3:
                if (page > 0) {
                    page--;
                }
                break;
            case 4:
                printf("  Search text (empty to clear): ");
                read_line(query, (int)sizeof(query));
                page = 0;
                break;
            case 5:
                printf("  Distance (-1=All, 0=Sprint, 1=Mile, 2=Medium, 3=Long): ");
                filter_dist = read_int_range("", -1, 3);
                page = 0;
                break;
            case 6:
                printf("  Style (-1=All, 0=Front, 1=Pace, 2=Late, 3=End): ");
                filter_style = read_int_range("", -1, 3);
                page = 0;
                break;
            case 7:
                filter_rarity = read_int_range("  Rarity (0=All, 1=1*, 2=2*, 3=3*): ", 0, 3);
                page = 0;
                break;
            case 8:
                query[0] = '\0';
                filter_dist = -1;
                filter_style = -1;
                filter_rarity = 0;
                page = 0;
                break;
            case 0:
                return 0;
        }
    } while (1);
}

/* Guard against EOF so closed stdin does not trap the aptitude prompt in an endless loop. */
static char read_grade_char(const char *prompt) {
    char buf[16];
    char c;
    do {
        printf("%s", prompt);
        if (!read_line(buf, (int)sizeof(buf))) {
            return 'A';
        }
        c = buf[0];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }
        if (c == 'A' || c == 'B' || c == 'C' || c == 'D' || c == 'E' || c == 'F' || c == 'G') {
            return c;
        }
        printf("  [!] Enter aptitude grade A..G.\n");
    } while (1);
}

void roster_create_custom_uma(UmaCard *out_custom, char *name_buf, int name_sz,
                              char *title_buf, int title_sz) {
    int spd, sta, pwr, gut, wit;
    int style_pick;

    printf("\n  === CUSTOM UMA CREATOR (450 Total Base Stat Budget) ===\n");
    read_nonempty_string("  Name: ", name_buf, name_sz);
    read_nonempty_string("  Epithet/Title (e.g. [Shadow Sprinter]): ", title_buf, title_sz);

    do {
        printf("  Allocate 450 total base stats (50..130 each):\n");
        spd = read_int_range("    Speed   : ", 50, 130);
        sta = read_int_range("    Stamina : ", 50, 130);
        pwr = read_int_range("    Power   : ", 50, 130);
        gut = read_int_range("    Guts    : ", 50, 130);
        wit = 450 - (spd + sta + pwr + gut);
        if (wit < 50 || wit > 130) {
            printf("  [!] Remaining Wit (%d) must be in 50..130. Re-enter.\n", wit);
        } else {
            printf("    Wit     : %d (auto-balanced to 450)\n", wit);
            break;
        }
    } while (1);

    out_custom->id = 999901;
    out_custom->name = name_buf;
    out_custom->title = title_buf;
    out_custom->rarity = 3;
    out_custom->base.spd = spd;
    out_custom->base.sta = sta;
    out_custom->base.pwr = pwr;
    out_custom->base.gut = gut;
    out_custom->base.wit = wit;
    out_custom->growth.spd = 15;
    out_custom->growth.sta = 10;
    out_custom->growth.pwr = 5;
    out_custom->growth.gut = 0;
    out_custom->growth.wit = 0;

    out_custom->apt.turf = read_grade_char("  Turf Aptitude (A..G): ");
    out_custom->apt.dirt = read_grade_char("  Dirt Aptitude (A..G): ");
    out_custom->apt.sprint = read_grade_char("  Sprint Aptitude (A..G): ");
    out_custom->apt.mile = read_grade_char("  Mile Aptitude (A..G): ");
    out_custom->apt.medium = read_grade_char("  Medium Aptitude (A..G): ");
    out_custom->apt.long_dist = read_grade_char("  Long Aptitude (A..G): ");
    out_custom->apt.front = 'B';
    out_custom->apt.pace = 'B';
    out_custom->apt.late = 'B';
    out_custom->apt.end_closer = 'B';

    style_pick = read_int_range("  Primary Running Style (0=Front, 1=Pace, 2=Late, 3=End): ", 0, 3);
    if (style_pick == 0) out_custom->apt.front = 'A';
    else if (style_pick == 1) out_custom->apt.pace = 'A';
    else if (style_pick == 2) out_custom->apt.late = 'A';
    else out_custom->apt.end_closer = 'A';

    out_custom->unique.name = "Custom Overdrive";
    out_custom->unique.base_name = "";
    out_custom->unique.effect_flags = EFF_TGT_SPD;
    out_custom->unique.spd_val = 0.35;
    out_custom->unique.accel_val = 0.0;
    out_custom->unique.hp_val = 0.0;
    out_custom->unique.duration_sec = 5.0;
    out_custom->unique.trigger_phase = 2;

    printf("  Custom Uma '%s %s' saved!\n", out_custom->name, out_custom->title);
}

/* Module implementation: src/lists.c */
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

    if (*tail == NULL) {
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
        const CourseSpec *c = &G1_COURSES[p->course_idx];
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

/* Module implementation: src/physics.c */
DistanceType course_distance_type(int distance_m) {
    if (distance_m <= 1400) {
        return DIST_SPRINT;
    }
    if (distance_m <= 1800) {
        return DIST_MILE;
    }
    if (distance_m <= 2400) {
        return DIST_MEDIUM;
    }
    return DIST_LONG;
}

static double soft_cap_stat(int raw) {
    if (raw > STAT_SOFT_CAP) {
        return (double)STAT_SOFT_CAP + (double)(raw - STAT_SOFT_CAP) * 0.5;
    }
    return (double)raw;
}

static double race_mood_coef(MoodLevel m) {
    switch (m) {
        case MOOD_AWFUL:  return 0.96;
        case MOOD_BAD:    return 0.98;
        case MOOD_NORMAL: return 1.00;
        case MOOD_GOOD:   return 1.02;
        case MOOD_GREAT:  return 1.04;
        default:          return 1.00;
    }
}

static double dist_speed_mod(char grade) {
    switch (grade) {
        case 'S': return 1.05;
        case 'A': return 1.00;
        case 'B': return 0.90;
        case 'C': return 0.80;
        case 'D': return 0.60;
        case 'E': return 0.40;
        case 'F': return 0.20;
        default:  return 0.10;
    }
}

static double dist_accel_mod(char grade) {
    switch (grade) {
        case 'S': case 'A': case 'B': case 'C': case 'D': return 1.00;
        case 'E': return 0.60;
        case 'F': return 0.50;
        default:  return 0.40;
    }
}

static double surface_accel_mod(char grade) {
    switch (grade) {
        case 'S': return 1.05;
        case 'A': return 1.00;
        case 'B': return 0.90;
        case 'C': return 0.80;
        case 'D': return 0.70;
        case 'E': return 0.50;
        case 'F': return 0.30;
        default:  return 0.10;
    }
}

static double strategy_wit_mod(char grade) {
    switch (grade) {
        case 'S': return 1.10;
        case 'A': return 1.00;
        case 'B': return 0.85;
        case 'C': return 0.75;
        case 'D': return 0.60;
        case 'E': return 0.40;
        case 'F': return 0.20;
        default:  return 0.10;
    }
}

static double strat_speed_coef(RunningStyle st, int phase) {
    static const double tbl[5][3] = {
        { 1.000, 0.980, 0.962 }, /* Front */
        { 0.978, 0.991, 0.975 }, /* Pace */
        { 0.938, 0.998, 0.994 }, /* Late */
        { 0.931, 1.000, 1.000 }, /* End */
        { 1.063, 0.962, 0.950 }  /* Runaway */
    };
    int p = (phase >= 2) ? 2 : phase;
    return tbl[(int)st][p];
}

static double strat_accel_coef(RunningStyle st, int phase) {
    static const double tbl[5][3] = {
        { 1.000, 1.000, 0.996 },
        { 0.985, 1.000, 0.996 },
        { 0.975, 1.000, 1.000 },
        { 0.945, 1.000, 0.997 },
        { 1.170, 0.940, 0.956 }
    };
    int p = (phase >= 2) ? 2 : phase;
    return tbl[(int)st][p];
}

static double strat_hp_coef(RunningStyle st) {
    switch (st) {
        case STYLE_FRONT:   return 0.950;
        case STYLE_PACE:    return 0.890;
        case STYLE_LATE:    return 1.000;
        case STYLE_END:     return 0.995;
        case STYLE_RUNAWAY: return 0.860;
        default:            return 0.950;
    }
}

static double threshold_bonus_for_stat(double base_stat) {
    if (base_stat <= 300.0) return 0.05;
    if (base_stat <= 600.0) return 0.10;
    if (base_stat <= 900.0) return 0.15;
    return 0.20;
}

static double calc_course_speed_mod(const CourseSpec *course, const double base_stats[5]) {
    double sum = 0.0;
    int count = 0;
    if (course->thresh_stat1 >= 1 && course->thresh_stat1 <= 5) {
        sum += threshold_bonus_for_stat(base_stats[course->thresh_stat1 - 1]);
        count++;
    }
    if (course->thresh_stat2 >= 1 && course->thresh_stat2 <= 5) {
        sum += threshold_bonus_for_stat(base_stats[course->thresh_stat2 - 1]);
        count++;
    }
    if (count == 0) {
        return 1.0;
    }
    return 1.0 + (sum / (double)count);
}

static double course_slope_at(const CourseSpec *course, double dist_m) {
    int i;
    for (i = 0; i < course->slope_count; i++) {
        if (dist_m >= (double)course->slopes[i].start_m &&
            dist_m <= (double)course->slopes[i].end_m) {
            return course->slopes[i].slope_pct;
        }
    }
    return 0.0;
}

static double unique_level_scale(int lv, int is_spd) {
    static const double spd_tbl[6] = { 1.00, 1.01, 1.04, 1.07, 1.10, 1.13 };
    static const double oth_tbl[6] = { 1.00, 1.02, 1.04, 1.06, 1.08, 1.10 };
    int idx = lv - 1;
    if (idx < 0) idx = 0;
    if (idx > 5) idx = 5;
    return is_spd ? spd_tbl[idx] : oth_tbl[idx];
}

static double calc_phase_base_target(double base_speed, double adj_spd, char dist_grade,
                                     RunningStyle st, int phase) {
    double v = base_speed * strat_speed_coef(st, phase);
    if (phase >= 2) {
        v += uma_sqrt(500.0 * adj_spd) * dist_speed_mod(dist_grade) * 0.002;
    }
    return v;
}

static double calc_max_spurt_speed(double base_speed, double adj_spd, double adj_gut,
                                   char dist_grade, RunningStyle st) {
    double base_late = calc_phase_base_target(base_speed, adj_spd, dist_grade, st, 2);
    double spd_bonus = uma_sqrt(500.0 * adj_spd) * dist_speed_mod(dist_grade) * 0.002;
    double gut_bonus = uma_pow(450.0 * adj_gut, 0.597) * 0.0001;
    return (base_late + 0.01 * base_speed) * 1.05 + spd_bonus + gut_bonus;
}

static void init_runner(RacerState *r, const RacerConfig *cfg, const CourseSpec *course,
                        GroundCondition ground, int is_career_mode) {
    double m_coef = race_mood_coef(cfg->mood);
    double raw_eff[5];
    double base_st[5];
    double green_bonus[5] = { 0.0, 0.0, 0.0, 0.0, 0.0 };
    double single_mode = is_career_mode ? 400.0 : 0.0;
    double g_spd = (ground == GROUND_HEAVY) ? -50.0 : 0.0;
    double g_pwr = 0.0;
    double delay_mult = 1.0;
    double rush_base;
    double rush_mod = 0.0;
    char strat_grade;
    double wit_chance;
    int i;

    memset(r, 0, sizeof(*r));
    r->cfg = cfg;

    if (course->surface == SURF_TURF) {
        if (ground != GROUND_FIRM) {
            g_pwr = -50.0;
        }
    } else {
        g_pwr = (ground == GROUND_GOOD) ? -50.0 : -100.0;
    }

    raw_eff[0] = soft_cap_stat(cfg->stats.spd);
    raw_eff[1] = soft_cap_stat(cfg->stats.sta);
    raw_eff[2] = soft_cap_stat(cfg->stats.pwr);
    raw_eff[3] = soft_cap_stat(cfg->stats.gut);
    raw_eff[4] = soft_cap_stat(cfg->stats.wit);

    for (i = 0; i < 5; i++) {
        base_st[i] = uma_clamp(raw_eff[i] * m_coef, 1.0, (double)STAT_HARD_CAP);
    }
    r->base_wit_raw = base_st[4];

    /* Green passives evaluate real course, ground, and running-style conditions at gate init. */
    for (i = 0; i < cfg->skill_count; i++) {
        const BuyableSkill *sk = &cfg->skills[i];
        if (sk->is_green) {
            int cond_ok = 1;
            if (sk->id == 18) {
                cond_ok = (cfg->style == STYLE_FRONT || cfg->style == STYLE_RUNAWAY);
            } else if (sk->id == 19) {
                cond_ok = (ground == GROUND_FIRM);
            } else if (sk->id == 20) {
                cond_ok = ((course->distance_m % 400) == 0);
            } else if (sk->id == 21) {
                cond_ok = str_contains_ci(course->name, "Tokyo");
            } else if (sk->id == 22) {
                cond_ok = str_contains_ci(course->name, "Nakayama");
            } else if (sk->id == 23) {
                cond_ok = (!str_contains_ci(course->name, "Tokyo") &&
                           !str_contains_ci(course->name, "Chukyo"));
            }
            r->skill_eligible[i] = cond_ok;
            r->skill_fired[i] = cond_ok;
            if (!cond_ok) {
                continue;
            }
            if (sk->id == 9 || sk->id == 10) {
                delay_mult *= sk->value;
            } else if (sk->id == 11) {
                rush_mod += sk->value;
            } else if (sk->id == 18) {
                green_bonus[4] += sk->value;
            } else if (sk->id == 19) {
                green_bonus[2] += sk->value;
            } else if (sk->id == 20 || sk->id == 22) {
                green_bonus[1] += sk->value;
            } else {
                green_bonus[0] += sk->value;
            }
        } else {
            wit_chance = 100.0 - 9000.0 / r->base_wit_raw;
            if (wit_chance < 20.0) {
                wit_chance = 20.0;
            }
            r->skill_eligible[i] = (uma_rand_double() * 100.0 < wit_chance) ? 1 : 0;
        }
    }

    strat_grade = roster_style_aptitude(&cfg->card, cfg->style);
    r->adj_spd = uma_clamp(base_st[0] * calc_course_speed_mod(course, base_st) +
                           g_spd + single_mode + green_bonus[0], 1.0, (double)STAT_HARD_CAP);
    r->adj_sta = uma_clamp(base_st[1] + single_mode + green_bonus[1], 1.0, (double)STAT_HARD_CAP);
    r->adj_pwr = uma_clamp(base_st[2] + g_pwr + single_mode + green_bonus[2], 1.0, (double)STAT_HARD_CAP);
    r->adj_gut = uma_clamp(base_st[3] + single_mode + green_bonus[3], 1.0, (double)STAT_HARD_CAP);
    r->adj_wit = uma_clamp(base_st[4] * strategy_wit_mod(strat_grade) +
                           single_mode + green_bonus[4], 1.0, (double)STAT_HARD_CAP);

    r->max_hp = 0.8 * strat_hp_coef(cfg->style) * r->adj_sta + (double)course->distance_m;
    r->hp = r->max_hp;
    r->cur_spd = START_SPEED_MS;
    r->actual_spd = START_SPEED_MS;
    r->start_dash = 1;
    r->start_delay = uma_rand_range(0.0, 0.1) * delay_mult;
    r->pk_coef = 1.0;
    r->last_section = 0;

    rush_base = 6.5 / uma_log10(0.1 * r->adj_wit + 1.0);
    rush_base = rush_base * rush_base + rush_mod;
    if (rush_base < 1.0) {
        rush_base = 1.0;
    }
    if (uma_rand_double() * 100.0 < rush_base) {
        r->rush_section = uma_rand_int(2, 9);
    } else {
        r->rush_section = -1;
    }
}

static void plan_last_spurt(RacerState *r, const CourseSpec *course,
                            double base_speed, char dist_grade) {
    double v_base2 = calc_phase_base_target(base_speed, r->adj_spd, dist_grade, r->cfg->style, 2);
    double v_max = calc_max_spurt_speed(base_speed, r->adj_spd, r->adj_gut, dist_grade, r->cfg->style);
    double rem_dist = (double)course->distance_m - 60.0 - r->dist_m;
    double guts_mod = 1.0 + 200.0 / uma_sqrt(600.0 * r->adj_gut);
    double v;
    double accept_p;

    r->spurt_planned = 1;
    if (rem_dist <= 10.0) {
        r->spurt_target_spd = v_max;
        r->in_spurt = 1;
        return;
    }

    accept_p = 15.0 + 0.05 * r->adj_wit;
    for (v = v_max; v >= v_base2; v -= 0.1) {
        double time_needed = rem_dist / v;
        double drain_rate = 20.0 * ((v - base_speed + 12.0) * (v - base_speed + 12.0)) / 144.0 * guts_mod;
        double hp_needed = time_needed * drain_rate;
        if (r->hp >= hp_needed) {
            if (v >= v_max - 0.05 || uma_rand_double() * 100.0 < accept_p) {
                r->spurt_target_spd = v;
                r->in_spurt = 1;
                return;
            }
        }
    }
    r->spurt_target_spd = v_base2;
    r->in_spurt = 1;
}

static void push_event_feed(RaceResult *res, char *latest_line, int latest_sz, const char *msg) {
    if (latest_line != NULL && latest_sz > 0) {
        strncpy(latest_line, msg, (size_t)(latest_sz - 1));
        latest_line[latest_sz - 1] = '\0';
    }
    if (res != NULL && res->event_feed_count < MAX_EVENT_FEED) {
        strncpy(res->event_feed[res->event_feed_count], msg, 79);
        res->event_feed[res->event_feed_count][79] = '\0';
        res->event_feed_count++;
    }
}

static void apply_skill_effects(RacerState *r, RacerState *all, int n_runners, int self_idx,
                                unsigned int flags, double spd_v, double acc_v, double hp_v,
                                double base_dur, int course_dist_m, int is_unique, int unique_lv,
                                RaceResult *res, char *latest_line, int latest_sz, const char *sk_name) {
    double dur = base_dur * ((double)course_dist_m / 1000.0);
    double s_scale = is_unique ? unique_level_scale(unique_lv, 1) : 1.0;
    double o_scale = is_unique ? unique_level_scale(unique_lv, 0) : 1.0;
    char msg[80];
    int j;

    if (flags & EFF_TGT_SPD) {
        r->active_tgt_spd_mod = spd_v * s_scale;
        r->skill_tgt_rem = dur;
    }
    if (flags & EFF_CUR_SPD_DEC) {
        r->active_cur_spd_mod = spd_v * o_scale;
        r->skill_cur_rem = dur;
    }
    if (flags & EFF_ACCEL) {
        r->active_accel_mod = acc_v * o_scale;
        r->skill_acc_rem = dur;
    }
    if (flags & EFF_REC_HP) {
        double heal = r->max_hp * (hp_v * o_scale);
        r->hp = uma_clamp(r->hp + heal, 0.0, r->max_hp);
        if (r->phase >= 2) {
            r->spurt_planned = 0;
        }
    }
    if (flags & EFF_SELF_HP) {
        r->hp = uma_clamp(r->hp + r->max_hp * hp_v, 1.0, r->max_hp);
    }
    if (flags & EFF_SELF_SLOW) {
        r->active_cur_spd_mod += hp_v;
    }
    if (flags & EFF_LANE) {
        r->cur_spd += uma_sqrt(0.0002 * r->adj_pwr);
    }
    if (flags & EFF_OPP_DEBUFF_HP) {
        for (j = 0; j < n_runners; j++) {
            if (j != self_idx && !all[j].finished) {
                all[j].hp = uma_clamp(all[j].hp - all[j].max_hp * 0.02, 0.0, all[j].max_hp);
            }
        }
    }
    if (flags & EFF_OPP_DEBUFF_SPD) {
        for (j = 0; j < n_runners; j++) {
            if (j != self_idx && !all[j].finished) {
                all[j].cur_spd = uma_clamp(all[j].cur_spd - 0.15, 3.0, 30.0);
            }
        }
    }
    if (flags & EFF_RAND_2_GOLD) {
        r->hp = uma_clamp(r->hp + r->max_hp * 0.055, 0.0, r->max_hp);
        r->active_accel_mod += 0.30;
        r->skill_acc_rem = (r->skill_acc_rem > dur) ? r->skill_acc_rem : dur;
    }

    if (r->cfg->is_player || is_unique) {
        snprintf(msg, sizeof(msg), "%s: %s", r->cfg->card.name, sk_name);
        strncpy(r->last_event, sk_name, sizeof(r->last_event) - 1);
        r->last_event[sizeof(r->last_event) - 1] = '\0';
        push_event_feed(res, latest_line, latest_sz, msg);
    }
}

void simulate_race(const RacerConfig *configs, int n_runners, int course_idx,
                   GroundCondition ground, int is_career_mode,
                   const MonteCarloForecast *forecast,
                   RaceFrameHook hook, void *userdata,
                   RaceResult *out_result) {
    const CourseSpec *course = &G1_COURSES[course_idx];
    DistanceType dtype = course_distance_type(course->distance_m);
    double base_speed = 20.0 - ((double)course->distance_m - 2000.0) / 1000.0;
    double ground_hp_mod = 1.0;
    RacerState runners[MAX_RUNNERS];
    int order[MAX_RUNNERS];
    int tmp_order[MAX_RUNNERS];
    double sim_time = 0.0;
    int tick = 0;
    int keyframe = 0;
    int all_finished = 0;
    char latest_event[80];
    int i, j;

    if (n_runners < 1) n_runners = 1;
    if (n_runners > MAX_RUNNERS) n_runners = MAX_RUNNERS;

    if (course->surface == SURF_TURF && (ground == GROUND_SOFT || ground == GROUND_HEAVY)) {
        ground_hp_mod = 1.02;
    } else if (course->surface == SURF_DIRT && ground == GROUND_SOFT) {
        ground_hp_mod = 1.01;
    } else if (course->surface == SURF_DIRT && ground == GROUND_HEAVY) {
        ground_hp_mod = 1.02;
    }

    latest_event[0] = '\0';
    if (out_result != NULL) {
        memset(out_result, 0, sizeof(*out_result));
        out_result->course_idx = course_idx;
        out_result->ground = ground;
        out_result->n_runners = n_runners;
    }

    for (i = 0; i < n_runners; i++) {
        init_runner(&runners[i], &configs[i], course, ground, is_career_mode);
        order[i] = i;
    }
    push_event_feed(out_result, latest_event, (int)sizeof(latest_event),
                    "Gates open! Race telemetry active.");

    while (!all_finished && tick < 5000) {
        int leader_idx = 0;
        double leader_dist = -1.0;
        double sec_len = (double)course->distance_m / 24.0;
        int fronts_nearby = 0;

        for (i = 0; i < n_runners; i++) {
            if (runners[i].dist_m > leader_dist) {
                leader_dist = runners[i].dist_m;
                leader_idx = i;
            }
        }

        for (i = 0; i < n_runners; i++) {
            if (!runners[i].finished && runners[i].cfg->style == STYLE_FRONT) {
                if (uma_fabs(leader_dist - runners[i].dist_m) <= 3.75) {
                    fronts_nearby++;
                }
            }
        }

        all_finished = 1;
        for (i = 0; i < n_runners; i++) {
            RacerState *r = &runners[i];
            char d_grade;
            char s_grade;
            int sec;
            double slope;
            double slope_mod = 0.0;
            double base_accel = BASE_ACCEL_FLAT;
            double min_speed;
            double base_tgt;
            double status_hp_mod = 1.0;
            double downhill_hp_mod = 1.0;
            double guts_late_mod = 1.0;
            double accel_val;
            double eff_dt = DT_SEC;

            if (r->finished) {
                continue;
            }
            all_finished = 0;

            if (tick == 0 && r->start_delay >= DT_SEC) {
                continue;
            }
            if (tick == 0 && r->start_delay > 0.0) {
                eff_dt = DT_SEC - r->start_delay;
            }

            d_grade = roster_distance_aptitude(&r->cfg->card, dtype);
            s_grade = (course->surface == SURF_TURF) ? r->cfg->card.apt.turf : r->cfg->card.apt.dirt;

            sec = (int)(r->dist_m / sec_len) + 1;
            if (sec < 1) sec = 1;
            if (sec > 24) sec = 24;
            r->phase = (sec <= 4) ? 0 : (sec <= 16 ? 1 : (sec <= 20 ? 2 : 3));

            if (sec != r->last_section) {
                double max_pct = (r->adj_wit / 5500.0) * uma_log10(r->adj_wit * 0.1);
                double min_pct = max_pct - 0.65;
                r->sec_rng_pct = uma_rand_range(min_pct, max_pct);
                r->last_section = sec;

                if (r->rush_section == sec && !r->is_rushed) {
                    r->is_rushed = 1;
                    r->rushed_timer = 12.0;
                    r->rushed_cd = 3.0;
                    if (r->cfg->is_player) {
                        push_event_feed(out_result, latest_event, (int)sizeof(latest_event),
                                        "ALERT: Runner RUSHED (1.6x HP burn)!");
                    }
                }
            }

            /* Tick down active timers */
            if (r->skill_tgt_rem > 0.0) {
                r->skill_tgt_rem -= eff_dt;
                if (r->skill_tgt_rem <= 0.0) r->active_tgt_spd_mod = 0.0;
            }
            if (r->skill_cur_rem > 0.0) {
                r->skill_cur_rem -= eff_dt;
                if (r->skill_cur_rem <= 0.0) {
                    /* Natural decel transfers current-speed mod into cur_spd on expiry. */
                    r->cur_spd += r->active_cur_spd_mod;
                    r->active_cur_spd_mod = 0.0;
                }
            }
            if (r->skill_acc_rem > 0.0) {
                r->skill_acc_rem -= eff_dt;
                if (r->skill_acc_rem <= 0.0) r->active_accel_mod = 0.0;
            }

            if (r->is_rushed) {
                r->rushed_timer -= eff_dt;
                r->rushed_cd -= eff_dt;
                if (r->rushed_cd <= 0.0) {
                    r->rushed_cd = 3.0;
                    if (uma_rand_double() < 0.55) {
                        r->is_rushed = 0;
                    }
                }
                if (r->rushed_timer <= 0.0) {
                    r->is_rushed = 0;
                }
            }

            /* Activate Unique (100% no Wit check) and eligible buyable skills */
            if (!r->unique_fired && r->phase >= r->cfg->card.unique.trigger_phase &&
                r->dist_m >= 120.0) {
                r->unique_fired = 1;
                apply_skill_effects(r, runners, n_runners, i,
                                    r->cfg->card.unique.effect_flags,
                                    r->cfg->card.unique.spd_val,
                                    r->cfg->card.unique.accel_val,
                                    r->cfg->card.unique.hp_val,
                                    r->cfg->card.unique.duration_sec,
                                    course->distance_m, 1, r->cfg->unique_level,
                                    out_result, latest_event, (int)sizeof(latest_event),
                                    r->cfg->card.unique.name);
            }
            for (j = 0; j < r->cfg->skill_count; j++) {
                const BuyableSkill *sk = &r->cfg->skills[j];
                if (!sk->is_green && r->skill_eligible[j] && !r->skill_fired[j] &&
                    r->phase >= sk->trigger_phase && r->dist_m >= 60.0) {
                    r->skill_fired[j] = 1;
                    apply_skill_effects(r, runners, n_runners, i, sk->effect_flags,
                                        (sk->effect_flags & EFF_TGT_SPD) ? sk->value : 0.0,
                                        (sk->effect_flags & EFF_ACCEL) ? sk->value : 0.0,
                                        (sk->effect_flags & EFF_REC_HP) ? sk->value : 0.0,
                                        sk->duration_sec, course->distance_m, 0, 1,
                                        out_result, latest_event, (int)sizeof(latest_event),
                                        sk->name);
                }
            }

            /* 2nd Anni Charge Up / Conserve Power banking in sections 1..10 */
            if (r->adj_pwr > 1200.0 && sec <= 10 && !r->is_rushed && !r->in_spot_struggle) {
                double style_c = (r->cfg->style == STYLE_PACE) ? 0.75 :
                                 (r->cfg->style == STYLE_END ? 0.70 : 1.00);
                double pk_c = (r->pk_coef < 0.99) ? 6.7 : 4.2;
                r->conserved_power += pk_c * style_c * eff_dt;
            }

            /* Position Keep (Sections 1..10) */
            if (sec <= 10) {
                double gap = leader_dist - r->dist_m;
                if (r->cfg->style == STYLE_FRONT || r->cfg->style == STYLE_RUNAWAY) {
                    r->pk_coef = (i != leader_idx) ? 1.05 : 1.00;
                } else {
                    double cf = 0.0008 * ((double)course->distance_m - 1000.0) + 1.0;
                    double min_g = (r->cfg->style == STYLE_PACE) ? 3.0 :
                                   (r->cfg->style == STYLE_LATE ? 6.5 * cf : 7.5 * cf);
                    double max_g = (r->cfg->style == STYLE_PACE) ? 5.0 * cf :
                                   (r->cfg->style == STYLE_LATE ? 7.0 * cf : 8.0 * cf);
                    if (gap > max_g) {
                        r->pk_coef = 1.04;
                    } else if (gap < min_g && r->skill_tgt_rem <= 0.0) {
                        r->pk_coef = (r->phase == 0) ? 0.915 : 0.945;
                    } else {
                        r->pk_coef = 1.00;
                    }
                }
            } else {
                r->pk_coef = 1.00;
            }

            /* Spot Struggle (Early/Mid Front vs Front clash) */
            if (r->cfg->style == STYLE_FRONT && sec <= 8 && r->dist_m >= 150.0 && fronts_nearby >= 2) {
                if (!r->in_spot_struggle) {
                    r->in_spot_struggle = 1;
                    r->spot_timer = uma_sqrt(700.0 * r->adj_gut) * 0.012 *
                                    strategy_wit_mod(roster_style_aptitude(&r->cfg->card, r->cfg->style));
                    r->conserved_power *= 0.95;
                }
            }
            if (r->in_spot_struggle) {
                r->spot_timer -= eff_dt;
                if (r->spot_timer <= 0.0 || sec >= 9) {
                    r->in_spot_struggle = 0;
                }
            }

            /* Last Spurt Planning on entering Phase 2 */
            if (r->phase >= 2 && !r->spurt_planned) {
                plan_last_spurt(r, course, base_speed, d_grade);
                if (r->adj_pwr > 1200.0 && r->conserved_power > 0.0) {
                    static const double dist_c[4] = { 0.45, 1.0, 0.875, 0.80 };
                    double cdur = r->conserved_power * uma_sqrt((double)course->distance_m) *
                                  dist_c[(int)dtype] / 1450.0;
                    if (cdur >= 0.2) {
                        r->charge_accel_rem = cdur;
                        r->charge_accel_val = uma_sqrt((r->adj_pwr - 1200.0) * 130.0) * 0.001;
                    }
                }
                if (r->cfg->is_player) {
                    push_event_feed(out_result, latest_event, (int)sizeof(latest_event),
                                    "PHASE 3/4: LAST SPURT ENGAGED!");
                }
            }

            /* Dueling on final straight */
            if (!r->duel_used && r->dist_m >= (double)course->final_straight_m &&
                r->hp >= r->max_hp * 0.15) {
                int near_rival = 0;
                for (j = 0; j < n_runners; j++) {
                    if (j != i && !runners[j].finished &&
                        uma_fabs(runners[j].dist_m - r->dist_m) < 3.0 &&
                        uma_fabs(runners[j].cur_spd - r->cur_spd) < 0.6) {
                        near_rival = 1;
                        break;
                    }
                }
                if (near_rival) {
                    r->duel_sustain += eff_dt;
                    if (r->duel_sustain >= 2.0) {
                        r->in_duel = 1;
                        r->duel_used = 1;
                        if (r->cfg->is_player) {
                            push_event_feed(out_result, latest_event, (int)sizeof(latest_event),
                                            "DUELING! Final straight Guts clash!");
                        }
                    }
                } else {
                    r->duel_sustain = 0.0;
                }
            }
            if (r->in_duel && r->hp < r->max_hp * 0.05) {
                r->in_duel = 0;
            }

            /* Uphills reduce base acceleration and apply a Power-scaled speed penalty. */
            slope = course_slope_at(course, r->dist_m);
            if (slope > 1.0) {
                slope_mod = -(slope * 200.0 / r->adj_pwr);
                base_accel = BASE_ACCEL_UPHILL;
                r->in_downhill = 0;
            } else if (slope < -1.0) {
                r->downhill_check_cd -= eff_dt;
                if (!r->in_downhill && r->downhill_check_cd <= 0.0) {
                    r->downhill_check_cd = 1.0;
                    if (uma_rand_double() * 100.0 < r->adj_wit * 0.04) {
                        r->in_downhill = 1;
                    }
                }
                if (r->in_downhill) {
                    slope_mod = 0.3 + uma_fabs(slope) / 10.0;
                    downhill_hp_mod = 0.4;
                }
            } else {
                r->in_downhill = 0;
            }

            min_speed = 0.85 * base_speed + uma_sqrt(200.0 * r->adj_gut) * 0.001;
            base_tgt = (r->in_spurt && r->phase >= 2)
                       ? r->spurt_target_spd
                       : calc_phase_base_target(base_speed, r->adj_spd, d_grade, r->cfg->style, r->phase);

            r->target_spd = (base_tgt * r->pk_coef) +
                            (r->in_spurt ? 0.0 : base_speed * r->sec_rng_pct / 100.0) +
                            r->active_tgt_spd_mod + slope_mod;

            if (r->in_spot_struggle) {
                r->target_spd += uma_pow(500.0 * r->adj_gut, 0.6) * 0.0001;
            }
            if (r->in_duel) {
                r->target_spd += uma_pow(200.0 * r->adj_gut, 0.708) * 0.0001;
            }
            if (r->hp <= 0.0) {
                r->target_spd = min_speed;
            }
            r->target_spd = uma_clamp(r->target_spd, min_speed, MAX_SPEED_MS);

            if (r->start_dash && r->cur_spd >= 0.85 * base_speed) {
                r->cur_spd = 0.85 * base_speed;
                r->start_dash = 0;
            }

            if (r->cur_spd <= r->target_spd) {
                accel_val = base_accel * uma_sqrt(500.0 * r->adj_pwr) *
                            strat_accel_coef(r->cfg->style, r->phase) *
                            surface_accel_mod(s_grade) * dist_accel_mod(d_grade) +
                            r->active_accel_mod + (r->start_dash ? START_DASH_ACCEL : 0.0);
                if (r->charge_accel_rem > 0.0) {
                    accel_val += r->charge_accel_val;
                    r->charge_accel_rem -= eff_dt;
                }
                if (r->in_duel) {
                    accel_val += uma_pow(160.0 * r->adj_gut, 0.59) * 0.0001;
                }
                r->cur_spd += accel_val * eff_dt;
                if (r->cur_spd > r->target_spd) {
                    r->cur_spd = r->target_spd;
                }
            } else {
                double dec = (r->hp <= 0.0) ? -1.2 :
                             (r->pk_coef < 0.99 ? -0.5 :
                              (r->phase == 0 ? -1.2 : (r->phase == 1 ? -0.8 : -1.0)));
                r->cur_spd += dec * eff_dt;
                if (r->cur_spd < r->target_spd) {
                    r->cur_spd = r->target_spd;
                }
            }
            if (!r->start_dash && r->cur_spd < min_speed) {
                r->cur_spd = min_speed;
            }

            if (r->is_rushed) status_hp_mod = 1.6;
            else if (r->in_spot_struggle) status_hp_mod = 1.4;
            else if (r->pk_coef < 0.99) status_hp_mod = 0.6;

            if (r->phase >= 2) {
                guts_late_mod = 1.0 + 200.0 / uma_sqrt(600.0 * r->adj_gut);
            }

            r->hp -= (20.0 * ((r->cur_spd - base_speed + 12.0) * (r->cur_spd - base_speed + 12.0)) / 144.0) *
                     status_hp_mod * downhill_hp_mod * ground_hp_mod * guts_late_mod * eff_dt;
            if (r->hp < 0.0) {
                r->hp = 0.0;
            }

            r->actual_spd = uma_clamp(r->cur_spd + r->active_cur_spd_mod, 1.0, MAX_SPEED_MS);
            r->dist_m += r->actual_spd * eff_dt;

            if (r->dist_m >= (double)course->distance_m) {
                double overshoot = r->dist_m - (double)course->distance_m;
                double frac = (r->actual_spd > 0.0) ? overshoot / r->actual_spd : 0.0;
                r->dist_m = (double)course->distance_m;
                r->finished = 1;
                r->finish_time = sim_time + eff_dt - frac;
                r->disp_time = r->finish_time * DISPLAY_TIME_SCALE;
            }
        }

        if (out_result != NULL && (tick % 18 == 0) && out_result->sample_count < MAX_TICK_SAMPLES) {
            RaceTickSample *smp = &out_result->samples[out_result->sample_count++];
            smp->sim_time = sim_time;
            smp->phase = runners[0].phase;
            smp->dist_m = runners[0].dist_m;
            smp->speed = runners[0].actual_spd;
            smp->hp_pct = (runners[0].max_hp > 0.0) ? (runners[0].hp / runners[0].max_hp) * 100.0 : 0.0;
            strncpy(smp->event_note, runners[0].last_event, sizeof(smp->event_note) - 1);
            smp->event_note[sizeof(smp->event_note) - 1] = '\0';
            runners[0].last_event[0] = '\0';
        }

        if (hook != NULL && (tick % 18 == 0 || all_finished)) {
            hook(keyframe++, sim_time, runners, n_runners, course, forecast, latest_event, userdata);
        }

        sim_time += DT_SEC;
        tick++;
    }

    if (out_result != NULL) {
        for (i = 0; i < n_runners; i++) {
            if (!runners[i].finished) {
                runners[i].finish_time = sim_time + ((double)course->distance_m - runners[i].dist_m) / 15.0;
                runners[i].disp_time = runners[i].finish_time * DISPLAY_TIME_SCALE;
            }
            out_result->configs[i] = configs[i];
            strncpy(out_result->runner_names[i], configs[i].card.name, 47);
            out_result->runner_names[i][47] = '\0';
            out_result->actual_times[i] = runners[i].finish_time;
            out_result->display_times[i] = runners[i].disp_time;
            out_result->end_hp_pct[i] = (runners[i].max_hp > 0.0)
                                        ? (runners[i].hp / runners[i].max_hp) * 100.0 : 0.0;
            order[i] = i;
        }
        merge_sort_standings_recursive(order, out_result->display_times, 0, n_runners - 1, tmp_order);
        for (i = 0; i < n_runners; i++) {
            out_result->order[i] = order[i];
        }
    }
}

void run_monte_carlo_forecast(const RacerConfig *configs, int n_runners,
                              int course_idx, GroundCondition ground,
                              int is_career_mode, int simulations,
                              MonteCarloForecast *out_forecast) {
    int wins[MAX_RUNNERS] = { 0 };
    int top3[MAX_RUNNERS] = { 0 };
    double sum_t[MAX_RUNNERS] = { 0.0 };
    RaceResult res;
    int s, i;

    if (simulations < 1) simulations = 1;
    memset(out_forecast, 0, sizeof(*out_forecast));
    out_forecast->simulations = simulations;

    for (s = 0; s < simulations; s++) {
        simulate_race(configs, n_runners, course_idx, ground, is_career_mode,
                      NULL, NULL, NULL, &res);
        wins[res.order[0]]++;
        for (i = 0; i < n_runners; i++) {
            if (i < 3) {
                top3[res.order[i]]++;
            }
            sum_t[i] += res.display_times[i];
        }
    }

    for (i = 0; i < n_runners; i++) {
        out_forecast->win_prob[i] = ((double)wins[i] / (double)simulations) * 100.0;
        out_forecast->top3_prob[i] = ((double)top3[i] / (double)simulations) * 100.0;
        out_forecast->avg_finish_time[i] = sum_t[i] / (double)simulations;
    }
}

int calc_uma_rating(const StatBlock *st, int skill_count, int unique_lv) {
    int stat_sum = st->spd + st->sta + st->pwr + st->gut + st->wit;
    return stat_sum * 2 + skill_count * 420 + unique_lv * 340;
}

void format_rank_grade(int rating, char *out_grade, int out_size) {
    const char *g;
    if (rating >= 15800) g = "UG";
    else if (rating >= 14500) g = "SS";
    else if (rating >= 13500) g = "S+";
    else if (rating >= 12000) g = "S";
    else if (rating >= 10500) g = "A+";
    else if (rating >= 9000)  g = "A";
    else if (rating >= 7500)  g = "B+";
    else if (rating >= 6000)  g = "B";
    else g = "C";
    strncpy(out_grade, g, (size_t)(out_size - 1));
    out_grade[out_size - 1] = '\0';
}

void format_race_time(double sec, char *out, int out_size) {
    int mins = (int)(sec / 60.0);
    double rem = sec - (double)mins * 60.0;
    snprintf(out, (size_t)out_size, "%d:%05.2f", mins, rem);
}

void format_margin(double lead_disp_time, double my_disp_time, char *out, int out_size) {
    double dt = my_disp_time - lead_disp_time;
    double dist = dt * 15.0;
    if (dt <= 0.005) {
        snprintf(out, (size_t)out_size, "---");
    } else if (dist <= 0.25) {
        snprintf(out, (size_t)out_size, "Nose");
    } else if (dist <= 0.50) {
        snprintf(out, (size_t)out_size, "Head");
    } else if (dist <= 0.90) {
        snprintf(out, (size_t)out_size, "Neck");
    } else {
        snprintf(out, (size_t)out_size, "%.1f L", dist / BASHIN_M);
    }
}

/* Module implementation: src/hud.c */
static const char *palette_ansi(HudPalette p) {
    switch (p) {
        case PAL_GREEN: return "\033[32m";
        case PAL_AMBER: return "\033[33m";
        case PAL_CYAN:  return "\033[36m";
        case PAL_SLATE: return "\033[94m";
        default:        return "";
    }
}

static const char *accent_ansi(HudPalette p) {
    switch (p) {
        case PAL_GREEN: return "\033[92m";
        case PAL_AMBER: return "\033[93m";
        case PAL_CYAN:  return "\033[96m";
        case PAL_SLATE: return "\033[97m";
        default:        return "";
    }
}

void hud_apply_palette(const HudConfig *cfg) {
    if (cfg->palette == PAL_PLAIN) {
        return;
    }
    printf("%s", palette_ansi(cfg->palette));
}

void hud_reset_color(const HudConfig *cfg) {
    if (cfg->palette == PAL_PLAIN) {
        return;
    }
    printf("\033[0m");
}

void hud_print_box_line(const HudConfig *cfg, char kind, int width) {
    const char *l;
    const char *m;
    const char *r;
    int i;

    if (cfg->ascii_mode || cfg->palette == PAL_PLAIN) {
        l = "+";
        m = (kind == '=') ? "=" : "-";
        r = "+";
    } else {
        if (kind == 'T') {
            l = "\xE2\x94\x8C"; m = "\xE2\x94\x80"; r = "\xE2\x94\x90";
        } else if (kind == 'B') {
            l = "\xE2\x94\x94"; m = "\xE2\x94\x80"; r = "\xE2\x94\x98";
        } else {
            l = "\xE2\x94\x9C"; m = "\xE2\x94\x80"; r = "\xE2\x94\xA4";
        }
    }

    printf("  %s", l);
    for (i = 0; i < width - 2; i++) {
        printf("%s", m);
    }
    printf("%s\n", r);
}

static const char *vbar(const HudConfig *cfg) {
    return (cfg->ascii_mode || cfg->palette == PAL_PLAIN) ? "|" : "\xE2\x94\x82";
}

void hud_print_banner(const HudConfig *cfg, const char *subtitle) {
    const char *vb = vbar(cfg);
    hud_apply_palette(cfg);
    hud_print_box_line(cfg, 'T', 80);
    printf("  %s %s[URA]%s %-68.68s %s\n",
           vb, accent_ansi(cfg->palette),
           (cfg->palette == PAL_PLAIN ? "" : palette_ansi(cfg->palette)),
           "UMABELLI // TRACEN COGITATOR (GLOBAL 2ND ANNI ENGINE)", vb);
    printf("  %s %-74.74s %s\n", vb, subtitle, vb);
    hud_print_box_line(cfg, 'B', 80);
    hud_reset_color(cfg);
}

static void build_hp_bar(double pct, char *out, int width, int ascii_mode) {
    int filled = (int)((pct / 100.0) * (double)width + 0.5);
    int i;
    int pos = 0;
    if (filled < 0) filled = 0;
    if (filled > width) filled = width;

    for (i = 0; i < width; i++) {
        if (ascii_mode) {
            out[pos++] = (i < filled) ? '#' : '.';
        } else {
            const char *g = (i < filled) ? "\xE2\x96\x88" : "\xE2\x96\x91";
            out[pos++] = g[0];
            out[pos++] = g[1];
            out[pos++] = g[2];
        }
    }
    out[pos] = '\0';
}

void hud_render_race_frame(int keyframe_idx, double sim_time,
                           const RacerState *runners, int n_runners,
                           const CourseSpec *course,
                           const MonteCarloForecast *forecast,
                           const char *event_line, void *userdata) {
    const HudConfig *cfg = (const HudConfig *)userdata;
    char track_canvas[MAX_RUNNERS][TRACK_COLS + 1];
    const char *vb = vbar(cfg);
    char hp_bar[48];
    const char *phase_names[4] = { "EARLY-RACE", "MID-RACE", "LATE-RACE", "LAST SPURT" };
    int leader_idx = 0;
    int i, c;

    if (cfg == NULL || cfg->playback == PLAY_INSTANT) {
        return;
    }

    for (i = 0; i < n_runners; i++) {
        if (runners[i].dist_m > runners[leader_idx].dist_m) {
            leader_idx = i;
        }
    }

    /* Render 2D track canvas using pure 1-byte ASCII tokens so column alignment stays exact. */
    for (i = 0; i < n_runners; i++) {
        double frac = runners[i].dist_m / (double)course->distance_m;
        int col = (int)(frac * (double)(TRACK_COLS - 4));
        char tag = runners[i].cfg->card.name[0];
        if (col < 0) col = 0;
        if (col > TRACK_COLS - 4) col = TRACK_COLS - 4;
        for (c = 0; c < TRACK_COLS; c++) {
            track_canvas[i][c] = '.';
        }
        track_canvas[i][TRACK_COLS] = '\0';
        track_canvas[i][col] = '[';
        track_canvas[i][col + 1] = tag;
        track_canvas[i][col + 2] = ']';
        track_canvas[i][col + 3] = runners[i].in_spurt ? '>' : '-';
    }

    hud_apply_palette(cfg);
    if (keyframe_idx == 0 && cfg->palette != PAL_PLAIN) {
        printf("\033[2J\033[H");
    } else if (cfg->palette != PAL_PLAIN && cfg->playback == PLAY_ANIMATED) {
        printf("\033[H");
    }

    hud_print_box_line(cfg, 'T', 84);
    printf("  %s %-41.41s %4dm %-4s | SIM:%5.1fs | %-10.10s %s\n",
           vb, course->name, course->distance_m, surface_name(course->surface),
           sim_time, phase_names[runners[leader_idx].phase], vb);
    hud_print_box_line(cfg, 'M', 84);

    for (i = 0; i < n_runners; i++) {
        const char *flag = runners[i].finished ? "FIN" :
                           (runners[i].is_rushed ? "RSH" :
                           (runners[i].in_duel ? "DUL" :
                           (runners[i].in_spurt ? "SPT" : style_name(runners[i].cfg->style))));
        printf("  %s L%d %c |%s| %4.0fm %4.1fm/s %-5.5s  %s\n",
               vb, i + 1, runners[i].cfg->is_player ? '*' : ' ',
               track_canvas[i], runners[i].dist_m, runners[i].actual_spd, flag, vb);
    }

    hud_print_box_line(cfg, 'M', 84);
    build_hp_bar((runners[0].max_hp > 0.0) ? (runners[0].hp / runners[0].max_hp) * 100.0 : 0.0,
                 hp_bar, 10, cfg->ascii_mode || cfg->palette == PAL_PLAIN);
    printf("  %s YOU: %-16.16s | HP:[%s] %3.0f%% | MC Win:%5.1f%% Top3:%5.1f%%       %s\n",
           vb, runners[0].cfg->card.name, hp_bar,
           (runners[0].max_hp > 0.0) ? (runners[0].hp / runners[0].max_hp) * 100.0 : 0.0,
           forecast ? forecast->win_prob[0] : 0.0,
           forecast ? forecast->top3_prob[0] : 0.0, vb);
    printf("  %s LOG: %-73.73s %s\n", vb,
           (event_line != NULL && event_line[0] != '\0') ? event_line : "Nominal stride telemetry.", vb);
    hud_print_box_line(cfg, 'B', 84);
    hud_reset_color(cfg);
    fflush(stdout);

    if (cfg->playback == PLAY_ANIMATED) {
        uma_sleep_ms(140);
    } else if (cfg->playback == PLAY_STEP) {
        char tmp[16];
        printf("  [Step] Press Enter for next telemetry frame...");
        read_line(tmp, (int)sizeof(tmp));
    }
}

void hud_render_race_results(const HudConfig *cfg, const RaceResult *res,
                             const MonteCarloForecast *forecast) {
    const CourseSpec *course = &G1_COURSES[res->course_idx];
    const char *vb = vbar(cfg);
    double lead_time = res->display_times[res->order[0]];
    int i;

    hud_apply_palette(cfg);
    hud_print_box_line(cfg, 'T', 84);
    printf("  %s OFFICIAL PHOTO FINISH // %-33.33s (%dm %-4s, %-5s) %s\n",
           vb, course->name, course->distance_m, surface_name(course->surface),
           ground_name(res->ground), vb);
    hud_print_box_line(cfg, 'M', 84);
    printf("  %s %-78.78s %s\n", vb,
           "Pos | Runner                 | Style | DispTime | Margin  | EndHP | MC Win%", vb);
    for (i = 0; i < res->n_runners; i++) {
        int idx = res->order[i];
        char tbuf[16];
        char mbuf[16];
        char row[96];
        format_race_time(res->display_times[idx], tbuf, (int)sizeof(tbuf));
        format_margin(lead_time, res->display_times[idx], mbuf, (int)sizeof(mbuf));
        snprintf(row, sizeof(row), "%2d  | %c %-20.20s | %-5.5s |  %-7s | %-7s | %4.0f%% | %5.1f%%",
                 i + 1,
                 res->configs[idx].is_player ? '*' : ' ',
                 res->configs[idx].card.name,
                 style_name(res->configs[idx].style),
                 tbuf, mbuf, res->end_hp_pct[idx],
                 forecast ? forecast->win_prob[idx] : 0.0);
        printf("  %s %-78.78s %s\n", vb, row, vb);
    }
    hud_print_box_line(cfg, 'B', 84);
    hud_reset_color(cfg);
}

void hud_render_career_dashboard(const HudConfig *cfg, const CareerState *cs) {
    const char *vb = vbar(cfg);
    char en_bar[48];
    int f, s;

    build_hp_bar((double)cs->energy, en_bar, 10, cfg->ascii_mode || cfg->palette == PAL_PLAIN);
    hud_apply_palette(cfg);
    hud_print_box_line(cfg, 'T', 84);
    {
        char linebuf[96];
        snprintf(linebuf, sizeof(linebuf), "URA CAREER [%2d/%2d] | %-20.20s %-24.24s | G1:%2d",
                 cs->turn, cs->max_turns, cs->trainee.name, cs->trainee.title, cs->g1_wins);
        printf("  %s %-78.78s %s\n", vb, linebuf, vb);
        snprintf(linebuf, sizeof(linebuf), "SPD:%4d STA:%4d PWR:%4d GUT:%4d WIT:%4d | SP:%4d | MOOD: %-6s",
                 cs->stats.spd, cs->stats.sta, cs->stats.pwr, cs->stats.gut, cs->stats.wit,
                 cs->skill_pts, mood_name(cs->mood));
        printf("  %s %-78.78s %s\n", vb, linebuf, vb);
    }
    printf("  %s ENERGY:[%s] %3d/100%-12.12s                                        %s\n",
           vb, en_bar, cs->energy, cs->night_owl ? " [NIGHT OWL]" : "", vb);
    hud_print_box_line(cfg, 'M', 84);
    printf("  %s %-78.78s %s\n", vb, "2D SUPPORT MATRIX (Facility x 6 Support Cards)", vb);
    for (f = 0; f < 5; f++) {
        int card_cnt = 0;
        int rainbow = 0;
        char slots[48];
        int pos = 0;
        char row[96];
        slots[0] = '\0';
        for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
            if (cs->support_grid[f][s] > 0) {
                int is_rb = (cs->deck[s].specialty_stat == f && cs->deck[s].bond >= 80);
                card_cnt++;
                if (is_rb) rainbow = 1;
                pos += snprintf(slots + pos, sizeof(slots) - (size_t)pos, "%sC%d%s ",
                                is_rb ? "*" : "", s + 1, is_rb ? "*" : "");
            }
        }
        snprintf(row, sizeof(row), "[%d] %-3s Lv.%d (%d cards) %-9s | %-36.36s",
                 f + 1, stat_name(f), cs->facility_lv[f], card_cnt,
                 rainbow ? "[RAINBOW]" : "",
                 slots[0] ? slots : "(empty)");
        printf("  %s %-78.78s %s\n", vb, row, vb);
    }
    hud_print_box_line(cfg, 'B', 84);
    hud_reset_color(cfg);
}

/* Module implementation: src/telemetry.c */
int hof_save_to_file(const VeteranNode *head, const char *path) {
    FILE *fp = fopen(path, "w");
    const VeteranNode *p = head;
    if (fp == NULL) {
        return 0;
    }
    while (p != NULL) {
        fprintf(fp, "%d|%d|%s|%s|%d|%d|%d|%d|%d|%d|%s|%d|%d|%d|%d\n",
                p->uid, p->card_id, p->name, p->title,
                p->final_stats.spd, p->final_stats.sta, p->final_stats.pwr,
                p->final_stats.gut, p->final_stats.wit,
                p->rating, p->rank_grade,
                p->blue_spark_stat, p->blue_spark_stars,
                p->parent1_uid, p->parent2_uid);
        p = p->next;
    }
    fclose(fp);
    return 1;
}

int hof_load_from_file(VeteranNode **head, int *next_uid, const char *path) {
    FILE *fp = fopen(path, "r");
    char line[256];
    int count = 0;
    if (fp == NULL) {
        return 0;
    }
    hof_free(head);
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        VeteranNode v;
        int parsed;
        memset(&v, 0, sizeof(v));
        parsed = sscanf(line, "%d|%d|%47[^|]|%47[^|]|%d|%d|%d|%d|%d|%d|%3[^|]|%d|%d|%d|%d",
                        &v.uid, &v.card_id, v.name, v.title,
                        &v.final_stats.spd, &v.final_stats.sta, &v.final_stats.pwr,
                        &v.final_stats.gut, &v.final_stats.wit,
                        &v.rating, v.rank_grade,
                        &v.blue_spark_stat, &v.blue_spark_stars,
                        &v.parent1_uid, &v.parent2_uid);
        if (parsed == 15) {
            hof_append(head, &v);
            if (v.uid >= *next_uid) {
                *next_uid = v.uid + 1;
            }
            count++;
        }
    }
    fclose(fp);
    return count;
}

int telemetry_export_race_csv(const RaceResult *res, const char *csv_path) {
    FILE *fp;
    int i;
    if (res == NULL) {
        return 0;
    }
    fp = fopen(csv_path, "w");
    if (fp == NULL) {
        return 0;
    }
    fprintf(fp, "sim_time_sec,phase,distance_m,speed_ms,hp_pct,event_note\n");
    for (i = 0; i < res->sample_count; i++) {
        const RaceTickSample *s = &res->samples[i];
        fprintf(fp, "%.2f,%d,%.2f,%.2f,%.2f,\"%s\"\n",
                s->sim_time, s->phase, s->dist_m, s->speed, s->hp_pct, s->event_note);
    }
    fclose(fp);
    return 1;
}

int telemetry_export_report_txt(const RaceResult *res, const char *txt_path) {
    FILE *fp;
    const CourseSpec *course;
    double lead_time;
    int i;
    if (res == NULL) {
        return 0;
    }
    fp = fopen(txt_path, "w");
    if (fp == NULL) {
        return 0;
    }
    course = &G1_COURSES[res->course_idx];
    lead_time = res->display_times[res->order[0]];
    fprintf(fp, "UMABELLI FORENSIC RACE TELEMETRY\n");
    fprintf(fp, "Course: %s (%dm %s, %s)\n\n",
            course->name, course->distance_m, surface_name(course->surface), ground_name(res->ground));
    for (i = 0; i < res->n_runners; i++) {
        int idx = res->order[i];
        char tbuf[16];
        char mbuf[16];
        const char *rname = res->runner_names[idx][0] ? res->runner_names[idx] : res->configs[idx].card.name;
        format_race_time(res->display_times[idx], tbuf, (int)sizeof(tbuf));
        format_margin(lead_time, res->display_times[idx], mbuf, (int)sizeof(mbuf));
        fprintf(fp, "%d. %-22s | Style: %-5s | Time: %s | Margin: %-7s | EndHP: %.1f%%\n",
                i + 1, rname, style_name(res->configs[idx].style),
                tbuf, mbuf, res->end_hp_pct[idx]);
    }
    fprintf(fp, "\nKey Events:\n");
    for (i = 0; i < res->event_feed_count; i++) {
        fprintf(fp, "- %s\n", res->event_feed[i]);
    }
    fclose(fp);
    return 1;
}

/* Module implementation: src/career.c */
/* Exact URA Finale Lv1..Lv5 base training values: [Spd, Sta, Pwr, Gut, Wit, SP, Energy]. */
static const int URA_TRAIN_TABLE[5][5][7] = {
    /* Speed */
    { {11,0,6,0,0,4,-21}, {12,0,6,0,0,4,-22}, {13,0,6,0,0,4,-23}, {14,0,7,0,0,4,-25}, {15,0,8,0,0,4,-27} },
    /* Stamina */
    { {0,10,0,6,0,4,-19}, {0,11,0,6,0,4,-20}, {0,12,0,6,0,4,-21}, {0,13,0,7,0,4,-23}, {0,14,0,8,0,4,-25} },
    /* Power */
    { {0,6,9,0,0,4,-20}, {0,6,10,0,0,4,-21}, {0,6,11,0,0,4,-22}, {0,7,12,0,0,4,-24}, {0,8,13,0,0,4,-26} },
    /* Guts */
    { {5,0,5,8,0,4,-22}, {5,0,5,9,0,4,-23}, {5,0,5,10,0,4,-24}, {5,0,5,12,0,4,-26}, {6,0,5,13,0,4,-28} },
    /* Wit */
    { {2,0,0,0,10,5,5}, {2,0,0,0,11,5,5}, {3,0,0,0,12,5,5}, {3,0,0,0,13,5,5}, {4,0,0,0,14,5,5} }
};

static int pick_uma_quick_or_browse(const AppContext *app, UmaCard *out_card) {
    int mode;
    printf("\n  Select Trainee:\n");
    printf("  [1] Browse / Search All %d Global Cards\n", ROSTER_COUNT);
    printf("  [2] Quick Icons (Oguri Cap / Gold Ship / Tokai Teio / Silence Suzuka / Mr. C.B.)\n");
    printf("  [0] Cancel\n");
    mode = read_int_range("  Choice: ", 0, 2);
    if (mode == 0) {
        return 0;
    }
    if (mode == 1) {
        return roster_browse_and_pick(&app->custom_uma, app->has_custom_uma, out_card);
    }
    {
        static const int iconic_ids[5] = { 100601, 100701, 100301, 100201, 105701 };
        int i, pick;
        printf("\n");
        for (i = 0; i < 5; i++) {
            const UmaCard *u = roster_find_by_id(iconic_ids[i]);
            printf("  [%d] %-18s %-20s (Unique: %s)\n",
                   i + 1, u->name, u->title, u->unique.name);
        }
        pick = read_int_range("  Pick # (1..5): ", 1, 5);
        *out_card = *roster_find_by_id(iconic_ids[pick - 1]);
        return 1;
    }
}

static int pick_g1_course(void) {
    int i;
    printf("\n  === SELECT G1 COURSE ===\n");
    for (i = 0; i < COURSE_COUNT; i++) {
        printf("  %2d. %-34s | %4dm %-4s\n",
               i + 1, G1_COURSES[i].name, G1_COURSES[i].distance_m,
               surface_name(G1_COURSES[i].surface));
    }
    return read_int_range("  Course # (1..14): ", 1, COURSE_COUNT) - 1;
}

static void build_npc_rivals(RacerConfig *field, int n_runners, const CourseSpec *course,
                             int avg_stat_tier, int is_career_mode) {
    int used_ids[MAX_RUNNERS];
    int i, j;
    DistanceType dtype = course_distance_type(course->distance_m);

    used_ids[0] = field[0].card.id;
    for (i = 1; i < n_runners; i++) {
        int idx = -1;
        int tries;
        for (tries = 0; tries < 200; tries++) {
            int cand = uma_rand_int(0, ROSTER_COUNT - 1);
            int dup = 0;
            const UmaCard *u = &GLOBAL_ROSTER[cand];
            char sa = (course->surface == SURF_TURF) ? u->apt.turf : u->apt.dirt;
            char da = roster_distance_aptitude(u, dtype);
            for (j = 0; j < i; j++) {
                if (used_ids[j] == u->id) {
                    dup = 1;
                    break;
                }
            }
            if (!dup && aptitude_rank_value(sa) >= 5 && aptitude_rank_value(da) >= 4) {
                idx = cand;
                break;
            }
        }
        if (idx < 0) {
            idx = (i * 11) % ROSTER_COUNT;
        }
        used_ids[i] = GLOBAL_ROSTER[idx].id;
        field[i].card = GLOBAL_ROSTER[idx];
        field[i].style = roster_best_style(&field[i].card);
        field[i].mood = (MoodLevel)uma_rand_int(MOOD_NORMAL, MOOD_GOOD);
        field[i].unique_level = is_career_mode ? 3 : 4;
        field[i].is_player = 0;
        field[i].stats.spd = avg_stat_tier + uma_rand_int(-45, 35);
        field[i].stats.sta = (int)((double)course->distance_m * 0.28) + avg_stat_tier / 4 + uma_rand_int(-35, 50);
        field[i].stats.pwr = avg_stat_tier - 50 + uma_rand_int(-45, 35);
        field[i].stats.gut = avg_stat_tier / 2 + uma_rand_int(-30, 45);
        field[i].stats.wit = avg_stat_tier / 2 + uma_rand_int(-30, 50);
        field[i].skill_count = 2;
        field[i].skills[0] = BUYABLE_SKILLS[0];
        field[i].skills[1] = BUYABLE_SKILLS[4];
    }
}

void run_exhibition_race_wizard(AppContext *app) {
    UmaCard picked;
    RacerConfig field[MAX_RUNNERS];
    MonteCarloForecast mc;
    RaceResult res;
    int course_idx;
    int ground;
    int style_in;
    int mood_in;
    int tier;
    int i;

    if (!pick_uma_quick_or_browse(app, &picked)) {
        return;
    }
    course_idx = pick_g1_course();
    ground = read_int_range("  Ground (0=Firm, 1=Good, 2=Soft, 3=Heavy): ", 0, 3);
    style_in = read_int_range("  Running Style (0=Front, 1=Pace, 2=Late, 3=End, 4=Runaway): ", 0, 4);
    mood_in = read_int_range("  Mood (0=Awful, 1=Bad, 2=Normal, 3=Good, 4=Great): ", 0, 4);
    tier = read_int_range("  Stat Preset (1=Mid Career ~650, 2=URA Finalist ~950, 3=Ace ~1250): ", 1, 3);

    memset(field, 0, sizeof(field));
    field[0].card = picked;
    field[0].style = (RunningStyle)style_in;
    field[0].mood = (MoodLevel)mood_in;
    field[0].unique_level = 4;
    field[0].is_player = 1;
    {
        int base_v = (tier == 1) ? 650 : (tier == 2 ? 950 : 1250);
        field[0].stats.spd = base_v + picked.base.spd - 85;
        field[0].stats.sta = (int)((double)G1_COURSES[course_idx].distance_m * 0.30) + base_v / 4;
        field[0].stats.pwr = base_v - 40 + picked.base.pwr - 85;
        field[0].stats.gut = base_v / 2 + 60;
        field[0].stats.wit = base_v / 2 + 120;
        field[0].skill_count = 3;
        field[0].skills[0] = BUYABLE_SKILLS[0];
        field[0].skills[1] = BUYABLE_SKILLS[3];
        field[0].skills[2] = BUYABLE_SKILLS[6];
        build_npc_rivals(field, MAX_RUNNERS, &G1_COURSES[course_idx], base_v, 0);
    }

    printf("\n  Running Monte Carlo telemetry forecast (N=200 simulations)...\n");
    run_monte_carlo_forecast(field, MAX_RUNNERS, course_idx, (GroundCondition)ground, 0, 200, &mc);

    printf("  Pre-Race Forecast:\n");
    for (i = 0; i < MAX_RUNNERS; i++) {
        char tbuf[16];
        format_race_time(mc.avg_finish_time[i], tbuf, (int)sizeof(tbuf));
        printf("    L%d %c %-20.20s | Win: %5.1f%% | Top-3: %5.1f%% | Est: %s\n",
               i + 1, field[i].is_player ? '*' : ' ', field[i].card.name,
               mc.win_prob[i], mc.top3_prob[i], tbuf);
    }
    press_enter_to_continue();

    simulate_race(field, MAX_RUNNERS, course_idx, (GroundCondition)ground, 0, &mc,
                  hud_render_race_frame, &app->hud, &res);
    hud_render_race_results(&app->hud, &res, &mc);
    app->last_race = res;
    app->has_last_race = 1;
    press_enter_to_continue();
}

static void randomize_support_matrix(CareerState *cs) {
    int f, s;
    for (f = 0; f < 5; f++) {
        for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
            cs->support_grid[f][s] = 0;
        }
    }
    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        int roll = uma_rand_int(0, 99);
        int target_fac;
        if (roll < 42) {
            target_fac = cs->deck[s].specialty_stat;
        } else {
            target_fac = uma_rand_int(0, 4);
        }
        cs->support_grid[target_fac][s] = 1;
    }
}

static int calc_failure_rate(const CareerState *cs, int fac_idx) {
    int en = cs->energy;
    int base_fail = 0;
    if (fac_idx == 4) {
        base_fail = (en < 25) ? (25 - en) / 2 : 0;
    } else if (en < 50) {
        base_fail = ((50 - en) * (50 - en)) / 28;
        if (base_fail > 95) base_fail = 95;
    }
    return base_fail;
}

static double training_mood_mult(MoodLevel m) {
    switch (m) {
        case MOOD_AWFUL:  return -0.20;
        case MOOD_BAD:    return -0.10;
        case MOOD_NORMAL: return  0.00;
        case MOOD_GOOD:   return  0.10;
        case MOOD_GREAT:  return  0.20;
        default:          return  0.00;
    }
}

static int is_summer_camp_turn(const CareerState *cs) {
    if (cs->max_turns == CAREER_QUICK_TURNS) {
        return (cs->turn == 8 || cs->turn == 14);
    }
    return (cs->turn >= 37 && cs->turn <= 40) || (cs->turn >= 61 && cs->turn <= 64);
}

static void push_career_snapshot(const AppContext *app, CareerState *cs, const char *desc) {
    TurnSnapshotNode snap;
    const SkillNode *sn = cs->skills_head;
    int i;
    memset(&snap, 0, sizeof(snap));
    snap.turn = cs->turn;
    snap.stats = cs->stats;
    snap.energy = cs->energy;
    snap.mood = (int)cs->mood;
    snap.skill_pts = cs->skill_pts;
    snap.night_owl = cs->night_owl;
    snap.g1_wins = cs->g1_wins;
    snap.insp1_done = cs->insp1_done;
    snap.insp2_done = cs->insp2_done;
    snap.last_rolled_turn = cs->last_rolled_turn;
    snap.cal_cur_ref = app->cal_cur;
    for (i = 0; i < 5; i++) {
        snap.facility_lv[i] = cs->facility_lv[i];
        snap.facility_cnt[i] = cs->facility_cnt[i];
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        snap.support_bonds[i] = cs->deck[i].bond;
    }
    while (sn != NULL && snap.equipped_skill_count < MAX_EQUIPPED_SKILLS) {
        snap.equipped_skill_ids[snap.equipped_skill_count++] = sn->skill.id;
        sn = sn->next;
    }
    strncpy(snap.action_desc, desc, sizeof(snap.action_desc) - 1);
    history_push(&cs->hist_head, &cs->hist_cur, &snap);
}

static void restore_from_snapshot(AppContext *app, CareerState *cs, const TurnSnapshotNode *snap) {
    int i;
    cs->turn = snap->turn;
    cs->stats = snap->stats;
    cs->energy = snap->energy;
    cs->mood = (MoodLevel)snap->mood;
    cs->skill_pts = snap->skill_pts;
    cs->night_owl = snap->night_owl;
    cs->g1_wins = snap->g1_wins;
    cs->insp1_done = snap->insp1_done;
    cs->insp2_done = snap->insp2_done;
    cs->last_rolled_turn = snap->last_rolled_turn;
    if (snap->cal_cur_ref != NULL) {
        app->cal_cur = snap->cal_cur_ref;
    }
    for (i = 0; i < 5; i++) {
        cs->facility_lv[i] = snap->facility_lv[i];
        cs->facility_cnt[i] = snap->facility_cnt[i];
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        cs->deck[i].bond = snap->support_bonds[i];
    }
    skill_deck_free(&cs->skills_head, &cs->skills_tail);
    for (i = 0; i < snap->equipped_skill_count; i++) {
        const BuyableSkill *sk = find_buyable_skill_by_id(snap->equipped_skill_ids[i]);
        if (sk != NULL) {
            skill_deck_insert(&cs->skills_head, &cs->skills_tail, sk);
        }
    }
}

static void execute_training(const AppContext *app, CareerState *cs, int fac_idx) {
    int summer = is_summer_camp_turn(cs);
    int lv = summer ? 5 : cs->facility_lv[fac_idx];
    int fail_pct = calc_failure_rate(cs, fac_idx);
    int s;
    int num_cards = 0;
    double prod_friend = 1.0;
    double mode_scale = (cs->max_turns == CAREER_QUICK_TURNS) ? 2.8 : 1.0;
    double m_mult = training_mood_mult(cs->mood);
    int growth_arr[5];
    int *stat_ptrs[5];
    char note[96];

    stat_ptrs[0] = &cs->stats.spd;
    stat_ptrs[1] = &cs->stats.sta;
    stat_ptrs[2] = &cs->stats.pwr;
    stat_ptrs[3] = &cs->stats.gut;
    stat_ptrs[4] = &cs->stats.wit;

    if (uma_rand_int(1, 100) <= fail_pct) {
        *stat_ptrs[fac_idx] = (*stat_ptrs[fac_idx] > 10) ? *stat_ptrs[fac_idx] - 10 : 1;
        if (cs->mood > MOOD_AWFUL) {
            cs->mood = (MoodLevel)(cs->mood - 1);
        }
        printf("  [!] Training FAILED (%d%% risk)! -10 %s, Mood down.\n",
               fail_pct, stat_name(fac_idx));
        cs->turn++;
        snprintf(note, sizeof(note), "Train %s FAILED", stat_name(fac_idx));
        push_career_snapshot(app, cs, note);
        return;
    }

    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        if (cs->support_grid[fac_idx][s]) {
            num_cards++;
            if (cs->deck[s].specialty_stat == fac_idx && cs->deck[s].bond >= 80) {
                prod_friend *= cs->deck[s].friend_bonus;
            }
            cs->deck[s].bond += 7;
            if (cs->deck[s].bond > 100) cs->deck[s].bond = 100;
        }
    }

    growth_arr[0] = cs->trainee.growth.spd;
    growth_arr[1] = cs->trainee.growth.sta;
    growth_arr[2] = cs->trainee.growth.pwr;
    growth_arr[3] = cs->trainee.growth.gut;
    growth_arr[4] = cs->trainee.growth.wit;

    for (s = 0; s < 5; s++) {
        int base_g = URA_TRAIN_TABLE[fac_idx][lv - 1][s];
        if (base_g > 0) {
            double gain = (double)(base_g + num_cards) * (1.0 + m_mult * 1.15) *
                          prod_friend * (1.0 + 0.05 * (double)num_cards) *
                          (1.0 + (double)growth_arr[s] / 100.0) * mode_scale;
            int igain = (int)gain;
            if (igain > 120) igain = 120;
            *stat_ptrs[s] += igain;
            if (*stat_ptrs[s] > STAT_HARD_CAP) *stat_ptrs[s] = STAT_HARD_CAP;
        }
    }

    cs->skill_pts += (int)((double)URA_TRAIN_TABLE[fac_idx][lv - 1][5] * mode_scale);
    cs->energy += URA_TRAIN_TABLE[fac_idx][lv - 1][6];
    if (cs->energy < 0) cs->energy = 0;
    if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;

    if (!summer) {
        cs->facility_cnt[fac_idx]++;
        if (cs->facility_cnt[fac_idx] >= 4 && cs->facility_lv[fac_idx] < 5) {
            cs->facility_lv[fac_idx]++;
            cs->facility_cnt[fac_idx] = 0;
        }
    }

    printf("  Trained %s (Lv.%d%s, %d cards%s) -> EN:%d/100\n",
           stat_name(fac_idx), lv, summer ? " Summer" : "", num_cards,
           prod_friend > 1.01 ? " RAINBOW!" : "", cs->energy);
    cs->turn++;
    snprintf(note, sizeof(note), "Trained %s (%d cards)", stat_name(fac_idx), num_cards);
    push_career_snapshot(app, cs, note);
}

static void execute_rest(const AppContext *app, CareerState *cs) {
    int roll;
    char note[96];
    if (is_summer_camp_turn(cs)) {
        cs->energy += 40;
        if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;
        if (cs->mood < MOOD_GREAT) cs->mood = (MoodLevel)(cs->mood + 1);
        cs->night_owl = 0;
        printf("  Summer Camp Rest & Recreation: +40 Energy, Mood up!\n");
        cs->turn++;
        push_career_snapshot(app, cs, "Summer Camp Rest (+40 EN)");
        return;
    }

    /* Exact URA Rest probabilities: 25% +70, 62.5% +50, 10% +30, 2.5% +30 + Night Owl */
    roll = uma_rand_int(1, 1000);
    if (roll <= 250) {
        cs->energy += 70;
        snprintf(note, sizeof(note), "Rest: Well-Rested (+70 EN)");
    } else if (roll <= 875) {
        cs->energy += 50;
        snprintf(note, sizeof(note), "Rest: Normal (+50 EN)");
    } else if (roll <= 975) {
        cs->energy += 30;
        snprintf(note, sizeof(note), "Rest: Light Sleep (+30 EN)");
    } else {
        cs->energy += 30;
        cs->night_owl = 1;
        snprintf(note, sizeof(note), "Rest: Sleep Deprived (+30 EN, Night Owl)");
    }
    if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;
    printf("  %s\n", note);
    cs->turn++;
    push_career_snapshot(app, cs, note);
}

static void execute_recreation(const AppContext *app, CareerState *cs) {
    cs->energy += 20;
    if (cs->energy > MAX_ENERGY) cs->energy = MAX_ENERGY;
    if (cs->mood < MOOD_GREAT) cs->mood = (MoodLevel)(cs->mood + 1);
    if (cs->night_owl) {
        cs->night_owl = 0;
        printf("  Recreation cured Night Owl! Mood -> %s, EN -> %d\n",
               mood_name(cs->mood), cs->energy);
    } else {
        printf("  Recreation: Mood -> %s, EN -> %d\n", mood_name(cs->mood), cs->energy);
    }
    cs->turn++;
    push_career_snapshot(app, cs, "Recreation (Mood/EN boost)");
}

static void manage_skill_shop(const AppContext *app, CareerState *cs) {
    int choice;
    do {
        int i;
        printf("\n  === SKILL SHOP & EQUIPPED DECK (SP: %d) ===\n", cs->skill_pts);
        printf("  [1] Buy & Equip Skill (Insert DLL)\n");
        printf("  [2] View Equipped Skills (Forward)\n");
        printf("  [3] View Equipped Skills (Reverse)\n");
        printf("  [4] Search Equipped Skill\n");
        printf("  [5] Remove Equipped Skill (Delete DLL + SP Refund)\n");
        printf("  [0] Back to Training\n");
        choice = read_int_range("  Choice: ", 0, 5);
        if (choice == 1) {
            int pick, res;
            for (i = 0; i < BUYABLE_SKILL_COUNT; i++) {
                printf("  %2d. %-24s | %s | %3d SP\n",
                       i + 1, BUYABLE_SKILLS[i].name,
                       BUYABLE_SKILLS[i].is_gold ? "GOLD " : (BUYABLE_SKILLS[i].is_green ? "GREEN" : "WHITE"),
                       BUYABLE_SKILLS[i].cost_sp);
            }
            pick = read_int_range("  Skill # (0 to cancel): ", 0, BUYABLE_SKILL_COUNT);
            if (pick > 0) {
                const BuyableSkill *sk = &BUYABLE_SKILLS[pick - 1];
                if (cs->skill_pts < sk->cost_sp) {
                    printf("  [!] Not enough SP (%d < %d).\n", cs->skill_pts, sk->cost_sp);
                } else {
                    res = skill_deck_insert(&cs->skills_head, &cs->skills_tail, sk);
                    if (res == 1) {
                        char note[96];
                        cs->skill_pts -= sk->cost_sp;
                        printf("  Learned '%s'!\n", sk->name);
                        snprintf(note, sizeof(note), "Learned skill: %s", sk->name);
                        push_career_snapshot(app, cs, note);
                    } else if (res == 0) {
                        printf("  [!] Already learned.\n");
                    } else {
                        printf("  [!] Skill deck full (max %d).\n", MAX_EQUIPPED_SKILLS);
                    }
                }
            }
        } else if (choice == 2) {
            skill_deck_display(cs->skills_head, cs->skills_tail, 0);
        } else if (choice == 3) {
            skill_deck_display(cs->skills_head, cs->skills_tail, 1);
        } else if (choice == 4) {
            char q[48];
            SkillNode *found;
            read_nonempty_string("  Search skill name: ", q, (int)sizeof(q));
            found = skill_deck_search(cs->skills_head, q);
            printf("  %s\n", found ? found->skill.name : "Not found in equipped deck.");
        } else if (choice == 5) {
            char q[48];
            int refund = 0;
            read_nonempty_string("  Remove skill name: ", q, (int)sizeof(q));
            if (skill_deck_delete_by_name(&cs->skills_head, &cs->skills_tail, q, &refund)) {
                char note[96];
                cs->skill_pts += refund;
                printf("  Removed (+%d SP refunded).\n", refund);
                snprintf(note, sizeof(note), "Removed skill (+%d SP)", refund);
                push_career_snapshot(app, cs, note);
            } else {
                printf("  Not found.\n");
            }
        }
    } while (choice != 0);
}

static GroundCondition roll_career_ground(void) {
    int r = uma_rand_int(1, 100);
    if (r <= 70) return GROUND_FIRM;
    if (r <= 85) return GROUND_GOOD;
    if (r <= 95) return GROUND_SOFT;
    return GROUND_HEAVY;
}

static void run_career_g1_race(AppContext *app, CareerState *cs) {
    int course_idx = (app->cal_cur != NULL) ? app->cal_cur->course_idx : 9;
    const CourseSpec *course = &G1_COURSES[course_idx];
    GroundCondition ground = roll_career_ground();
    RacerConfig field[MAX_RUNNERS];
    MonteCarloForecast mc;
    RaceResult res;
    SkillNode *sn = cs->skills_head;
    int pos = 1;
    int i;

    memset(field, 0, sizeof(field));
    field[0].card = cs->trainee;
    field[0].stats = cs->stats;
    field[0].style = cs->style;
    field[0].mood = cs->mood;
    field[0].unique_level = (cs->turn > cs->max_turns / 2) ? 4 : 2;
    field[0].is_player = 1;
    while (sn != NULL && field[0].skill_count < MAX_EQUIPPED_SKILLS) {
        field[0].skills[field[0].skill_count++] = sn->skill;
        sn = sn->next;
    }

    {
        int rival_tier = (cs->stats.spd + cs->stats.pwr) / 2;
        if (rival_tier < 280) rival_tier = 280;
        build_npc_rivals(field, MAX_RUNNERS, course, rival_tier, 1);
    }

    printf("\n  Entering G1: %s (%dm %s, %s)\n",
           course->name, course->distance_m, surface_name(course->surface), ground_name(ground));
    run_monte_carlo_forecast(field, MAX_RUNNERS, course_idx, ground, 1, 200, &mc);
    printf("  Monte Carlo Win Prob: %.1f%% | Top-3: %.1f%%\n", mc.win_prob[0], mc.top3_prob[0]);
    press_enter_to_continue();

    simulate_race(field, MAX_RUNNERS, course_idx, ground, 1, &mc,
                  hud_render_race_frame, &app->hud, &res);
    hud_render_race_results(&app->hud, &res, &mc);
    app->last_race = res;
    app->has_last_race = 1;

    for (i = 0; i < MAX_RUNNERS; i++) {
        if (res.order[i] == 0) {
            pos = i + 1;
            break;
        }
    }
    if (pos == 1) {
        cs->g1_wins++;
        cs->stats.spd += 12;
        cs->stats.sta += 12;
        cs->skill_pts += 75;
        printf("  1st Place G1 Victory! +12 SPD/STA, +75 SP\n");
    } else if (pos <= 3) {
        cs->skill_pts += 45;
        printf("  Podium Finish (#%d)! +45 SP\n", pos);
    } else {
        cs->skill_pts += 25;
        printf("  Placed #%d. +25 SP\n", pos);
    }

    calendar_advance(&app->cal_cur);
    cs->turn++;
    push_career_snapshot(app, cs, "G1 Race Completed");
}

static void retire_and_archive_uma(AppContext *app, CareerState *cs) {
    VeteranNode v;
    int stars;
    int sk_cnt = skill_deck_count(cs->skills_head);

    memset(&v, 0, sizeof(v));
    v.uid = app->next_uid++;
    v.card_id = cs->trainee.id;
    strncpy(v.name, cs->trainee.name, sizeof(v.name) - 1);
    strncpy(v.title, cs->trainee.title, sizeof(v.title) - 1);
    v.final_stats = cs->stats;
    v.rating = calc_uma_rating(&cs->stats, sk_cnt, 4);
    format_rank_grade(v.rating, v.rank_grade, (int)sizeof(v.rank_grade));
    v.parent1_uid = cs->parent1_uid;
    v.parent2_uid = cs->parent2_uid;

    /* Blue spark: uniform 1/5 stat roll with star odds based on stat threshold. */
    v.blue_spark_stat = uma_rand_int(0, 4);
    {
        int svals[5] = { cs->stats.spd, cs->stats.sta, cs->stats.pwr, cs->stats.gut, cs->stats.wit };
        int val = svals[v.blue_spark_stat];
        int r = uma_rand_int(1, 100);
        if (val >= 1100) {
            stars = (r <= 10) ? 3 : (r <= 80 ? 2 : 1);
        } else if (val >= 600) {
            stars = (r <= 5) ? 3 : (r <= 50 ? 2 : 1);
        } else {
            stars = (r <= 10) ? 2 : 1;
        }
    }
    v.blue_spark_stars = stars;

    hof_insert(&app->hof_head, &v);
    app->hof_head = merge_sort_veterans_recursive(app->hof_head);
    hof_save_to_file(app->hof_head, "umabelli_hof.txt");

    printf("\n  === CAREER COMPLETE: %s %s ===\n", v.name, v.title);
    printf("  Final Rating: %d (Rank %s) | G1 Wins: %d\n", v.rating, v.rank_grade, cs->g1_wins);
    printf("  Rolled Blue Spark: %s %d* -> Archived to Hall of Fame [UID %d]!\n",
           stat_name(v.blue_spark_stat), v.blue_spark_stars, v.uid);
    press_enter_to_continue();
}

void run_ura_career_session(AppContext *app) {
    CareerState cs;
    UmaCard picked;
    StatBlock spark_bonus;
    int mode_pick, p1, p2, insp1_turn, insp2_turn;
    int i;

    if (!pick_uma_quick_or_browse(app, &picked)) {
        return;
    }

    memset(&cs, 0, sizeof(cs));
    cs.trainee = picked;
    cs.stats = picked.base;
    cs.energy = MAX_ENERGY;
    cs.mood = MOOD_NORMAL;
    cs.skill_pts = 120;
    cs.turn = 1;
    cs.last_rolled_turn = 0;
    cs.is_career_mode = 1;
    for (i = 0; i < 5; i++) {
        cs.facility_lv[i] = 1;
        cs.facility_cnt[i] = 0;
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        cs.deck[i] = PRESET_SUPPORTS[i];
    }

    mode_pick = read_int_range("  Career Mode (1=Quick 18-Turn Demo, 2=Full 78-Turn URA Finale): ", 1, 2);
    cs.max_turns = (mode_pick == 1) ? CAREER_QUICK_TURNS : CAREER_FULL_TURNS;
    cs.style = (RunningStyle)read_int_range("  Running Style (0=Front, 1=Pace, 2=Late, 3=End): ", 0, 3);

    hof_display(app->hof_head);
    p1 = read_int_range("  Select Legacy Parent 1 UID (0 for none): ", 0, 9999);
    p2 = read_int_range("  Select Legacy Parent 2 UID (0 for none): ", 0, 9999);
    cs.parent1_uid = p1;
    cs.parent2_uid = p2;

    memset(&spark_bonus, 0, sizeof(spark_bonus));
    calc_pedigree_spark_recursive(app->hof_head, p1, 0, &spark_bonus);
    calc_pedigree_spark_recursive(app->hof_head, p2, 0, &spark_bonus);
    cs.stats.spd += spark_bonus.spd;
    cs.stats.sta += spark_bonus.sta;
    cs.stats.pwr += spark_bonus.pwr;
    cs.stats.gut += spark_bonus.gut;
    cs.stats.wit += spark_bonus.wit;
    printf("  Initial Legacy Spark Inheritance Applied: +%d SPD +%d STA +%d PWR +%d GUT +%d WIT\n",
           spark_bonus.spd, spark_bonus.sta, spark_bonus.pwr, spark_bonus.gut, spark_bonus.wit);

    push_career_snapshot(app, &cs, "Career Start (Legacy Applied)");
    insp1_turn = (cs.max_turns == CAREER_QUICK_TURNS) ? 6 : 31;
    insp2_turn = (cs.max_turns == CAREER_QUICK_TURNS) ? 12 : 55;

    while (cs.turn <= cs.max_turns) {
        int action;

        /* Gate per-turn RNG and Inspiration so submenu visits never re-roll or farm bonuses. */
        if (cs.turn != cs.last_rolled_turn) {
            cs.last_rolled_turn = cs.turn;
            randomize_support_matrix(&cs);
            if (cs.night_owl && uma_rand_int(1, 100) <= 25 && cs.mood > MOOD_AWFUL) {
                cs.mood = (MoodLevel)(cs.mood - 1);
                printf("  [!] Night Owl penalty: Mood dropped to %s.\n", mood_name(cs.mood));
            }
        }

        if ((cs.turn == insp1_turn && !cs.insp1_done) || (cs.turn == insp2_turn && !cs.insp2_done)) {
            StatBlock april_bonus = { 0, 0, 0, 0, 0 };
            if (cs.turn == insp1_turn) cs.insp1_done = 1;
            else cs.insp2_done = 1;
            calc_pedigree_spark_recursive(app->hof_head, cs.parent1_uid, 0, &april_bonus);
            calc_pedigree_spark_recursive(app->hof_head, cs.parent2_uid, 0, &april_bonus);
            cs.stats.spd += april_bonus.spd / 2;
            cs.stats.sta += april_bonus.sta / 2;
            cs.stats.pwr += april_bonus.pwr / 2;
            cs.stats.gut += april_bonus.gut / 2;
            cs.stats.wit += april_bonus.wit / 2;
            cs.skill_pts += 45;
            printf("\n  *** APRIL INSPIRATION EVENT! Recursive 3-Gen Sparks Triggered! ***\n");
            push_career_snapshot(app, &cs, "April Inspiration Event");
        }

        hud_render_career_dashboard(&app->hud, &cs);
        printf("  [1] Train Speed (%d%% fail)  [2] Train Stamina (%d%%)  [3] Train Power (%d%%)\n",
               calc_failure_rate(&cs, 0), calc_failure_rate(&cs, 1), calc_failure_rate(&cs, 2));
        printf("  [4] Train Guts  (%d%% fail)  [5] Train Wit     (%d%%)\n",
               calc_failure_rate(&cs, 3), calc_failure_rate(&cs, 4));
        printf("  [6] Rest   [7] Recreation   [8] Skill Shop (DLL)   [9] Enter G1 Race\n");
        printf("  [10] Undo Turn (DLL)   [11] Redo Turn (DLL)   [12] View/Search History   [0] Retire/Exit\n");
        action = read_int_range("  Action: ", 0, 12);

        if (action >= 1 && action <= 5) {
            execute_training(app, &cs, action - 1);
        } else if (action == 6) {
            execute_rest(app, &cs);
        } else if (action == 7) {
            execute_recreation(app, &cs);
        } else if (action == 8) {
            manage_skill_shop(app, &cs);
        } else if (action == 9) {
            run_career_g1_race(app, &cs);
        } else if (action == 10) {
            if (history_undo(&cs.hist_cur)) {
                restore_from_snapshot(app, &cs, cs.hist_cur);
                printf("  Undone back to Turn %d (%s).\n", cs.turn, cs.hist_cur->action_desc);
            } else {
                printf("  [!] Already at earliest turn.\n");
            }
        } else if (action == 11) {
            if (history_redo(&cs.hist_cur)) {
                restore_from_snapshot(app, &cs, cs.hist_cur);
                printf("  Redone forward to Turn %d (%s).\n", cs.turn, cs.hist_cur->action_desc);
            } else {
                printf("  [!] No forward turn to redo.\n");
            }
        } else if (action == 12) {
            int hchoice = read_int_range("  [1] Display Full Timeline  [2] Search Specific Turn: ", 1, 2);
            if (hchoice == 1) {
                history_display(cs.hist_head, cs.hist_cur);
            } else {
                int qt = read_int_range("  Turn number to find: ", 1, cs.max_turns + 1);
                TurnSnapshotNode *found = history_search_turn(cs.hist_head, qt);
                if (found != NULL) {
                    printf("  Found Turn %d: SPD:%d STA:%d PWR:%d GUT:%d WIT:%d | %s\n",
                           found->turn, found->stats.spd, found->stats.sta, found->stats.pwr,
                           found->stats.gut, found->stats.wit, found->action_desc);
                } else {
                    printf("  [!] Turn %d not found in timeline.\n", qt);
                }
            }
            press_enter_to_continue();
        } else if (action == 0) {
            int confirm = read_int_range("  Archive to Hall of Fame before quitting? (1=Yes, 0=Abandon): ", 0, 1);
            if (confirm == 1) {
                retire_and_archive_uma(app, &cs);
            }
            break;
        }
    }

    if (cs.turn > cs.max_turns) {
        printf("\n  === URA FINALE CHAMPIONSHIP RACE ===\n");
        run_career_g1_race(app, &cs);
        retire_and_archive_uma(app, &cs);
    }

    skill_deck_free(&cs.skills_head, &cs.skills_tail);
    history_free(&cs.hist_head, &cs.hist_cur);
}

/* Module implementation: src/main.c */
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
