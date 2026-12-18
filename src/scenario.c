#include "scenario.h"
#include "math_util.h"
#include <stdio.h>
#include <string.h>

const ScenarioSpec SCENARIOS[SCENARIO_COUNT] = {
    /* 0: The Beginning: URA Finals (Jun 25, 2025) */
    {
        SCEN_URA, "URA", "The Beginning: URA Finals", "Jun 25, 2025",
        { 1400, 1400, 1400, 1400, 1400 },
        {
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
        },
        0, {{0},{0},{0},{0},{0}},
        0, 0, 0,
        "Classic facility-count upgrades (4 trains/lv), balanced 1400 caps."
    },
    /* 1: Unity Cup: Shine On, Team Spirit! (Nov 6, 2025)
     * Lv1 base rows verified against GameTora; Lv2..Lv5 progression [partial] curve.
     */
    {
        SCEN_UNITY_CUP, "UNITY", "Unity Cup: Shine On, Team Spirit!", "Nov 6, 2025",
        { 1300, 1300, 1300, 1300, 1800 },
        {
            /* Speed (Lv1: 8 Spd, 4 Pwr, 4 SP, -19 EN) */
            { {8,0,4,0,0,4,-19}, {9,0,4,0,0,4,-20}, {10,0,5,0,0,4,-21}, {11,0,6,0,0,4,-23}, {12,0,7,0,0,4,-25} },
            /* Stamina (Lv1: 8 Sta, 6 Gut, 4 SP, -19 EN) */
            { {0,8,0,6,0,4,-19}, {0,9,0,6,0,4,-20}, {0,10,0,7,0,4,-21}, {0,11,0,7,0,4,-23}, {0,12,0,8,0,4,-25} },
            /* Power (Lv1: 4 Sta, 9 Pwr, 4 SP, -20 EN) */
            { {0,4,9,0,0,4,-20}, {0,5,10,0,0,4,-21}, {0,5,11,0,0,4,-22}, {0,6,12,0,0,4,-24}, {0,7,13,0,0,4,-26} },
            /* Guts (Lv1: 3 Spd, 3 Pwr, 6 Gut, 4 SP, -20 EN) */
            { {3,0,3,6,0,4,-20}, {3,0,4,7,0,4,-21}, {4,0,4,8,0,4,-22}, {4,0,5,9,0,4,-24}, {5,0,5,10,0,4,-26} },
            /* Wit (Lv1: 2 Spd, 6 Wit, 5 SP, +5 EN) */
            { {2,0,0,0,6,5,5}, {2,0,0,0,7,5,5}, {3,0,0,0,8,5,5}, {3,0,0,0,9,5,5}, {4,0,0,0,10,5,5} }
        },
        0, {{0},{0},{0},{0},{0}},
        1, 0, 1,
        "Team-rank facilities, Spirit Flames/Bursts, 1800 Wit cap, team races."
    },
    /* 2: Grandmasters: Legacies Immortal (Dec 1, 2026) */
    {
        SCEN_GRANDMASTERS, "GM", "Grandmasters: Legacies Immortal", "Dec 1, 2026",
        { 1500, 1400, 1500, 1300, 1300 },
        {
            /* Speed (Lv1: 10 Spd, 3 Pwr, 5 SP, -19 EN) */
            { {10,0,3,0,0,5,-19}, {11,0,3,0,0,5,-20}, {12,0,3,0,0,5,-21}, {13,0,4,0,0,5,-23}, {14,0,5,0,0,5,-25} },
            /* Stamina */
            { {0,8,0,5,0,5,-20}, {0,9,0,6,0,5,-21}, {0,10,0,6,0,5,-22}, {0,11,0,7,0,5,-24}, {0,12,0,8,0,5,-26} },
            /* Power */
            { {0,4,9,0,0,5,-20}, {0,4,10,0,0,5,-21}, {0,4,11,0,0,5,-22}, {0,5,12,0,0,5,-24}, {0,6,13,0,0,5,-26} },
            /* Guts */
            { {2,0,3,9,0,5,-20}, {2,0,3,10,0,5,-21}, {2,0,3,11,0,5,-22}, {3,0,3,12,0,5,-24}, {3,0,4,13,0,5,-26} },
            /* Wit */
            { {2,0,0,2,8,5,5}, {2,0,0,2,9,5,5}, {2,0,0,2,10,5,5}, {3,0,0,2,11,5,5}, {4,0,0,2,12,5,5} }
        },
        1,
        {
            /* Lv5+ Darley Arabian Red Wisdom override */
            {15,0,6,0,0,5,-25},
            {0,13,0,9,0,5,-26},
            {0,7,14,0,0,5,-26},
            {4,0,5,14,0,5,-26},
            {5,0,0,3,13,5,5}
        },
        0, 1, 0,
        "3 Goddesses, 8-fragment Slot #1/#5 tablet, Divine Wisdom, 1500 Spd/Pwr."
    }
};

