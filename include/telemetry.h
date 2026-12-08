#ifndef UMABELLI_TELEMETRY_H
#define UMABELLI_TELEMETRY_H

#include "types.h"

int hof_save_to_file(const VeteranNode *head, const char *path);
int hof_load_from_file(VeteranNode **head, int *next_uid, const char *path);
int telemetry_export_race_csv(const RaceResult *res, const char *csv_path);
int telemetry_export_report_txt(const RaceResult *res, const char *txt_path);

#endif
