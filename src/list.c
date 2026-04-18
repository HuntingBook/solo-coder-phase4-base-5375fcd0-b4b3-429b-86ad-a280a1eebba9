#include "list.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef UNIT_TEST
static long g_alloc_fail_after = -1;

void list_test_set_alloc_fail_after(long fail_after) {
    g_alloc_fail_after = fail_after;
}
#endif

static void *list_malloc(size_t size) {
#ifdef UNIT_TEST
    if (g_alloc_fail_after == 0) {
        return NULL;
    }
    if (g_alloc_fail_after > 0) {
        g_alloc_fail_after--;
    }
#endif
    return malloc(size);
}

void str_trim_inplace(char *s) {
    size_t len;
    size_t start = 0;
    size_t end;

    if (s == NULL) {
        return;
    }

    len = strlen(s);
    while (start < len && isspace((unsigned char)s[start])) {
        start++;
    }

    if (start == len) {
        s[0] = '\0';
        return;
    }

    end = len - 1;
    while (end > start && isspace((unsigned char)s[end])) {
        end--;
    }

    if (start > 0) {
        memmove(s, s + start, end - start + 1);
    }
    s[end - start + 1] = '\0';
}

int student_id_is_valid(const char *id) {
    size_t i;
    size_t len;

    if (id == NULL) {
        return 0;
    }

    len = strlen(id);
    if (len == 0 || len > STUDENT_ID_MAX_LEN) {
        return 0;
    }

    for (i = 0; i < len; ++i) {
        if (!isdigit((unsigned char)id[i])) {
            return 0;
        }
    }
    return 1;
}

static const char *skip_leading_zero_keep_one(const char *id) {
    const char *p = id;

    while (p[0] == '0' && p[1] != '\0') {
        p++;
    }
    return p;
}

int compare_student_id(const char *lhs, const char *rhs) {
    size_t lhs_len;
    size_t rhs_len;
    const char *lhs_norm;
    const char *rhs_norm;

    lhs_norm = skip_leading_zero_keep_one(lhs);
    rhs_norm = skip_leading_zero_keep_one(rhs);

    lhs_len = strlen(lhs_norm);
    rhs_len = strlen(rhs_norm);

    if (lhs_len < rhs_len) {
        return -1;
    }
    if (lhs_len > rhs_len) {
        return 1;
    }
    return strcmp(lhs_norm, rhs_norm);
}

int record_validate(const StudentRecord *rec) {
    size_t name_len;
    size_t course_len;

    if (rec == NULL) {
        return LIST_ERR_INVALID;
    }

    if (!student_id_is_valid(rec->student_id)) {
        return LIST_ERR_INVALID;
    }

    name_len = strlen(rec->name);
    course_len = strlen(rec->course);

    if (name_len == 0 || name_len > NAME_MAX_LEN) {
        return LIST_ERR_INVALID;
    }
    if (course_len == 0 || course_len > COURSE_MAX_LEN) {
        return LIST_ERR_INVALID;
    }
    if (rec->score < 0.0 || rec->score > 100.0) {
        return LIST_ERR_INVALID;
    }

    return LIST_OK;
}

void list_init(DList *list) {
    if (list == NULL) {
        return;
    }
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    list->dirty = 0;
}

void list_destroy(DList *list) {
    DNode *cur;

    if (list == NULL) {
        return;
    }

    cur = list->head;
    while (cur != NULL) {
        DNode *next = cur->next;
        free(cur);
        cur = next;
    }

    list_init(list);
}

DNode *list_find_by_id_course(DList *list, const char *id, const char *course) {
    DNode *cur;

    if (list == NULL || id == NULL || course == NULL) {
        return NULL;
    }

    for (cur = list->head; cur != NULL; cur = cur->next) {
        if (strcmp(cur->data.student_id, id) == 0 && strcmp(cur->data.course, course) == 0) {
            return cur;
        }
    }

    return NULL;
}

size_t list_find_all_by_id(DList *list, const char *id, DNode **out, size_t cap) {
    DNode *cur;
    size_t matched = 0;

    if (list == NULL || id == NULL) {
        return 0;
    }

    for (cur = list->head; cur != NULL; cur = cur->next) {
        if (strcmp(cur->data.student_id, id) == 0) {
            if (out != NULL && matched < cap) {
                out[matched] = cur;
            }
            matched++;
        }
    }

    return matched;
}

size_t list_find_all_by_name(DList *list, const char *name, DNode **out, size_t cap) {
    DNode *cur;
    size_t matched = 0;

    if (list == NULL || name == NULL) {
        return 0;
    }

    for (cur = list->head; cur != NULL; cur = cur->next) {
        if (strcmp(cur->data.name, name) == 0) {
            if (out != NULL && matched < cap) {
                out[matched] = cur;
            }
            matched++;
        }
    }

    return matched;
}

int list_append(DList *list, const StudentRecord *rec) {
    DNode *node;

    if (list == NULL || rec == NULL) {
        return LIST_ERR_INVALID;
    }

    if (record_validate(rec) != LIST_OK) {
        return LIST_ERR_INVALID;
    }

    if (list_find_by_id_course(list, rec->student_id, rec->course) != NULL) {
        return LIST_ERR_DUPLICATE;
    }

    node = (DNode *)list_malloc(sizeof(DNode));
    if (node == NULL) {
        return LIST_ERR_NOMEM;
    }

    node->data = *rec;
    node->prev = list->tail;
    node->next = NULL;

    if (list->tail != NULL) {
        list->tail->next = node;
    } else {
        list->head = node;
    }

    list->tail = node;
    list->size++;
    list->dirty = 1;

    return LIST_OK;
}

int list_delete_node(DList *list, DNode *node) {
    if (list == NULL || node == NULL) {
        return LIST_ERR_INVALID;
    }

    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        list->head = node->next;
    }

    if (node->next != NULL) {
        node->next->prev = node->prev;
    } else {
        list->tail = node->prev;
    }

    free(node);
    if (list->size > 0) {
        list->size--;
    }
    list->dirty = 1;

    return LIST_OK;
}

void list_print_table(const DList *list) {
    const DNode *cur;

    if (list == NULL) {
        printf("[错误] 列表为空。\n");
        return;
    }

    if (list->size == 0) {
        printf("当前无记录。\n");
        return;
    }

    printf("+----+----------------------+----------------------+----------------------+--------+\n");
    printf("| #  | 学号                 | 姓名                 | 课程                 | 成绩   |\n");
    printf("+----+----------------------+----------------------+----------------------+--------+\n");

    {
        size_t idx = 1;
        for (cur = list->head; cur != NULL; cur = cur->next) {
            printf("| %-2zu | %-20s | %-20s | %-20s | %6.2f |\n",
                   idx,
                   cur->data.student_id,
                   cur->data.name,
                   cur->data.course,
                   cur->data.score);
            idx++;
        }
    }

    printf("+----+----------------------+----------------------+----------------------+--------+\n");
    printf("总记录数: %zu\n", list->size);
}