const ScenarioSpec *scenario_get(ScenarioId id) {
    if (id < 0 || id >= SCENARIO_COUNT) {
        return &SCENARIOS[SCEN_URA];
    }
    return &SCENARIOS[id];
}

const int *scenario_training_row(const ScenarioSpec *spec, int fac_idx, int lv, int use_lv6) {
    if (spec == NULL) {
        spec = &SCENARIOS[SCEN_URA];
    }
    if (fac_idx < 0 || fac_idx >= 5) fac_idx = 0;
    if (use_lv6 && spec->has_lv6_override) {
        return spec->lv6_table[fac_idx];
    }
    if (lv < 1) lv = 1;
    if (lv > 5) lv = 5;
    return spec->train_table[fac_idx][lv - 1];
}

void scenario_list_cli(void) {
    int i;
    printf("ID | Tag   | Scenario                            | Release      | Base Caps (S/St/P/G/W) | Notes\n");
    printf("---+-------+-------------------------------------+--------------+------------------------+------\n");
    for (i = 0; i < SCENARIO_COUNT; i++) {
        const ScenarioSpec *sc = &SCENARIOS[i];
        printf("%2d | %-5s | %-35.35s | %-12s | %d/%d/%d/%d/%d | %s\n",
               (int)sc->id, sc->short_name, sc->name, sc->release_date,
               sc->base_caps.spd, sc->base_caps.sta, sc->base_caps.pwr,
               sc->base_caps.gut, sc->base_caps.wit,
               sc->table_partial ? "[partial Lv2-5]" : "exact");
        printf("   |       | %s\n", sc->summary);
    }
}

void unity_init(UnityState *u, int extreme_burst_mode) {
    int i;
    if (u == NULL) return;
    memset(u, 0, sizeof(*u));
    for (i = 0; i < 5; i++) {
        u->team_stats[i] = 120;
    }
    u->extreme_burst_mode = extreme_burst_mode ? 1 : 0;
}

int unity_facility_level_for_stat(int team_avg_stat) {
    if (team_avg_stat >= 610) return 5;
    if (team_avg_stat >= 510) return 4;
    if (team_avg_stat >= 340) return 3;
    if (team_avg_stat >= 200) return 2;
    return 1;
}

void unity_sync_facility_levels(const UnityState *u, int facility_lv[5]) {
    int i;
    if (u == NULL || facility_lv == NULL) return;
    for (i = 0; i < 5; i++) {
        facility_lv[i] = unity_facility_level_for_stat(u->team_stats[i]);
    }
}

char unity_team_rank_letter(int avg_stat) {
    if (avg_stat >= 610) return 'S';
    if (avg_stat >= 510) return 'A';
    if (avg_stat >= 420) return 'B';
    if (avg_stat >= 340) return 'C';
    if (avg_stat >= 270) return 'D';
    if (avg_stat >= 200) return 'E';
    if (avg_stat >= 150) return 'F';
    return 'G';
}

