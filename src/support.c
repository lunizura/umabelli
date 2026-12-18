#include "support.h"
#include "math_util.h"
#include "roster.h"
#include <stdio.h>
#include <string.h>

/*
 * Support Card Catalog (22 cards: 11 SSR, 9 SR, 2 R) at MLB (R:40, SR:45, SSR:50).
 * Values sourced from GameTora Global 2nd Anniversary database (Dec 2026).
 * Cards with data_partial = 1 have estimated/simplified fields clearly marked.
 * Note: LB0..LB3 uses a documented linear approximation; LB4 (MLB) is exact.
 */
const SupportCardSpec SUPPORT_CATALOG[SUPPORT_CATALOG_COUNT] = {
    /* 0: SSR SPD - Kitasan Black [Fire at My Heels] */
    {
        30028, 1068, "Kitasan Black", "[Fire at My Heels]",
        SUP_RARITY_SSR, SUP_TYPE_SPD,
        25, 10, 30, 80, {0, 0, 1, 0, 0}, 0, {0, 0, 0, 0, 0}, 35,
        5, 15, 2, 30, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 0, 5, 0, 20, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Train Eff +5%, Spec Prio +20 (216 weight)",
        {4, 5, 10}, 0
    },
    /* 1: SSR SPD - Biko Pegasus [Double Carrot Punch!] */
    {
        30024, 1054, "Biko Pegasus", "[Double Carrot Punch!]",
        SUP_RARITY_SSR, SUP_TYPE_SPD,
        25, 15, 0, 0, {1, 0, 0, 0, 0}, 0, {35, 0, 0, 0, 0}, 30,
        10, 20, 0, 0, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 0, 5, 0, 20, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Train Eff +5%, Spec Prio +20",
        {12, 16, 20}, 0
    },
    /* 2: SSR STA - Super Creek [Piece of Mind] */
    {
        30016, 1045, "Super Creek", "[Piece of Mind]",
        SUP_RARITY_SSR, SUP_TYPE_STA,
        25, 15, 0, 35, {0, 1, 0, 0, 0}, 0, {0, 35, 0, 0, 0}, 30,
        10, 20, 0, 0, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 10, 0, 0, 20, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Friend +10% (1.375x), Spec Prio +20",
        {1, 2, 20}, 0
    },
    /* 3: SSR PWR - Vodka [Wild Rider] */
    {
        30009, 1008, "Vodka", "[Wild Rider]",
        SUP_RARITY_SSR, SUP_TYPE_PWR,
        35, 0, 40, 0, {0, 0, 1, 0, 0}, 0, {0, 0, 0, 0, 0}, 25,
        5, 15, 3, 40, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 10, 0, 0, 20, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Friend +10%, Spec Prio +20",
        {3, 8, 21}, 0
    },
    /* 4: SSR GUT - Haru Urara [Urara's Day Off!] */
    {
        30019, 1052, "Haru Urara", "[Urara's Day Off!]",
        SUP_RARITY_SSR, SUP_TYPE_GUT,
        20, 15, 30, 50, {0, 0, 0, 0, 0}, 1, {0, 0, 0, 35, 0}, 0,
        5, 10, 0, 0, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 10, 0, 0, 0, 5, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Friend +10%, Race Bonus +5%",
        {12, 24, 0}, 0
    },
    /* 5: SSR WIT - Fine Motion [Wave of Gratitude] */
    {
        30010, 1022, "Fine Motion", "[Wave of Gratitude]",
        SUP_RARITY_SSR, SUP_TYPE_WIT,
        25, 15, 30, 35, {0, 0, 0, 0, 1}, 0, {0, 0, 0, 0, 35}, 0,
        10, 20, 0, 0, 5, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 10, 0, 0, 0, 0, 0, 0, 15, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Friend +10% (1.375x), Init Bond +15",
        {5, 17, 23}, 0
    },
    /* 6: SSR WIT - Mejiro Ramonu [Radiant] */
    {
        30134, 1086, "Mejiro Ramonu", "[Radiant]",
        SUP_RARITY_SSR, SUP_TYPE_WIT,
        35, 0, 0, 50, {0, 0, 0, 0, 2}, 1, {0, 0, 0, 0, 0}, 20,
        5, 10, 4, 60, 5, 0, 0, 0, 0,
        SUP_UNIQ_RAMONU, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "+4% Train Eff per Speed skill learned (max +20%)",
        {4, 12, 16}, 0
    },
    /* 7: SSR FRIEND - Tazuna Hayakawa [Tracen Reception] */
    {
        30021, 9001, "Tazuna Hayakawa", "[Tracen Reception]",
        SUP_RARITY_SSR, SUP_TYPE_FRIEND,
        0, 10, 0, 0, {0, 0, 0, 0, 0}, 0, {30, 0, 0, 0, 0}, 30,
        0, 0, 0, 0, 0, 60, 35, 30, 25,
        SUP_UNIQ_STATIC, 0, 0, 0, 0, 0, 10, 5, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Fail Prot +10%, ECR +5%",
        {9, 10, 0}, 0
    },
    /* 8: SSR FRIEND - Riko Kashimoto [Planned Perfection] */
    {
        30067, 9004, "Riko Kashimoto", "[Planned Perfection]",
        SUP_RARITY_SSR, SUP_TYPE_FRIEND,
        0, 10, 0, 0, {0, 0, 0, 0, 0}, 0, {0, 30, 0, 0, 0}, 30,
        10, 20, 0, 0, 0, 30, 35, 15, 10,
        SUP_UNIQ_STATIC, 0, 0, 0, 0, 0, 10, 5, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Fail Prot +10%, ECR +5% (15% total)",
        {10, 11, 0}, 0
    },
    /* 9: SSR FRIEND - Light Hello [From the Ground Up] */
    {
        30107, 9006, "Light Hello", "[From the Ground Up]",
        SUP_RARITY_SSR, SUP_TYPE_FRIEND,
        0, 10, 0, 0, {0, 0, 0, 0, 0}, 0, {30, 0, 0, 30, 0}, 30,
        5, 10, 0, 0, 0, 60, 35, 30, 10,
        SUP_UNIQ_LIGHT_HELLO, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "+30% ECR during Friendship training",
        {10, 19, 0}, 0
    },
    /* 10: SSR GROUP - Progenitors and Guides [Chasing Eternal Glory] */
    {
        30137, 9007, "Progenitors & Guides", "[Chasing Eternal Glory]",
        SUP_RARITY_SSR, SUP_TYPE_GROUP,
        20, 10, 0, 0, {1, 1, 1, 0, 0}, 0, {0, 0, 35, 0, 0}, 20,
        0, 0, 0, 0, 1, 30, 20, 0, 0,
        SUP_UNIQ_PROGENITORS, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "When bond=100: Friend +10%, Mood +15%, SP +1",
        {4, 7, 13}, 0
    },
    /* 11: SR SPD - Sweep Tosho [Lamplit Training of a Witch-to-Be] */
    {
        20013, 1044, "Sweep Tosho", "[Lamplit Training]",
        SUP_RARITY_SR, SUP_TYPE_SPD,
        30, 5, 40, 50, {0, 0, 0, 0, 0}, 1, {0, 0, 0, 0, 0}, 25,
        5, 15, 0, 0, 0, 0, 0, 0, 0,
        SUP_UNIQ_NONE, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "None (high SR Friend/SP efficiency)",
        {8, 14, 24}, 0
    },
    /* 12: SR SPD - King Halo [First-Rate Plan] */
    {
        20020, 1061, "King Halo", "[First-Rate Plan]",
        SUP_RARITY_SR, SUP_TYPE_SPD,
        20, 5, 30, 60, {0, 0, 1, 0, 0}, 0, {0, 0, 0, 0, 0}, 25,
        0, 0, 3, 50, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 0, 0, 0, 0, 0, 0, 0, 0, {20, 0, 0, 0, 0}, {1, 0, 0, 0, 0},
        "Speed Bonus +1, Init Speed +20",
        {5, 12, 19}, 0
    },
    /* 13: SR SPD - Eishin Flash [5:00 a.m. - Right on Schedule] */
    {
        20010, 1037, "Eishin Flash", "[5:00 a.m. - On Schedule]",
        SUP_RARITY_SR, SUP_TYPE_SPD,
        20, 5, 50, 35, {1, 0, 0, 0, 0}, 0, {0, 0, 0, 0, 0}, 25,
        0, 0, 2, 40, 0, 0, 0, 0, 0,
        SUP_UNIQ_NONE, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "None (high Mood Eff + Speed Bonus)",
        {12, 20, 21}, 0
    },
    /* 14: SR STA - Mayano Top Gun [Cute + Cute = ?] */
    {
        20007, 1024, "Mayano Top Gun", "[Cute + Cute = ?]",
        SUP_RARITY_SR, SUP_TYPE_STA,
        25, 10, 20, 35, {0, 0, 0, 0, 0}, 1, {0, 30, 0, 0, 0}, 0,
        5, 15, 0, 0, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 10, 0, 0, 20, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Friend +10%, Spec Prio +20",
        {2, 10, 23}, 0
    },
    /* 15: SR STA - Manhattan Cafe [My Solo Drawn to Raindrop Drums] */
    {
        20008, 1025, "Manhattan Cafe", "[Raindrop Drums]",
        SUP_RARITY_SR, SUP_TYPE_STA,
        20, 0, 40, 50, {0, 1, 0, 0, 0}, 0, {0, 20, 0, 0, 0}, 25,
        10, 20, 2, 30, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 0, 5, 0, 20, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "Train Eff +5%, Spec Prio +20",
        {2, 20, 22}, 0
    },
    /* 16: SR PWR - Daitaku Helios [Let's Get This Party Lit!] */
    {
        20023, 1065, "Daitaku Helios", "[Get This Party Lit!]",
        SUP_RARITY_SR, SUP_TYPE_PWR,
        20, 0, 40, 50, {0, 0, 1, 0, 0}, 0, {0, 0, 20, 0, 0}, 25,
        10, 20, 2, 30, 0, 0, 0, 0, 0,
        SUP_UNIQ_NONE, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "None [partial: unique omitted]",
        {6, 15, 18}, 1
    },
    /* 17: SR PWR - Hishi Amazon [Reach the Top!] */
    {
        20004, 1012, "Hishi Amazon", "[Reach the Top!]",
        SUP_RARITY_SR, SUP_TYPE_PWR,
        30, 0, 40, 50, {0, 1, 0, 0, 0}, 0, {0, 0, 20, 0, 0}, 25,
        5, 15, 0, 0, 0, 0, 0, 0, 0,
        SUP_UNIQ_NONE, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "None [partial: unique omitted]",
        {7, 8, 22}, 1
    },
    /* 18: SR GUT - Admire Vega [Aim for the Brightest] */
    {
        20030, 1033, "Admire Vega", "[Aim for the Brightest]",
        SUP_RARITY_SR, SUP_TYPE_GUT,
        30, 0, 30, 35, {0, 0, 1, 0, 0}, 0, {0, 0, 0, 20, 0}, 20,
        10, 20, 0, 0, 0, 0, 0, 0, 0,
        SUP_UNIQ_STATIC, 0, 0, 0, 0, 5, 0, 0, 0, {0, 0, 0, 0, 0}, {1, 0, 0, 0, 0},
        "Speed Bonus +1, Race Bonus +5%",
        {8, 12, 23}, 0
    },
    /* 19: SR WIT - Agnes Tachyon [Experimental Studies on Subject A] */
    {
        20012, 1032, "Agnes Tachyon", "[Studies on Subject A]",
        SUP_RARITY_SR, SUP_TYPE_WIT,
        20, 5, 40, 50, {0, 0, 0, 0, 1}, 0, {0, 0, 0, 0, 20}, 25,
        10, 20, 0, 0, 4, 0, 0, 0, 0,
        SUP_UNIQ_NONE, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "None [partial: unique omitted]",
        {5, 11, 17}, 1
    },
    /* 20: R FRIEND - Riko Kashimoto [Tracen Academy] [partial] */
    {
        10053, 9004, "Riko Kashimoto", "[Tracen Academy]",
        SUP_RARITY_R, SUP_TYPE_FRIEND,
        0, 5, 0, 0, {0, 0, 0, 0, 0}, 0, {0, 20, 0, 0, 0}, 25,
        5, 10, 0, 0, 0, 20, 25, 10, 5,
        SUP_UNIQ_NONE, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "None (R-tier; [partial] non-bond fields estimated)",
        {10, 0, 0}, 1
    },
    /* 21: R SPD - Kitasan Black [Tracen Academy] [partial] */
    {
        10045, 1068, "Kitasan Black", "[Tracen Academy]",
        SUP_RARITY_R, SUP_TYPE_SPD,
        15, 5, 20, 45, {0, 0, 0, 0, 0}, 0, {0, 0, 0, 0, 0}, 20,
        5, 10, 1, 20, 0, 0, 0, 0, 0,
        SUP_UNIQ_NONE, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0},
        "None (R-tier; [partial] fields scaled from SSR)",
        {5, 10, 0}, 1
    }
};

