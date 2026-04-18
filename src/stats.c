#include "stats.h"

#include <stdio.h>

int calc_basic_stats(const DList *list, ScoreBasicStats *out) {
    const DNode *cur;
    double sum = 0.0;

    if (list == NULL || out == NULL) {
        return -1;
    }

    if (list->size == 0) {
        return -1;
    }

    out->total = list->size;
    out->max = list->head->data.score;
    out->min = list->head->data.score;

    for (cur = list->head; cur != NULL; cur = cur->next) {
        double s = cur->data.score;
        sum += s;
        if (s > out->max) {
            out->max = s;
        }
        if (s < out->min) {
            out->min = s;
        }
    }

    out->avg = sum / (double)out->total;
    return 0;
}

int calc_score_buckets(const DList *list, ScoreBuckets *out) {
    const DNode *cur;

    if (list == NULL || out == NULL) {
        return -1;
    }

    out->c0_59 = 0;
    out->c60_69 = 0;
    out->c70_79 = 0;
    out->c80_89 = 0;
    out->c90_100 = 0;

    for (cur = list->head; cur != NULL; cur = cur->next) {
        double s = cur->data.score;
        if (s < 60.0) {
            out->c0_59++;
        } else if (s < 70.0) {
            out->c60_69++;
        } else if (s < 80.0) {
            out->c70_79++;
        } else if (s < 90.0) {
            out->c80_89++;
        } else {
            out->c90_100++;
        }
    }

    return 0;
}

static void print_bucket_line(const char *label, size_t count, size_t total) {
    double ratio = (total == 0) ? 0.0 : ((double)count * 100.0 / (double)total);
    printf("%-10s: %-6zu (%6.2f%%)\n", label, count, ratio);
}

void print_stats_report(const DList *list) {
    ScoreBasicStats basic;
    ScoreBuckets buckets;

    if (list == NULL) {
        printf("[错误] 列表为空。\n");
        return;
    }

    if (list->size == 0) {
        printf("暂无数据，无法统计。\n");
        return;
    }

    if (calc_basic_stats(list, &basic) != 0 || calc_score_buckets(list, &buckets) != 0) {
        printf("[错误] 统计计算失败。\n");
        return;
    }

    printf("\n===== 成绩统计分析 =====\n");
    printf("总记录数: %zu\n", basic.total);
    printf("平均分  : %.2f\n", basic.avg);
    printf("最高分  : %.2f\n", basic.max);
    printf("最低分  : %.2f\n", basic.min);
    printf("\n分数段分布:\n");
    print_bucket_line("0-59", buckets.c0_59, basic.total);
    print_bucket_line("60-69", buckets.c60_69, basic.total);
    print_bucket_line("70-79", buckets.c70_79, basic.total);
    print_bucket_line("80-89", buckets.c80_89, basic.total);
    print_bucket_line("90-100", buckets.c90_100, basic.total);
    printf("========================\n\n");
}