int unity_overall_team_avg(const UnityState *u) {
    if (u == NULL) return 0;
    return (u->team_stats[0] + u->team_stats[1] + u->team_stats[2] +
            u->team_stats[3] + u->team_stats[4]) / 5;
}

void unity_roll_turn(UnityState *u) {
    int i;
    if (u == NULL) return;
    for (i = 0; i < 5; i++) {
        int r = uma_rand_int(1, 100);
        if (r <= 40) {
            u->spirit_flame[i] = 0;
        } else if (r <= 82) {
            u->spirit_flame[i] = 1;
        } else {
            u->spirit_flame[i] = 2;
        }
        u->spirit_burst_ready[i] = 0;
    }
    if (u->burst_gauge >= 100) {
        int b1 = uma_rand_int(0, 4);
        int b2 = uma_rand_int(0, 4);
        u->spirit_burst_ready[b1] = 1;
        if (b2 != b1) {
            u->spirit_burst_ready[b2] = 1;
        }
    }
}

int unity_team_race_for_turn(int turn, int max_turns) {
    if (max_turns == CAREER_QUICK_TURNS) {
        switch (turn) {
            case 4:  return 0;
            case 7:  return 1;
            case 10: return 2;
            case 13: return 3;
            case 16: return 4;
            default: return -1;
        }
    }
    switch (turn) {
        case 24: return 0;
        case 36: return 1;
        case 48: return 2;
        case 60: return 3;
        case 72: return 4;
        default: return -1;
    }
}

void gm_init(GrandmastersState *gm) {
    int i;
    if (gm == NULL) return;
    memset(gm, 0, sizeof(*gm));
    for (i = 0; i < GM_TABLET_SLOTS; i++) {
        gm->tablet[i] = GM_NONE;
    }
    gm->active_wisdom = GM_NONE;
    gm->wisdom_ready = GM_NONE;
}

const char *gm_goddess_name(int color) {
    switch (color) {
        case GM_DARLEY:    return "Darley Arabian (Red)";
        case GM_GODOLPHIN: return "Godolphin Barb (Blue)";
        case GM_BYERLEY:   return "Byerley Turk (Yellow)";
        default:           return "None";
    }
}

char gm_goddess_char(int color) {
    switch (color) {
        case GM_DARLEY:    return 'R';
        case GM_GODOLPHIN: return 'B';
        case GM_BYERLEY:   return 'Y';
        default:           return '.';
    }
}

void gm_roll_turn_fragments(GrandmastersState *gm) {
    int i;
    if (gm == NULL) return;
    for (i = 0; i < 5; i++) {
        gm->fac_fragment[i] = uma_rand_int(0, 2);
    }
}

/*
 * Exact Grandmasters 8-fragment tablet Slot #1 / Slot #5 rule:
 * - If Slot #1 (index 0) == Slot #5 (index 4), that Goddess locks in immediately.
 * - Otherwise, ONLY those two colors are counted across all 8 slots; the 3rd color
 *   is completely ignored even if it has the highest overall count.
 * - Exact ties between Slot #1 and Slot #5 colors are broken by a 50/50 coin flip.
 */
int gm_resolve_tablet_goddess(const int tablet[GM_TABLET_SLOTS], int *out_was_tie) {
    int c1, c5, cnt1 = 0, cnt5 = 0, i;
    if (out_was_tie != NULL) {
        *out_was_tie = 0;
    }
    if (tablet == NULL) {
        return GM_NONE;
    }
    c1 = tablet[0];
    c5 = tablet[4];
    if (c1 < 0 || c1 > 2) {
        return GM_NONE;
    }
    if (c5 < 0 || c5 > 2) {
        return c1;
    }
    if (c1 == c5) {
        return c1;
    }
    for (i = 0; i < GM_TABLET_SLOTS; i++) {
        if (tablet[i] == c1) {
            cnt1++;
        } else if (tablet[i] == c5) {
            cnt5++;
        }
    }
    if (cnt1 > cnt5) return c1;
    if (cnt5 > cnt1) return c5;
    if (out_was_tie != NULL) {
        *out_was_tie = 1;
    }
    return (uma_rand_int(0, 1) == 0) ? c1 : c5;
}