int uma_char_id(int uma_id) {
    if (uma_id < 0) {
        return -1;
    }
    return uma_id / 100;
}

int support_rarity_min_level(SupportRarity r) {
    switch (r) {
        case SUP_RARITY_R:   return 20;
        case SUP_RARITY_SR:  return 25;
        case SUP_RARITY_SSR: return 30;
        default:             return 20;
    }
}

int support_rarity_max_level(SupportRarity r) {
    return support_rarity_min_level(r) + 5 * SUPPORT_MAX_LB;
}

int support_level_for_lb(SupportRarity r, int lb) {
    if (lb < 0) lb = 0;
    if (lb > SUPPORT_MAX_LB) lb = SUPPORT_MAX_LB;
    return support_rarity_min_level(r) + 5 * lb;
}

const char *support_rarity_name(SupportRarity r) {
    switch (r) {
        case SUP_RARITY_R:   return "R";
        case SUP_RARITY_SR:  return "SR";
        case SUP_RARITY_SSR: return "SSR";
        default:             return "?";
    }
}

const char *support_type_name(SupportType t) {
    switch (t) {
        case SUP_TYPE_SPD:    return "Speed";
        case SUP_TYPE_STA:    return "Stamina";
        case SUP_TYPE_PWR:    return "Power";
        case SUP_TYPE_GUT:    return "Guts";
        case SUP_TYPE_WIT:    return "Wit";
        case SUP_TYPE_FRIEND: return "Friend";
        case SUP_TYPE_GROUP:  return "Group";
        default:              return "Unknown";
    }
}

