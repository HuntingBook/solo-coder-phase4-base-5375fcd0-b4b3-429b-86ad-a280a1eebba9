#ifndef SORT_H
#define SORT_H

#include <stddef.h>

#include "list.h"

typedef struct {
    double elapsed_ms;
    size_t comparisons;
    size_t swaps;
} SortMetrics;

void sort_by_id_insertion(DList *list);
void sort_by_score_quick_desc(DList *list);
void sort_benchmark_report(void);

#endif
