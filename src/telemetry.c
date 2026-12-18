#include "telemetry.h"
#include "lists.h"
#include "physics.h"
#include "roster.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void sanitize_hof_field(const char *src, char *dst, size_t dst_size) {
    size_t i = 0;
    if (dst == NULL || dst_size == 0) {
        return;
    }
    if (src != NULL) {
        while (src[i] != '\0' && i + 1 < dst_size) {
            char ch = src[i];
            dst[i] = (ch == '|' || ch == '\r' || ch == '\n') ? '/' : ch;
            i++;
        }
    }
    dst[i] = '\0';
}

static void write_csv_escaped(FILE *fp, const char *s) {
    fputc('"', fp);
    if (s != NULL) {
        while (*s != '\0') {
            if (*s == '"') {
                fputc('"', fp);
            }
            if (*s != '\r' && *s != '\n') {
                fputc(*s, fp);
            }
            s++;
        }
    }
    fputc('"', fp);
}

int hof_save_to_file(const VeteranNode *head, const char *path) {
    FILE *fp = fopen(path, "w");
    const VeteranNode *p = head;
    if (fp == NULL) {
        return 0;
    }
    while (p != NULL) {
        char safe_name[48];
        char safe_title[48];
        sanitize_hof_field(p->name, safe_name, sizeof(safe_name));
        sanitize_hof_field(p->title, safe_title, sizeof(safe_title));
        fprintf(fp, "%d|%d|%s|%s|%d|%d|%d|%d|%d|%d|%s|%d|%d|%d|%d\n",
                p->uid, p->card_id, safe_name, safe_title,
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
    int count;
    int i;
    if (res == NULL || csv_path == NULL || csv_path[0] == '\0') {
        return 0;
    }
    fp = fopen(csv_path, "w");
    if (fp == NULL) {
        return 0;
    }
    count = res->sample_count;
    if (count < 0) count = 0;
    if (count > MAX_TICK_SAMPLES) count = MAX_TICK_SAMPLES;
    fprintf(fp, "sim_time_sec,phase,distance_m,speed_ms,hp_pct,event_note\n");
    for (i = 0; i < count; i++) {
        const RaceTickSample *s = &res->samples[i];
        fprintf(fp, "%.2f,%d,%.2f,%.2f,%.2f,",
                s->sim_time, s->phase, s->dist_m, s->speed, s->hp_pct);
        write_csv_escaped(fp, s->event_note);
        fputc('\n', fp);
    }
    fclose(fp);
    return 1;
}

int telemetry_export_report_txt(const RaceResult *res, const char *txt_path) {
    FILE *fp;
    const CourseSpec *course;
    double lead_time;
    int cidx;
    int n_runners;
    int ev_count;
    int i;
    if (res == NULL || txt_path == NULL || txt_path[0] == '\0' || res->n_runners <= 0) {
        return 0;
    }
    fp = fopen(txt_path, "w");
    if (fp == NULL) {
        return 0;
    }
    cidx = (res->course_idx >= 0 && res->course_idx < COURSE_COUNT) ? res->course_idx : 0;
    n_runners = (res->n_runners > MAX_RUNNERS) ? MAX_RUNNERS : res->n_runners;
    ev_count = res->event_feed_count;
    if (ev_count < 0) ev_count = 0;
    if (ev_count > MAX_EVENT_FEED) ev_count = MAX_EVENT_FEED;
    course = &G1_COURSES[cidx];
    lead_time = res->display_times[res->order[0]];
    fprintf(fp, "UMABELLI FORENSIC RACE TELEMETRY\n");
    fprintf(fp, "Course: %s (%dm %s, %s)\n\n",
            course->name, course->distance_m, surface_name(course->surface), ground_name(res->ground));
    for (i = 0; i < n_runners; i++) {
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
    for (i = 0; i < ev_count; i++) {
        fprintf(fp, "- %s\n", res->event_feed[i]);
    }
    fclose(fp);
    return 1;
}