const char *support_type_short(SupportType t) {
    switch (t) {
        case SUP_TYPE_SPD:    return "SPD";
        case SUP_TYPE_STA:    return "STA";
        case SUP_TYPE_PWR:    return "PWR";
        case SUP_TYPE_GUT:    return "GUT";
        case SUP_TYPE_WIT:    return "WIT";
        case SUP_TYPE_FRIEND: return "FRD";
        case SUP_TYPE_GROUP:  return "GRP";
        default:              return "???";
    }
}

int support_find_index_by_id(int id) {
    int i;
    for (i = 0; i < SUPPORT_CATALOG_COUNT; i++) {
        if (SUPPORT_CATALOG[i].id == id) {
            return i;
        }
    }
    return -1;
}

const SupportCardSpec *support_find_by_id(int id) {
    int idx = support_find_index_by_id(id);
    return (idx >= 0) ? &SUPPORT_CATALOG[idx] : NULL;
}

const SupportCardSpec *support_slot_spec(const SupportSlot *slot) {
    if (slot == NULL || slot->catalog_idx < 0 || slot->catalog_idx >= SUPPORT_CATALOG_COUNT) {
        return NULL;
    }
    return &SUPPORT_CATALOG[slot->catalog_idx];
}

static int scale_lb_val(int mlb_val, int lb) {
    if (lb >= SUPPORT_MAX_LB || mlb_val == 0) {
        return mlb_val;
    }
    if (lb < 0) lb = 0;
    /* Linear approximation below MLB: 60% at LB0, +10% per limit break, 100% exact at LB4. */
    return (mlb_val * (60 + 10 * lb)) / 100;
}