int gm_add_fragment(GrandmastersState *gm, int color, int *out_was_tie) {
    if (out_was_tie != NULL) {
        *out_was_tie = 0;
    }
    if (gm == NULL || color < 0 || color > 2 || gm->wisdom_ready != GM_NONE) {
        return 0;
    }
    if (gm->tablet_count >= GM_TABLET_SLOTS) {
        return 0;
    }
    gm->tablet[gm->tablet_count++] = color;
    if (gm->tablet_count == GM_TABLET_SLOTS) {
        gm->wisdom_ready = gm_resolve_tablet_goddess(gm->tablet, out_was_tie);
        return 1;
    }
    return 0;
}

int gm_activate_wisdom(GrandmastersState *gm, int *io_energy, MoodLevel *io_mood) {
    int g, i;
    if (gm == NULL || gm->wisdom_ready < 0 || gm->wisdom_ready > 2) {
        return GM_NONE;
    }
    g = gm->wisdom_ready;
    gm->active_wisdom = g;
    gm->wisdom_ready = GM_NONE;
    gm->tablet_count = 0;
    for (i = 0; i < GM_TABLET_SLOTS; i++) {
        gm->tablet[i] = GM_NONE;
    }
    if (gm->insight_lv[g] < 5) {
        gm->insight_lv[g]++;
    }
    if (g == GM_DARLEY) {
        if (io_energy != NULL) {
            *io_energy += 50;
            if (*io_energy > MAX_ENERGY) *io_energy = MAX_ENERGY;
        }
        if (io_mood != NULL) {
            *io_mood = MOOD_GREAT;
        }
    }
    return g;
}

static int gm_clamp_lv(int lv) {
    if (lv < 0) return 0;
    if (lv > 5) return 5;
    return lv;
}

int gm_permanent_train_bonus(const GrandmastersState *gm) {
    static const int TBL[6] = { 0, 5, 7, 10, 12, 15 };
    if (gm == NULL) return 0;
    return TBL[gm_clamp_lv(gm->insight_lv[0])] +
           TBL[gm_clamp_lv(gm->insight_lv[1])] +
           TBL[gm_clamp_lv(gm->insight_lv[2])];
}

int gm_permanent_ecr(const GrandmastersState *gm) {
    static const int TBL[6] = { 0, 10, 13, 16, 19, 23 };
    if (gm == NULL) return 0;
    return TBL[gm_clamp_lv(gm->insight_lv[GM_DARLEY])];
}

int gm_permanent_hint_freq(const GrandmastersState *gm) {
    static const int TBL[6] = { 0, 20, 24, 28, 31, 35 };
    if (gm == NULL) return 0;
    return TBL[gm_clamp_lv(gm->insight_lv[GM_GODOLPHIN])];
}

int gm_permanent_event_eff(const GrandmastersState *gm) {
    static const int TBL[6] = { 0, 10, 14, 18, 21, 25 };
    if (gm == NULL) return 0;
    return TBL[gm_clamp_lv(gm->insight_lv[GM_BYERLEY])];
}

int gm_milestone_for_turn(int turn, int max_turns) {
    if (max_turns == CAREER_QUICK_TURNS) {
        switch (turn) {
            case 5:  return 0;
            case 10: return 1;
            case 15: return 2;
            case 18: return 3;
            default: return -1;
        }
    }
    switch (turn) {
        case 24: return 0;
        case 48: return 1;
        case 72: return 2;
        case 77: return 3; /* 5 turns after SWBC */
        default: return -1;
    }
}

const char *gm_milestone_name(int idx) {
    switch (idx) {
        case 0:  return "Growth Race (End Junior)";
        case 1:  return "WBC (End Classic)";
        case 2:  return "SWBC (End Senior)";
        case 3:  return "Grandmasters Finale";
        default: return "Grandmasters Milestone";
    }
}
