#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"
#include "sort.h"
#include "stats.h"
#include "storage.h"

static int g_failures = 0;

#define EXPECT(cond, msg)                                            \
    do {                                                              \
        if (!(cond)) {                                                \
            g_failures++;                                             \
            fprintf(stderr, "[FAIL] %s (line %d)\n", msg, __LINE__); \
        }                                                             \
    } while (0)

#define APPEND_REC(list_ptr, id, name, course, score, msg) \
    do {                                                    \
        StudentRecord _tmp = make_rec(id, name, course, score); \
        EXPECT(list_append((list_ptr), &_tmp) == LIST_OK, msg);  \
    } while (0)

static StudentRecord make_rec(const char *id, const char *name, const char *course, double score) {
    StudentRecord r;
    memset(&r, 0, sizeof(r));
    snprintf(r.student_id, sizeof(r.student_id), "%s", id);
    snprintf(r.name, sizeof(r.name), "%s", name);
    snprintf(r.course, sizeof(r.course), "%s", course);
    r.score = score;
    return r;
}

static void test_append_find_delete(void) {
    DList list;
    StudentRecord r1 = make_rec("2023001", "Alice", "Math", 90.5);
    StudentRecord r2 = make_rec("2023001", "Alice", "English", 88.0);

    list_init(&list);

    EXPECT(list_append(&list, &r1) == LIST_OK, "append r1");
    EXPECT(list_append(&list, &r2) == LIST_OK, "append r2");
    EXPECT(list.size == 2, "list size after append");

    EXPECT(list_append(&list, &r1) == LIST_ERR_DUPLICATE, "duplicate key rejected");
    EXPECT(list_find_by_id_course(&list, "2023001", "Math") != NULL, "find by id+course");

    {
        DNode *n = list_find_by_id_course(&list, "2023001", "Math");
        EXPECT(n != NULL, "node exists before delete");
        EXPECT(list_delete_node(&list, n) == LIST_OK, "delete node");
    }

    EXPECT(list.size == 1, "size after delete");
    EXPECT(list_find_by_id_course(&list, "2023001", "Math") == NULL, "deleted node not found");

    list_destroy(&list);
}

static void test_sorting(void) {
    DList list;
    DNode *cur;

    list_init(&list);
    APPEND_REC(&list, "10", "A", "C1", 61.0, "append s1");
    APPEND_REC(&list, "2", "B", "C2", 93.0, "append s2");
    APPEND_REC(&list, "100", "C", "C3", 73.0, "append s3");
    APPEND_REC(&list, "1", "D", "C4", 85.0, "append s4");

    sort_by_id_insertion(&list);
    cur = list.head;
    while (cur != NULL && cur->next != NULL) {
        EXPECT(compare_student_id(cur->data.student_id, cur->next->data.student_id) <= 0,
               "id ascending after insertion sort");
        cur = cur->next;
    }

    sort_by_score_quick_desc(&list);
    cur = list.head;
    while (cur != NULL && cur->next != NULL) {
        EXPECT(cur->data.score >= cur->next->data.score, "score descending after quick sort");
        cur = cur->next;
    }

    list_destroy(&list);
}

static void test_stats(void) {
    DList list;
    ScoreBasicStats basic;
    ScoreBuckets bucket;

    list_init(&list);
    APPEND_REC(&list, "1", "A", "X", 59.0, "append 59");
    APPEND_REC(&list, "2", "B", "X", 60.0, "append 60");
    APPEND_REC(&list, "3", "C", "X", 70.0, "append 70");
    APPEND_REC(&list, "4", "D", "X", 80.0, "append 80");
    APPEND_REC(&list, "5", "E", "X", 90.0, "append 90");

    EXPECT(calc_basic_stats(&list, &basic) == 0, "calc basic stats");
    EXPECT(fabs(basic.avg - 71.8) < 1e-6, "avg check");
    EXPECT(fabs(basic.max - 90.0) < 1e-6, "max check");
    EXPECT(fabs(basic.min - 59.0) < 1e-6, "min check");

    EXPECT(calc_score_buckets(&list, &bucket) == 0, "calc buckets");
    EXPECT(bucket.c0_59 == 1, "bucket 0-59");
    EXPECT(bucket.c60_69 == 1, "bucket 60-69");
    EXPECT(bucket.c70_79 == 1, "bucket 70-79");
    EXPECT(bucket.c80_89 == 1, "bucket 80-89");
    EXPECT(bucket.c90_100 == 1, "bucket 90-100");

    list_destroy(&list);
}

static void write_text_file(const char *path, const char *content) {
    FILE *fp = fopen(path, "w");
    EXPECT(fp != NULL, "open file for writing");
    if (fp == NULL) {
        return;
    }
    EXPECT(fputs(content, fp) >= 0, "write file content");
    fclose(fp);
}

static void test_storage(void) {
    DList list;
    DList loaded;
    size_t ok = 0;
    size_t bad = 0;
    const char *path = "tests/tmp_student.txt";

    list_init(&list);
    APPEND_REC(&list, "101", "A", "DS", 99.0, "append save 1");
    APPEND_REC(&list, "102", "B", "OS", 78.5, "append save 2");
    EXPECT(save_to_file(&list, path) == STORAGE_OK, "save to file");

    list_init(&loaded);
    EXPECT(load_from_file(&loaded, path, &ok, &bad) == STORAGE_OK, "load from file");
    EXPECT(ok == 2, "loaded ok count");
    EXPECT(bad == 0, "loaded bad count");
    EXPECT(loaded.size == 2, "loaded size");
    EXPECT(list_find_by_id_course(&loaded, "101", "DS") != NULL, "loaded rec exists");

    list_destroy(&list);
    list_destroy(&loaded);

    write_text_file(path,
                    "student_id,name,course,score\n"
                    "2001,Tom,Math,88.5\n"
                    "badline\n"
                    "2001,Tom,Math,88.5\n"
                    "2002,Lily,English,notnum\n");

    list_init(&loaded);
    ok = 0;
    bad = 0;
    EXPECT(load_from_file(&loaded, path, &ok, &bad) == STORAGE_OK, "load malformed file");
    EXPECT(ok == 1, "malformed file ok count");
    EXPECT(bad == 3, "malformed file bad count");

    list_destroy(&loaded);
    remove(path);
}

#ifdef UNIT_TEST
static void test_malloc_failure(void) {
    DList list;
    StudentRecord rec = make_rec("301", "MM", "Algo", 77.7);

    list_init(&list);
    list_test_set_alloc_fail_after(0);
    EXPECT(list_append(&list, &rec) == LIST_ERR_NOMEM, "malloc failure branch");
    list_test_set_alloc_fail_after(-1);
    list_destroy(&list);
}
#endif

int main(void) {
    test_append_find_delete();
    test_sorting();
    test_stats();
    test_storage();
#ifdef UNIT_TEST
    test_malloc_failure();
#endif

    if (g_failures == 0) {
        printf("All tests passed.\n");
        return 0;
    }

    printf("Total failures: %d\n", g_failures);
    return 1;
}