static int count_speed_skills(const SkillNode *head) {
    int cnt = 0;
    while (head != NULL) {
        if ((head->skill.effect_flags & (EFF_TGT_SPD | EFF_CUR_SPD_DEC)) != 0u) {
            cnt++;
        }
        head = head->next;
    }
    return cnt;
}

void support_calc_effective(const SupportSlot *slot, const SkillNode *skills_head,
                            int is_friendship, SupportEffStats *out) {
    const SupportCardSpec *sp = support_slot_spec(slot);
    int lb;
    int i;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (sp == NULL) {
        return;
    }

    lb = slot->limit_break;
    if (lb < 0) lb = 0;
    if (lb > SUPPORT_MAX_LB) lb = SUPPORT_MAX_LB;

    out->friend_bonus = scale_lb_val(sp->friend_bonus, lb);
    out->train_eff = scale_lb_val(sp->train_eff, lb);
    out->mood_eff = scale_lb_val(sp->mood_eff, lb);
    out->spec_prio = scale_lb_val(sp->spec_prio, lb);
    out->sp_bonus = (lb >= 1 || sp->sp_bonus == 0) ? sp->sp_bonus : 0;
    out->init_bond = scale_lb_val(sp->init_bond, lb);
    out->race_bonus = scale_lb_val(sp->race_bonus, lb);
    out->fan_bonus = scale_lb_val(sp->fan_bonus, lb);
    out->hint_lv = (lb >= 2 || sp->hint_lv <= 1) ? sp->hint_lv : (sp->hint_lv / 2);
    out->hint_freq = scale_lb_val(sp->hint_freq, lb);
    out->wit_friend_rec = scale_lb_val(sp->wit_friend_rec, lb);
    out->event_rec = scale_lb_val(sp->event_rec, lb);
    out->event_eff = scale_lb_val(sp->event_eff, lb);
    out->fail_prot = scale_lb_val(sp->fail_prot, lb);
    out->ecr = scale_lb_val(sp->ecr, lb);

    for (i = 0; i < 5; i++) {
        out->stat_bonus[i] = sp->stat_bonus[i];
        out->init_stat[i] = scale_lb_val(sp->init_stat[i], lb);
    }

    /* Unique effects unlock at base Lv30 (SSR) / Lv25 (SR) when present. */
    if (sp->uniq_kind == SUP_UNIQ_STATIC) {
        out->uniq_friend_bonus += sp->uniq_friend_bonus;
        out->uniq_train_eff += sp->uniq_train_eff;
        out->mood_eff += sp->uniq_mood_eff;
        out->uniq_spec_prio += sp->uniq_spec_prio;
        out->race_bonus += sp->uniq_race_bonus;
        out->fail_prot += sp->uniq_fail_prot;
        out->ecr += sp->uniq_ecr;
        out->init_bond += sp->uniq_init_bond;
        for (i = 0; i < 5; i++) {
            out->init_stat[i] += sp->uniq_init_stat[i];
            out->stat_bonus[i] += sp->uniq_stat_bonus[i];
        }
    } else if (sp->uniq_kind == SUP_UNIQ_RAMONU) {
        int spd_cnt = count_speed_skills(skills_head);
        if (spd_cnt > 5) spd_cnt = 5;
        out->uniq_train_eff += 4 * spd_cnt;
    } else if (sp->uniq_kind == SUP_UNIQ_LIGHT_HELLO) {
        if (is_friendship) {
            out->ecr += 30;
        }
    } else if (sp->uniq_kind == SUP_UNIQ_PROGENITORS) {
        if (slot->bond >= 100) {
            out->uniq_friend_bonus += 10;
            out->mood_eff += 15;
            out->sp_bonus += 1;
        }
    }
}

double support_specialty_weight(const SupportCardSpec *spec, const SupportEffStats *eff) {
    if (spec == NULL || eff == NULL) {
        return 100.0;
    }
    if (spec->type >= SUP_TYPE_SPD && spec->type <= SUP_TYPE_WIT) {
        return (100.0 + (double)eff->spec_prio) * (1.0 + (double)eff->uniq_spec_prio / 100.0);
    }
    return 100.0;
}

int support_deck_validate(const SupportSlot deck[SUPPORT_CARD_COUNT], int trainee_id,
                          char *err_buf, size_t err_sz) {
    int t_cid = uma_char_id(trainee_id);
    int borrow_cnt = 0;
    int i, j;

    if (deck == NULL) {
        if (err_buf != NULL && err_sz > 0) {
            snprintf(err_buf, err_sz, "Deck pointer is NULL.");
        }
        return 0;
    }
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        const SupportCardSpec *si = support_slot_spec(&deck[i]);
        if (si == NULL) {
            if (err_buf != NULL && err_sz > 0) {
                snprintf(err_buf, err_sz, "Slot %d has invalid catalog index.", i + 1);
            }
            return 0;
        }
        if (deck[i].limit_break < 0 || deck[i].limit_break > SUPPORT_MAX_LB) {
            if (err_buf != NULL && err_sz > 0) {
                snprintf(err_buf, err_sz, "Slot %d has invalid limit break (%d).",
                         i + 1, deck[i].limit_break);
            }
            return 0;
        }
        if (deck[i].is_borrow) {
            borrow_cnt++;
            if (borrow_cnt > 1) {
                if (err_buf != NULL && err_sz > 0) {
                    snprintf(err_buf, err_sz, "Deck may contain at most 1 borrowed support card.");
                }
                return 0;
            }
        }
        if (t_cid >= 0 && si->char_id == t_cid) {
            if (err_buf != NULL && err_sz > 0) {
                snprintf(err_buf, err_sz,
                         "Slot %d (%s) cannot share character with trainee (char_id %d).",
                         i + 1, si->name, si->char_id);
            }
            return 0;
        }
        for (j = i + 1; j < SUPPORT_CARD_COUNT; j++) {
            const SupportCardSpec *sj = support_slot_spec(&deck[j]);
            if (sj != NULL && si->char_id == sj->char_id) {
                if (err_buf != NULL && err_sz > 0) {
                    snprintf(err_buf, err_sz,
                             "Duplicate character between Slot %d (%s) and Slot %d (%s).",
                             i + 1, si->name, j + 1, sj->name);
                }
                return 0;
            }
        }
    }
    return 1;
}

