#include "sort.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void swap_record(StudentRecord *a, StudentRecord *b) {
    StudentRecord tmp = *a;
    *a = *b;
    *b = tmp;
}

static void sort_by_id_insertion_impl(DList *list, SortMetrics *metrics) {
    DNode *cur;

    if (list == NULL || list->size < 2) {
        return;
    }

    cur = list->head->next;
    while (cur != NULL) {
        DNode *next = cur->next;
        DNode *scan = cur->prev;

        if (metrics != NULL) {
            metrics->comparisons++;
        }
        if (compare_student_id(scan->data.student_id, cur->data.student_id) <= 0) {
            cur = next;
            continue;
        }

        if (cur->prev != NULL) {
            cur->prev->next = cur->next;
        }
        if (cur->next != NULL) {
            cur->next->prev = cur->prev;
        } else {
            list->tail = cur->prev;
        }

        while (scan != NULL) {
            int cmp;
            if (metrics != NULL) {
                metrics->comparisons++;
            }
            cmp = compare_student_id(scan->data.student_id, cur->data.student_id);
            if (cmp <= 0) {
                break;
            }
            scan = scan->prev;
        }

        if (scan == NULL) {
            cur->prev = NULL;
            cur->next = list->head;
            list->head->prev = cur;
            list->head = cur;
        } else {
            cur->prev = scan;
            cur->next = scan->next;
            if (scan->next != NULL) {
                scan->next->prev = cur;
            } else {
                list->tail = cur;
            }
            scan->next = cur;
        }

        if (metrics != NULL) {
            metrics->swaps++;
        }

        cur = next;
    }

    list->dirty = 1;
}

static DNode *partition_desc(DNode *low, DNode *high, SortMetrics *metrics) {
    double pivot = high->data.score;
    DNode *i = low->prev;
    DNode *j;

    for (j = low; j != high; j = j->next) {
        if (metrics != NULL) {
            metrics->comparisons++;
        }
        if (j->data.score >= pivot) {
            i = (i == NULL) ? low : i->next;
            if (i != j) {
                swap_record(&i->data, &j->data);
                if (metrics != NULL) {
                    metrics->swaps++;
                }
            }
        }
    }

    i = (i == NULL) ? low : i->next;
    if (i != high) {
        swap_record(&i->data, &high->data);
        if (metrics != NULL) {
            metrics->swaps++;
        }
    }
    return i;
}

static void quick_sort_desc_rec(DNode *low, DNode *high, SortMetrics *metrics) {
    DNode *pivot;

    if (low == NULL || high == NULL || low == high || low == high->next) {
        return;
    }

    pivot = partition_desc(low, high, metrics);
    quick_sort_desc_rec(low, pivot->prev, metrics);
    quick_sort_desc_rec(pivot->next, high, metrics);
}

static void sort_by_score_quick_desc_impl(DList *list, SortMetrics *metrics) {
    if (list == NULL || list->size < 2) {
        return;
    }

    quick_sort_desc_rec(list->head, list->tail, metrics);
    list->dirty = 1;
}

void sort_by_id_insertion(DList *list) {
    sort_by_id_insertion_impl(list, NULL);
}

void sort_by_score_quick_desc(DList *list) {
    sort_by_score_quick_desc_impl(list, NULL);
}

static int append_generated_record(DList *list, size_t idx, int id_seed) {
    StudentRecord rec;

    memset(&rec, 0, sizeof(rec));
    snprintf(rec.student_id, sizeof(rec.student_id), "%d", id_seed + (int)idx);
    snprintf(rec.name, sizeof(rec.name), "Student%zu", idx % 1000);
    snprintf(rec.course, sizeof(rec.course), "Course%zu", idx % 20);
    rec.score = (double)(rand() % 10100) / 100.0;

    return list_append(list, &rec);
}

static int list_clone(const DList *src, DList *dst) {
    const DNode *cur;

    if (src == NULL || dst == NULL) {
        return -1;
    }

    list_init(dst);
    for (cur = src->head; cur != NULL; cur = cur->next) {
        if (list_append(dst, &cur->data) != LIST_OK) {
            list_destroy(dst);
            return -1;
        }
    }
    dst->dirty = 0;
    return 0;
}

static int build_random_list(DList *list, size_t n) {
    size_t i;
    int id_seed = 1000000 + (rand() % 1000) * 100000;

    list_init(list);
    for (i = 0; i < n; ++i) {
        if (append_generated_record(list, i, id_seed) != LIST_OK) {
            list_destroy(list);
            return -1;
        }
    }
    list->dirty = 0;
    return 0;
}

static void run_insertion_benchmark(DList *list, SortMetrics *m) {
    clock_t start;
    clock_t end;

    memset(m, 0, sizeof(*m));
    start = clock();
    sort_by_id_insertion_impl(list, m);
    end = clock();

    m->elapsed_ms = (double)(end - start) * 1000.0 / (double)CLOCKS_PER_SEC;
}

static void run_quick_benchmark(DList *list, SortMetrics *m) {
    clock_t start;
    clock_t end;

    memset(m, 0, sizeof(*m));
    start = clock();
    sort_by_score_quick_desc_impl(list, m);
    end = clock();

    m->elapsed_ms = (double)(end - start) * 1000.0 / (double)CLOCKS_PER_SEC;
}

void sort_benchmark_report(void) {
    const size_t sizes[] = {1000, 5000, 10000};
    size_t i;

    srand(42);
    printf("\n排序性能测试（随机数据）\n");
    printf("+-------+----------------+-----------+-------------+-----------+\n");
    printf("| 数据量 | 算法           | 耗时(ms)  | 比较次数    | 交换/移动 |\n");
    printf("+-------+----------------+-----------+-------------+-----------+\n");

    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        DList base;
        DList a;
        DList b;
        SortMetrics ma;
        SortMetrics mb;

        if (build_random_list(&base, sizes[i]) != 0) {
            printf("| %-5zu | 构造失败         | -         | -           | -         |\n", sizes[i]);
            continue;
        }

        if (list_clone(&base, &a) != 0 || list_clone(&base, &b) != 0) {
            printf("| %-5zu | 克隆失败         | -         | -           | -         |\n", sizes[i]);
            list_destroy(&base);
            list_destroy(&a);
            list_destroy(&b);
            continue;
        }

        run_insertion_benchmark(&a, &ma);
        run_quick_benchmark(&b, &mb);

        printf("| %-5zu | 直接插入(学号升序) | %-9.2f | %-11zu | %-9zu |\n",
               sizes[i], ma.elapsed_ms, ma.comparisons, ma.swaps);
        printf("| %-5zu | 快速排序(成绩降序) | %-9.2f | %-11zu | %-9zu |\n",
               sizes[i], mb.elapsed_ms, mb.comparisons, mb.swaps);

        list_destroy(&base);
        list_destroy(&a);
        list_destroy(&b);
    }

    printf("+-------+----------------+-----------+-------------+-----------+\n");
    printf("复杂度说明：\n");
    printf("1) 直接插入排序（链表）：最好 O(n)，平均/最坏 O(n^2)，空间 O(1)。\n");
    printf("2) 快速排序（链表区间）：平均 O(nlogn)，最坏 O(n^2)，平均栈 O(logn)、最坏 O(n)。\n");
}
