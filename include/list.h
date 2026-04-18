#ifndef LIST_H
#define LIST_H

#include <stddef.h>

#define STUDENT_ID_MAX_LEN 20
#define NAME_MAX_LEN 50
#define COURSE_MAX_LEN 50

typedef struct {
    char student_id[STUDENT_ID_MAX_LEN + 1];
    char name[NAME_MAX_LEN + 1];
    char course[COURSE_MAX_LEN + 1];
    double score;
} StudentRecord;

typedef struct DNode {
    StudentRecord data;
    struct DNode *prev;
    struct DNode *next;
} DNode;

typedef struct {
    DNode *head;
    DNode *tail;
    size_t size;
    int dirty;
} DList;

enum {
    LIST_OK = 0,
    LIST_ERR_INVALID = -1,
    LIST_ERR_DUPLICATE = -2,
    LIST_ERR_NOMEM = -3,
    LIST_ERR_NOT_FOUND = -4
};

void list_init(DList *list);
void list_destroy(DList *list);
int list_append(DList *list, const StudentRecord *rec);
DNode *list_find_by_id_course(DList *list, const char *id, const char *course);
size_t list_find_all_by_id(DList *list, const char *id, DNode **out, size_t cap);
size_t list_find_all_by_name(DList *list, const char *name, DNode **out, size_t cap);
int list_delete_node(DList *list, DNode *node);
void list_print_table(const DList *list);

int record_validate(const StudentRecord *rec);
int student_id_is_valid(const char *id);
void str_trim_inplace(char *s);
int compare_student_id(const char *lhs, const char *rhs);

#ifdef UNIT_TEST
void list_test_set_alloc_fail_after(long fail_after);
#endif

#endif