static void init_slot(SupportSlot *slot, int cat_idx, int lb, int is_borrow) {
    const SupportCardSpec *sp = &SUPPORT_CATALOG[cat_idx];
    SupportEffStats eff;
    memset(slot, 0, sizeof(*slot));
    slot->catalog_idx = cat_idx;
    slot->limit_break = lb;
    slot->level = support_level_for_lb(sp->rarity, lb);
    slot->is_borrow = is_borrow;
    support_calc_effective(slot, NULL, 0, &eff);
    slot->bond = eff.init_bond;
    if (slot->bond > 100) slot->bond = 100;
}

void support_build_default_deck(SupportSlot deck[SUPPORT_CARD_COUNT], int trainee_id,
                                ScenarioId scenario_id) {
    /* Recommended default decks per scenario; slot 5 is the borrowed MLB card. */
    static const int ura_ids[SUPPORT_CARD_COUNT]   = { 0, 1, 2, 3, 5, 7 };  /* Kitasan, Biko, Creek, Vodka, Fine, Tazuna */
    static const int unity_ids[SUPPORT_CARD_COUNT] = { 0, 1, 2, 5, 6, 8 };  /* Kitasan, Biko, Creek, Fine, Ramonu, Riko */
    static const int gm_ids[SUPPORT_CARD_COUNT]    = { 0, 1, 2, 5, 6, 10 }; /* Kitasan, Biko, Creek, Fine, Ramonu, Progenitors */
    const int *base = (scenario_id == SCEN_UNITY_CUP) ? unity_ids :
                      (scenario_id == SCEN_GRANDMASTERS ? gm_ids : ura_ids);
    int t_cid = uma_char_id(trainee_id);
    int i, c, k;

    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        int chosen = base[i];
        int lb = 4;
        if (SUPPORT_CATALOG[chosen].char_id == t_cid) {
            /* Auto-swap to first non-conflicting catalog card. */
            for (c = 0; c < SUPPORT_CATALOG_COUNT; c++) {
                int conflict = (SUPPORT_CATALOG[c].char_id == t_cid);
                for (k = 0; k < SUPPORT_CARD_COUNT && !conflict; k++) {
                    int other = (k < i) ? deck[k].catalog_idx : base[k];
                    if (k != i && SUPPORT_CATALOG[other].char_id == SUPPORT_CATALOG[c].char_id) {
                        conflict = 1;
                    }
                }
                if (!conflict) {
                    chosen = c;
                    break;
                }
            }
        }
        init_slot(&deck[i], chosen, lb, (i == SUPPORT_CARD_COUNT - 1) ? 1 : 0);
    }
}

static int card_has_hints(const SupportCardSpec *sp) {
    int i;
    if (sp == NULL) return 0;
    for (i = 0; i < SUPPORT_MAX_HINTS; i++) {
        if (sp->hint_skill_ids[i] > 0) return 1;
    }
    return 0;
}

void support_roll_placement(const SupportSlot deck[SUPPORT_CARD_COUNT],
                            int out_grid[5][SUPPORT_CARD_COUNT],
                            int out_hint_grid[5][SUPPORT_CARD_COUNT],
                            int extra_hint_freq) {
    int fac_counts[5] = { 0, 0, 0, 0, 0 };
    int f, s;

    for (f = 0; f < 5; f++) {
        for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
            out_grid[f][s] = 0;
            if (out_hint_grid != NULL) {
                out_hint_grid[f][s] = 0;
            }
        }
    }

    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        const SupportCardSpec *sp = support_slot_spec(&deck[s]);
        SupportEffStats eff;
        double weights[6];
        double total = 0.0;
        double r;
        int picked = 5;

        if (sp == NULL) {
            continue;
        }
        support_calc_effective(&deck[s], NULL, 0, &eff);

        for (f = 0; f < 5; f++) {
            if (fac_counts[f] >= SUPPORT_MAX_PER_FAC) {
                weights[f] = 0.0;
            } else if ((int)sp->type == f) {
                weights[f] = support_specialty_weight(sp, &eff);
            } else {
                weights[f] = 100.0;
            }
            total += weights[f];
        }
        weights[5] = 50.0; /* Absent bucket */
        total += weights[5];

        r = uma_rand_double() * total;
        for (f = 0; f < 6; f++) {
            r -= weights[f];
            if (r <= 0.0 && weights[f] > 0.0) {
                picked = f;
                break;
            }
        }

        if (picked >= 0 && picked < 5) {
            out_grid[picked][s] = 1;
            fac_counts[picked]++;
            if (out_hint_grid != NULL && card_has_hints(sp) &&
                sp->type != SUP_TYPE_FRIEND && sp->type != SUP_TYPE_GROUP) {
                double base_chance = 15.0 * (1.0 + (double)(eff.hint_freq + extra_hint_freq) / 100.0);
                int pct;
                if (base_chance < 0.0) base_chance = 0.0;
                if (base_chance > 90.0) base_chance = 90.0;
                pct = (int)(base_chance + 0.5);
                if (uma_rand_int(1, 100) <= pct) {
                    out_hint_grid[picked][s] = 1;
                }
            }
        }
    }
}

