#ifndef UMABELLI_TYPES_H
#define UMABELLI_TYPES_H

#define ROSTER_COUNT 118
#define COURSE_COUNT 14
#define BUYABLE_SKILL_COUNT 24
#define SUPPORT_CARD_COUNT 6
#define SUPPORT_CATALOG_COUNT 22
#define SUPPORT_MAX_LB 4
#define SUPPORT_MAX_HINTS 3
#define SUPPORT_MAX_PER_FAC 5
#define SUPPORT_MAX_HINT_LV 5
#define FRIEND_MAX_DATES 5
#define SCENARIO_COUNT 3
#define GM_TABLET_SLOTS 8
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

typedef enum {
    SUP_RARITY_R = 0,
    SUP_RARITY_SR = 1,
    SUP_RARITY_SSR = 2
} SupportRarity;

typedef enum {
    SUP_TYPE_SPD = 0,
    SUP_TYPE_STA = 1,
    SUP_TYPE_PWR = 2,
    SUP_TYPE_GUT = 3,
    SUP_TYPE_WIT = 4,
    SUP_TYPE_FRIEND = 5,
    SUP_TYPE_GROUP = 6
} SupportType;

typedef enum {
    SUP_UNIQ_NONE = 0,
    SUP_UNIQ_STATIC = 1,
    SUP_UNIQ_RAMONU = 2,
    SUP_UNIQ_LIGHT_HELLO = 3,
    SUP_UNIQ_PROGENITORS = 4
} SupportUniqueKind;

typedef enum {
    SCEN_URA = 0,
    SCEN_UNITY_CUP = 1,
    SCEN_GRANDMASTERS = 2
} ScenarioId;

typedef enum {
    GM_NONE = -1,
    GM_DARLEY = 0,
    GM_GODOLPHIN = 1,
    GM_BYERLEY = 2
} GoddessColor;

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

/* Const catalog specification at MLB (R: Lv40, SR: Lv45, SSR: Lv50). */
typedef struct {
    int id;
    int char_id;
    const char *name;
    const char *title;
    SupportRarity rarity;
    SupportType type;
    int friend_bonus;
    int train_eff;
    int mood_eff;
    int spec_prio;
    int stat_bonus[5];
    int sp_bonus;
    int init_stat[5];
    int init_bond;
    int race_bonus;
    int fan_bonus;
    int hint_lv;
    int hint_freq;
    int wit_friend_rec;
    int event_rec;
    int event_eff;
    int fail_prot;
    int ecr;
    SupportUniqueKind uniq_kind;
    int uniq_friend_bonus;
    int uniq_train_eff;
    int uniq_mood_eff;
    int uniq_spec_prio;
    int uniq_race_bonus;
    int uniq_fail_prot;
    int uniq_ecr;
    int uniq_init_bond;
    int uniq_init_stat[5];
    int uniq_stat_bonus[5];
    const char *uniq_desc;
    int hint_skill_ids[SUPPORT_MAX_HINTS];
    int data_partial;
} SupportCardSpec;

/* Runtime support card instance inside a 6-card career deck. */
typedef struct {
    int catalog_idx;
    int limit_break;
    int level;
    int is_borrow;
    int bond;
    int date_unlocked;
    int dates_done;
} SupportSlot;

/* Evaluated effective bonuses for a support card at its current level/state. */
typedef struct {
    int friend_bonus;
    int uniq_friend_bonus;
    int train_eff;
    int uniq_train_eff;
    int mood_eff;
    int spec_prio;
    int uniq_spec_prio;
    int stat_bonus[5];
    int sp_bonus;
    int init_stat[5];
    int init_bond;
    int race_bonus;
    int fan_bonus;
    int hint_lv;
    int hint_freq;
    int wit_friend_rec;
    int event_rec;
    int event_eff;
    int fail_prot;
    int ecr;
} SupportEffStats;

typedef struct {
    int team_stats[5];
    int spirit_flame[5];
    int spirit_burst_ready[5];
    int burst_gauge;
    int spirit_burst_count;
    int team_wins;
    int team_race_done[5];
    int extreme_burst_mode;
} UnityState;

typedef struct {
    int tablet[GM_TABLET_SLOTS];
    int tablet_count;
    int fac_fragment[5];
    int insight_lv[3];
    int active_wisdom;
    int wisdom_ready;
    int milestone_done[4];
} GrandmastersState;

typedef struct SkillNode {
    BuyableSkill skill;
    struct SkillNode *prev;
    struct SkillNode *next;
} SkillNode;

typedef struct TurnSnapshotNode {
    int turn;
    StatBlock stats;
    StatBlock stat_caps;
    int energy;
    int mood;
    int skill_pts;
    int fans;
    int charming;
    int facility_lv[5];
    int facility_cnt[5];
    int support_grid[5][SUPPORT_CARD_COUNT];
    int support_hint_grid[5][SUPPORT_CARD_COUNT];
    int support_bonds[SUPPORT_CARD_COUNT];
    int support_date_unlocked[SUPPORT_CARD_COUNT];
    int support_dates_done[SUPPORT_CARD_COUNT];
    int hint_lv[BUYABLE_SKILL_COUNT];
    int night_owl;
    int g1_wins;
    int insp1_done;
    int insp2_done;
    int last_rolled_turn;
    UnityState unity;
    GrandmastersState gm;
    int equipped_skill_ids[MAX_EQUIPPED_SKILLS];
    int equipped_skill_paid_sp[MAX_EQUIPPED_SKILLS];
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
    ScenarioId scenario_id;
    UmaCard trainee;
    RunningStyle style;
    StatBlock stats;
    StatBlock stat_caps;
    int energy;
    MoodLevel mood;
    int skill_pts;
    int fans;
    int charming;
    int turn;
    int max_turns;
    int is_career_mode;
    int facility_lv[5];
    int facility_cnt[5];
    int support_grid[5][SUPPORT_CARD_COUNT];
    int support_hint_grid[5][SUPPORT_CARD_COUNT];
    SupportSlot deck[SUPPORT_CARD_COUNT];
    int hint_lv[BUYABLE_SKILL_COUNT];
    int parent1_uid;
    int parent2_uid;
    int night_owl;
    int g1_wins;
    int last_rolled_turn;
    int insp1_done;
    int insp2_done;
    UnityState unity;
    GrandmastersState gm;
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

#endif
