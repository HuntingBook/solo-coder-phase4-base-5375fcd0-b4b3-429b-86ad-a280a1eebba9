#ifndef STATS_H
#define STATS_H

#include <stddef.h>

#include "list.h"

typedef struct {
    double avg;
    double max;
    double min;
    size_t total;
} ScoreBasicStats;

typedef struct {
    size_t c0_59;
    size_t c60_69;
    size_t c70_79;
    size_t c80_89;
    size_t c90_100;
} ScoreBuckets;

int calc_basic_stats(const DList *list, ScoreBasicStats *out);
int calc_score_buckets(const DList *list, ScoreBuckets *out);
void print_stats_report(const DList *list);

#endif