void support_calc_training(const SupportSlot deck[SUPPORT_CARD_COUNT],
                           const int support_grid[5][SUPPORT_CARD_COUNT],
                           const SkillNode *skills_head,
                           int fac_idx, const int base_vals[7], const int growth[5],
                           double mood_mult, double mode_scale, int base_fail,
                           int force_all_rainbow, int force_zero_fail,
                           int extra_train_eff, int extra_ecr,
                           TrainingOutcome *out) {
    int s, k;
    int sum_stat_bonus[5] = { 0, 0, 0, 0, 0 };
    int sum_sp_bonus = 0;
    int is_friendship = 0;
    int single_cap;
    double mood_factor;
    double train_factor;
    double card_factor;
    double fail_keep = 1.0;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->prod_rainbow = 1.0;

    if (fac_idx < 0 || fac_idx >= 5 || deck == NULL || support_grid == NULL || base_vals == NULL) {
        return;
    }

    /* Pass 1: count cards and identify Friendship (Rainbow) participants. */
    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        if (support_grid[fac_idx][s] > 0) {
            const SupportCardSpec *sp = support_slot_spec(&deck[s]);
            int rb = 0;
            if (sp == NULL) continue;
            out->num_cards++;
            if (force_all_rainbow) {
                rb = 1;
            } else if ((int)sp->type == fac_idx && deck[s].bond >= 80) {
                rb = 1;
            } else if (sp->type == SUP_TYPE_GROUP && deck[s].bond >= 80) {
                rb = 1;
            }
            out->is_rainbow_slot[s] = rb;
            if (rb) {
                out->rainbow_count++;
            }
        }
    }
    is_friendship = (out->rainbow_count > 0);

    /* Pass 2: sum bonuses and multiply rainbow Friendship multipliers. */
    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        if (support_grid[fac_idx][s] > 0) {
            SupportEffStats eff;
            support_calc_effective(&deck[s], skills_head, is_friendship, &eff);
            for (k = 0; k < 5; k++) {
                sum_stat_bonus[k] += eff.stat_bonus[k];
            }
            sum_sp_bonus += eff.sp_bonus;
            out->sum_mood_eff += eff.mood_eff;
            out->sum_train_eff += (eff.train_eff + eff.uniq_train_eff);
            out->sum_fail_prot += eff.fail_prot;
            if (eff.fail_prot > 0) {
                int cfp = (eff.fail_prot > 100) ? 100 : eff.fail_prot;
                fail_keep *= (double)(100 - cfp) / 100.0;
            }
            out->sum_ecr += eff.ecr;
            if (fac_idx == 4 && out->is_rainbow_slot[s]) {
                out->sum_wit_rec += eff.wit_friend_rec;
            }
            if (out->is_rainbow_slot[s]) {
                double fb_mult = (1.0 + (double)eff.friend_bonus / 100.0) *
                                 (1.0 + (double)eff.uniq_friend_bonus / 100.0);
                if (fb_mult <= 1.0 && force_all_rainbow) {
                    fb_mult = 1.20;
                }
                out->prod_rainbow *= fb_mult;
            }
        }
    }

    out->sum_train_eff += extra_train_eff;
    out->sum_ecr += extra_ecr;

    mood_factor = 1.0 + mood_mult * (1.0 + (double)out->sum_mood_eff / 100.0);
    if (mood_factor < 0.1) mood_factor = 0.1;
    train_factor = 1.0 + (double)out->sum_train_eff / 100.0;
    card_factor = 1.0 + 0.05 * (double)out->num_cards;
    single_cap = (mode_scale > 1.01) ? (int)(100.0 * mode_scale + 0.5) : 100;

    for (k = 0; k < 5; k++) {
        if (base_vals[k] > 0) {
            double g_mult = 1.0 + (double)(growth != NULL ? growth[k] : 0) / 100.0;
            double raw = (double)(base_vals[k] + sum_stat_bonus[k]) *
                         out->prod_rainbow * mood_factor * train_factor *
                         card_factor * g_mult;
            int igain = (raw > 0.0) ? (int)(raw * mode_scale + 1e-9) : 0;
            if (igain > single_cap) igain = single_cap;
            out->stat_gain[k] = igain;
        }
    }

    if (base_vals[5] > 0) {
        double raw_sp = (double)(base_vals[5] + sum_sp_bonus) *
                        out->prod_rainbow * mood_factor * train_factor * card_factor;
        int isp = (raw_sp > 0.0) ? (int)(raw_sp * mode_scale + 1e-9) : 0;
        if (isp > single_cap) isp = single_cap;
        out->sp_gain = isp;
    }

    if (base_vals[6] < 0) {
        int cost = -base_vals[6];
        int eff_ecr = out->sum_ecr;
        if (eff_ecr < 0) eff_ecr = 0;
        if (eff_ecr > 100) eff_ecr = 100;
        out->energy_delta = -((cost * (100 - eff_ecr)) / 100);
    } else {
        out->energy_delta = base_vals[6] + out->sum_wit_rec;
    }

    if (force_zero_fail || base_fail <= 0) {
        out->final_fail_pct = 0;
    } else {
        double eff_fp_frac = 1.0 - fail_keep;
        int f;
        if (eff_fp_frac < 0.0) eff_fp_frac = 0.0;
        if (eff_fp_frac > 1.0) eff_fp_frac = 1.0;
        /* Single card equals base_fail - floor(base_fail * fp / 100);
         * multiple cards stack multiplicatively via 1 - prod(1 - fp_i). */
        f = base_fail - (int)((double)base_fail * eff_fp_frac + 1e-9);
        if (f < 0) f = 0;
        out->final_fail_pct = f;
    }
}

int support_apply_stat_gain(int cur, int delta, int cap) {
    int eff_cap = (cap > STAT_HARD_CAP) ? STAT_HARD_CAP : cap;
    int next;
    if (eff_cap < 1) eff_cap = 1;
    if (delta <= 0) {
        next = cur + delta;
        return (next < 1) ? 1 : next;
    }
    if (cur >= STAT_SOFT_CAP) {
        next = cur + (delta / 2);
    } else if (cur + delta > STAT_SOFT_CAP) {
        int below = STAT_SOFT_CAP - cur;
        int above = (delta - below) / 2;
        next = STAT_SOFT_CAP + above;
    } else {
        next = cur + delta;
    }
    if (next > eff_cap) next = eff_cap;
    return next;
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void support_clamp_caps(StatBlock *caps) {
    if (caps == NULL) return;
    caps->spd = clamp_int(caps->spd, 1, STAT_HARD_CAP);
    caps->sta = clamp_int(caps->sta, 1, STAT_HARD_CAP);
    caps->pwr = clamp_int(caps->pwr, 1, STAT_HARD_CAP);
    caps->gut = clamp_int(caps->gut, 1, STAT_HARD_CAP);
    caps->wit = clamp_int(caps->wit, 1, STAT_HARD_CAP);
}

void support_clamp_stats(StatBlock *st, const StatBlock *caps) {
    int c_spd, c_sta, c_pwr, c_gut, c_wit;
    if (st == NULL || caps == NULL) return;
    c_spd = clamp_int(caps->spd, 1, STAT_HARD_CAP);
    c_sta = clamp_int(caps->sta, 1, STAT_HARD_CAP);
    c_pwr = clamp_int(caps->pwr, 1, STAT_HARD_CAP);
    c_gut = clamp_int(caps->gut, 1, STAT_HARD_CAP);
    c_wit = clamp_int(caps->wit, 1, STAT_HARD_CAP);
    st->spd = clamp_int(st->spd, 1, c_spd);
    st->sta = clamp_int(st->sta, 1, c_sta);
    st->pwr = clamp_int(st->pwr, 1, c_pwr);
    st->gut = clamp_int(st->gut, 1, c_gut);
    st->wit = clamp_int(st->wit, 1, c_wit);
}

int support_hint_discount_pct(int hint_lv) {
    static const int DISC[6] = { 0, 10, 20, 30, 35, 40 };
    if (hint_lv < 0) return 0;
    if (hint_lv > 5) return 40;
    return DISC[hint_lv];
}

int support_discounted_cost(int base_cost, int hint_lv) {
    int disc = support_hint_discount_pct(hint_lv);
    int cost = base_cost - (base_cost * disc) / 100;
    return (cost < 0) ? 0 : cost;
}

int support_bond_gain(int has_hint, int charming) {
    return 7 + (has_hint ? 5 : 0) + (charming ? 2 : 0);
}

int support_deck_race_bonus(const SupportSlot deck[SUPPORT_CARD_COUNT],
                            const SkillNode *skills_head, int extra_race_bonus) {
    int sum = extra_race_bonus;
    int s;
    if (deck == NULL) return sum;
    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        SupportEffStats eff;
        support_calc_effective(&deck[s], skills_head, 0, &eff);
        sum += eff.race_bonus;
    }
    return sum;
}

int support_deck_fan_bonus(const SupportSlot deck[SUPPORT_CARD_COUNT]) {
    int sum = 0;
    int s;
    if (deck == NULL) return 0;
    for (s = 0; s < SUPPORT_CARD_COUNT; s++) {
        SupportEffStats eff;
        support_calc_effective(&deck[s], NULL, 0, &eff);
        sum += eff.fan_bonus;
    }
    return sum;
}

int support_apply_race_bonus(int base_val, int race_bonus_pct) {
    if (base_val <= 0) return 0;
    if (race_bonus_pct < 0) race_bonus_pct = 0;
    return (base_val * (100 + race_bonus_pct)) / 100;
}

int support_apply_fan_bonus(int base_fans, int fan_bonus_pct) {
    if (base_fans <= 0) return 0;
    if (fan_bonus_pct < 0) fan_bonus_pct = 0;
    return (base_fans * (100 + fan_bonus_pct)) / 100;
}

static int support_matches_query(const SupportCardSpec *sp, const char *query) {
    if (query == NULL || query[0] == '\0') {
        return 1;
    }
    if (str_equals_ci(query, "R") || str_equals_ci(query, "SR") || str_equals_ci(query, "SSR")) {
        return str_equals_ci(support_rarity_name(sp->rarity), query);
    }
    return str_contains_ci(sp->name, query) ||
           str_contains_ci(sp->title, query) ||
           str_contains_ci(support_type_name(sp->type), query) ||
           str_equals_ci(support_type_short(sp->type), query);
}

void support_list_catalog_cli(const char *query) {
    int i;
    int shown = 0;
    printf("ID    | R   | Type | Name                 | Title                    | FB  | TE  | SP  | RB | Notes\n");
    printf("------+-----+------+----------------------+--------------------------+-----+-----+-----+----+------\n");
    for (i = 0; i < SUPPORT_CATALOG_COUNT; i++) {
        const SupportCardSpec *sp = &SUPPORT_CATALOG[i];
        SupportSlot tmp;
        SupportEffStats eff;
        double fb_mult;
        int eff_fb;
        if (!support_matches_query(sp, query)) {
            continue;
        }
        init_slot(&tmp, i, 4, 0);
        support_calc_effective(&tmp, NULL, 0, &eff);
        fb_mult = (1.0 + (double)eff.friend_bonus / 100.0) *
                  (1.0 + (double)eff.uniq_friend_bonus / 100.0);
        eff_fb = (int)((fb_mult - 1.0) * 100.0 + 0.5);
        printf("%5d | %-3s | %-3s  | %-20.20s | %-24.24s | %2d%% | %2d%% | %3d | %2d | %s\n",
               sp->id, support_rarity_name(sp->rarity), support_type_short(sp->type),
               sp->name, sp->title,
               eff_fb, eff.train_eff + eff.uniq_train_eff,
               (int)(support_specialty_weight(sp, &eff) + 0.5),
               eff.race_bonus,
               sp->data_partial ? "[partial]" : "MLB exact");
        shown++;
    }
    printf("Total shown: %d / %d (FB/TE/SP include static unique; SP weight vs 100 non-spec / 50 absent)\n",
           shown, SUPPORT_CATALOG_COUNT);
}

int support_browse_and_pick(int *out_catalog_idx) {
    char q[48];
    int i, pick;
    printf("\n  === SUPPORT CARD CATALOG (%d Cards, MLB Stats) ===\n", SUPPORT_CATALOG_COUNT);
    printf("  Filter by name/type/rarity (Enter for all): ");
    fflush(stdout);
    if (!read_line(q, (int)sizeof(q))) {
        return 0;
    }
    for (i = 0; i < SUPPORT_CATALOG_COUNT; i++) {
        const SupportCardSpec *sp = &SUPPORT_CATALOG[i];
        if (!support_matches_query(sp, q)) {
            continue;
        }
        printf("  %2d. [%-3s %-3s] %-20.20s %-24.24s | %s\n",
               i + 1, support_rarity_name(sp->rarity), support_type_short(sp->type),
               sp->name, sp->title, sp->uniq_desc);
    }
    pick = read_int_range("  Pick # (0 to cancel): ", 0, SUPPORT_CATALOG_COUNT);
    if (pick == 0) {
        return 0;
    }
    if (out_catalog_idx != NULL) {
        *out_catalog_idx = pick - 1;
    }
    return 1;
}

void support_print_deck(const SupportSlot deck[SUPPORT_CARD_COUNT]) {
    int i;
    int rb = support_deck_race_bonus(deck, NULL, 0);
    int fb = support_deck_fan_bonus(deck);
    printf("\n  === ACTIVE 6-CARD SUPPORT DECK (Race +%d%% | Fan +%d%%) ===\n", rb, fb);
    for (i = 0; i < SUPPORT_CARD_COUNT; i++) {
        const SupportCardSpec *sp = support_slot_spec(&deck[i]);
        if (sp == NULL) continue;
        printf("  [%d] %-6s [%-3s %-3s] Lv.%d (LB%d) %-20.20s | Bond:%3d/100\n",
               i + 1, deck[i].is_borrow ? "BORROW" : "OWNED",
               support_rarity_name(sp->rarity), support_type_short(sp->type),
               deck[i].level, deck[i].limit_break, sp->name, deck[i].bond);
    }
}

void support_build_deck_wizard(SupportSlot deck[SUPPORT_CARD_COUNT], int trainee_id,
                               ScenarioId scenario_id) {
    int choice;
    support_build_default_deck(deck, trainee_id, scenario_id);
    do {
        support_print_deck(deck);
        printf("  [1..6] Replace Slot   [7] Reset Default Deck   [0] Confirm Deck\n");
        choice = read_int_range("  Choice: ", 0, 7);
        if (choice >= 1 && choice <= 6) {
            int slot_idx = choice - 1;
            int cat_idx = -1;
            if (support_browse_and_pick(&cat_idx)) {
                int lb = (slot_idx == 5) ? 4 : read_int_range("  Limit Break (0..4, 4=MLB): ", 0, 4);
                SupportSlot cand[SUPPORT_CARD_COUNT];
                char err[128];
                memcpy(cand, deck, sizeof(cand));
                init_slot(&cand[slot_idx], cat_idx, lb, (slot_idx == 5) ? 1 : 0);
                if (support_deck_validate(cand, trainee_id, err, sizeof(err))) {
                    memcpy(deck, cand, sizeof(cand));
                    printf("  Updated Slot %d to %s (LB%d).\n",
                           choice, SUPPORT_CATALOG[cat_idx].name, lb);
                } else {
                    printf("  [!] Rejected: %s\n", err);
                }
            }
        } else if (choice == 7) {
            support_build_default_deck(deck, trainee_id, scenario_id);
            printf("  Reset to recommended default deck.\n");
        }
    } while (choice != 0);
}
