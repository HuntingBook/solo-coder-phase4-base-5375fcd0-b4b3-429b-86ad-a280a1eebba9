#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sort.h"
#include "stats.h"
#include "storage.h"

#define INPUT_BUF_SIZE 256

static int read_line(char *buf, size_t size) {
    size_t len;

    if (buf == NULL || size == 0) {
        return 0;
    }

    if (fgets(buf, (int)size, stdin) == NULL) {
        return 0;
    }

    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    str_trim_inplace(buf);
    return 1;
}

static int prompt_nonempty_string(const char *label, char *out, size_t cap) {
    char buf[INPUT_BUF_SIZE];

    while (1) {
        printf("%s", label);
        if (!read_line(buf, sizeof(buf))) {
            return 0;
        }

        if (strlen(buf) == 0) {
            printf("输入不能为空，请重试。\n");
            continue;
        }

        if (strlen(buf) >= cap) {
            printf("输入过长（最大 %zu），请重试。\n", cap - 1);
            continue;
        }

        strcpy(out, buf);
        return 1;
    }
}

static int prompt_score(double *out_score) {
    char buf[INPUT_BUF_SIZE];

    while (1) {
        char *endptr;
        double score;

        printf("请输入成绩 [0,100]: ");
        if (!read_line(buf, sizeof(buf))) {
            return 0;
        }

        if (buf[0] == '\0') {
            printf("输入不能为空，请重试。\n");
            continue;
        }

        score = strtod(buf, &endptr);
        if (endptr == buf || *endptr != '\0') {
            printf("成绩格式非法，请输入数字。\n");
            continue;
        }
        if (score < 0.0 || score > 100.0) {
            printf("成绩范围必须在 [0,100]。\n");
            continue;
        }

        *out_score = score;
        return 1;
    }
}

static int prompt_menu_choice(int *out_choice) {
    char buf[INPUT_BUF_SIZE];
    char *endptr;
    long val;

    printf("\n请选择操作: ");
    if (!read_line(buf, sizeof(buf))) {
        return 0;
    }

    if (buf[0] == '\0') {
        return -1;
    }

    val = strtol(buf, &endptr, 10);
    if (endptr == buf || *endptr != '\0') {
        return -1;
    }

    *out_choice = (int)val;
    return 1;
}

static void print_menu(void) {
    printf("\n========== 学生成绩管理系统 =========="
           "\n1.  加载数据（替换）"
           "\n2.  添加记录"
           "\n3.  删除记录（按学号后选课程）"
           "\n4.  修改成绩（按学号后选课程）"
           "\n5.  查询记录（按学号）"
           "\n6.  查询记录（按姓名）"
           "\n7.  显示全部记录"
           "\n8.  按学号排序（直接插入）"
           "\n9.  按成绩排序（快速排序降序）"
           "\n10. 统计分析"
           "\n11. 保存数据"
           "\n12. 排序性能测试"
           "\n13. 从 CSV 导入并预览"
           "\n0.  退出"
           "\n======================================\n");
}

static DNode **alloc_match_buffer(const DList *list) {
    size_t cap;
    DNode **buf;

    if (list == NULL) {
        return NULL;
    }

    cap = (list->size == 0) ? 1 : list->size;
    buf = (DNode **)calloc(cap, sizeof(DNode *));
    return buf;
}

static void print_matches_table(DNode **matches, size_t count) {
    size_t i;

    if (count == 0) {
        printf("未找到匹配记录。\n");
        return;
    }

    printf("+----+----------------------+----------------------+----------------------+--------+\n");
    printf("| #  | 学号                 | 姓名                 | 课程                 | 成绩   |\n");
    printf("+----+----------------------+----------------------+----------------------+--------+\n");
    for (i = 0; i < count; ++i) {
        printf("| %-2zu | %-20s | %-20s | %-20s | %6.2f |\n",
               i + 1,
               matches[i]->data.student_id,
               matches[i]->data.name,
               matches[i]->data.course,
               matches[i]->data.score);
    }
    printf("+----+----------------------+----------------------+----------------------+--------+\n");
}

static size_t prompt_select_index(size_t max_idx) {
    char buf[INPUT_BUF_SIZE];

    while (1) {
        char *endptr;
        long idx;

        printf("请选择序号 [1-%zu]（0取消）: ", max_idx);
        if (!read_line(buf, sizeof(buf))) {
            return 0;
        }

        idx = strtol(buf, &endptr, 10);
        if (endptr == buf || *endptr != '\0') {
            printf("输入非法，请输入整数。\n");
            continue;
        }

        if (idx == 0) {
            return 0;
        }

        if (idx < 1 || (size_t)idx > max_idx) {
            printf("超出范围，请重试。\n");
            continue;
        }

        return (size_t)idx;
    }
}

static void load_data_ui(DList *list, const char *path) {
    size_t ok_cnt = 0;
    size_t bad_cnt = 0;
    int rc;

    list_destroy(list);
    list_init(list);

    rc = load_from_file(list, path, &ok_cnt, &bad_cnt);
    if (rc == STORAGE_ERR_NOT_FOUND) {
        printf("[提示] 文件 %s 不存在，已创建空链表。\n", path);
        list->dirty = 0;
        return;
    }

    if (rc != STORAGE_OK) {
        printf("[错误] 加载失败（错误码 %d）。\n", rc);
        return;
    }

    list->dirty = 0;
    printf("加载完成：成功 %zu 条，忽略/失败 %zu 条。\n", ok_cnt, bad_cnt);
}

static void add_record_ui(DList *list) {
    StudentRecord rec;

    memset(&rec, 0, sizeof(rec));

    while (1) {
        if (!prompt_nonempty_string("请输入学号: ", rec.student_id, sizeof(rec.student_id))) {
            return;
        }
        if (!student_id_is_valid(rec.student_id)) {
            printf("学号必须为 1~20 位数字。\n");
            continue;
        }
        break;
    }

    if (!prompt_nonempty_string("请输入姓名: ", rec.name, sizeof(rec.name))) {
        return;
    }
    if (!prompt_nonempty_string("请输入课程名称: ", rec.course, sizeof(rec.course))) {
        return;
    }
    if (!prompt_score(&rec.score)) {
        return;
    }

    {
        int rc = list_append(list, &rec);
        if (rc == LIST_ERR_DUPLICATE) {
            printf("[提示] 学号+课程已存在，添加失败。\n");
        } else if (rc == LIST_ERR_NOMEM) {
            printf("[错误] 内存不足，添加失败。\n");
        } else if (rc != LIST_OK) {
            printf("[错误] 输入数据非法，添加失败。\n");
        } else {
            printf("添加成功。\n");
        }
    }
}

static void delete_record_ui(DList *list) {
    char id[STUDENT_ID_MAX_LEN + 1];
    DNode **matches;
    size_t count;
    size_t idx;

    if (list->size == 0) {
        printf("当前无记录。\n");
        return;
    }

    if (!prompt_nonempty_string("请输入要删除的学号: ", id, sizeof(id))) {
        return;
    }

    matches = alloc_match_buffer(list);
    if (matches == NULL) {
        printf("[错误] 内存不足。\n");
        return;
    }

    count = list_find_all_by_id(list, id, matches, list->size);
    if (count == 0) {
        printf("未找到该学号记录。\n");
        free(matches);
        return;
    }

    print_matches_table(matches, count);
    idx = prompt_select_index(count);
    if (idx == 0) {
        printf("已取消删除。\n");
        free(matches);
        return;
    }

    if (list_delete_node(list, matches[idx - 1]) == LIST_OK) {
        printf("删除成功。\n");
    } else {
        printf("[错误] 删除失败。\n");
    }

    free(matches);
}

static void update_score_ui(DList *list) {
    char id[STUDENT_ID_MAX_LEN + 1];
    DNode **matches;
    size_t count;
    size_t idx;
    double new_score;

    if (list->size == 0) {
        printf("当前无记录。\n");
        return;
    }

    if (!prompt_nonempty_string("请输入要修改成绩的学号: ", id, sizeof(id))) {
        return;
    }

    matches = alloc_match_buffer(list);
    if (matches == NULL) {
        printf("[错误] 内存不足。\n");
        return;
    }

    count = list_find_all_by_id(list, id, matches, list->size);
    if (count == 0) {
        printf("未找到该学号记录。\n");
        free(matches);
        return;
    }

    print_matches_table(matches, count);
    idx = prompt_select_index(count);
    if (idx == 0) {
        printf("已取消修改。\n");
        free(matches);
        return;
    }

    if (!prompt_score(&new_score)) {
        free(matches);
        return;
    }

    matches[idx - 1]->data.score = new_score;
    list->dirty = 1;
    printf("成绩修改成功。\n");

    free(matches);
}

static void query_by_id_ui(DList *list) {
    char id[STUDENT_ID_MAX_LEN + 1];
    DNode **matches;
    size_t count;

    if (!prompt_nonempty_string("请输入学号: ", id, sizeof(id))) {
        return;
    }

    matches = alloc_match_buffer(list);
    if (matches == NULL) {
        printf("[错误] 内存不足。\n");
        return;
    }

    count = list_find_all_by_id(list, id, matches, list->size);
    print_matches_table(matches, count);
    free(matches);
}

static void query_by_name_ui(DList *list) {
    char name[NAME_MAX_LEN + 1];
    DNode **matches;
    size_t count;

    if (!prompt_nonempty_string("请输入姓名: ", name, sizeof(name))) {
        return;
    }

    matches = alloc_match_buffer(list);
    if (matches == NULL) {
        printf("[错误] 内存不足。\n");
        return;
    }

    count = list_find_all_by_name(list, name, matches, list->size);
    print_matches_table(matches, count);
    free(matches);
}

static void save_data_ui(DList *list, const char *path) {
    int rc = save_to_file(list, path);

    if (rc != STORAGE_OK) {
        printf("[错误] 保存失败（错误码 %d）。\n", rc);
        return;
    }

    list->dirty = 0;
    printf("保存成功，文件: %s\n", path);
}

static void import_csv_ui(DList *list) {
    char path[INPUT_BUF_SIZE];
    ImportPreview preview;
    int rc;

    printf("=== 从 CSV 导入并预览 ===\n");
    printf("请输入要导入的 CSV 文件路径: ");
    if (!read_line(path, sizeof(path))) {
        return;
    }

    if (strlen(path) == 0) {
        printf("已取消导入。\n");
        return;
    }

    import_preview_init(&preview);
    rc = preview_import_file(&preview, list, path);

    if (rc == STORAGE_ERR_NOT_FOUND) {
        printf("[错误] 文件 %s 不存在。\n", path);
        import_preview_destroy(&preview);
        return;
    }

    if (rc == STORAGE_ERR_IO) {
        printf("[错误] 无法读取文件 %s。\n", path);
        import_preview_destroy(&preview);
        return;
    }

    if (rc == STORAGE_ERR_NOMEM) {
        printf("[错误] 内存不足，预览失败。\n");
        import_preview_destroy(&preview);
        return;
    }

    if (rc != STORAGE_OK) {
        printf("[错误] 预览失败（错误码 %d）。\n", rc);
        import_preview_destroy(&preview);
        return;
    }

    printf("\n========== 导入预览结果 ==========\n");
    printf("有效记录（可导入）: %zu 条\n", preview.valid_count);
    printf("重复记录（跳过）: %zu 条\n", preview.duplicate_count);
    printf("非法记录（跳过）: %zu 条\n", preview.invalid_count);
    printf("==================================\n");

    if (preview.valid_count == 0) {
        printf("\n[提示] 没有可导入的有效记录。\n");
        import_preview_destroy(&preview);
        return;
    }

    {
        char confirm[INPUT_BUF_SIZE];
        size_t imported = 0;

        while (1) {
            printf("\n是否确认导入 %zu 条有效记录？(y/n): ", preview.valid_count);
            if (!read_line(confirm, sizeof(confirm))) {
                import_preview_destroy(&preview);
                return;
            }

            if (strcmp(confirm, "y") == 0 || strcmp(confirm, "Y") == 0) {
                break;
            }

            if (strcmp(confirm, "n") == 0 || strcmp(confirm, "N") == 0) {
                printf("已取消导入。\n");
                import_preview_destroy(&preview);
                return;
            }

            printf("请输入 y(确认) 或 n(取消)。\n");
        }

        rc = commit_import_records(list, &preview, &imported);
        import_preview_destroy(&preview);

        if (rc != STORAGE_OK) {
            printf("[错误] 导入失败（错误码 %d）。\n", rc);
            return;
        }

        printf("导入完成！成功导入 %zu 条记录。\n", imported);
    }
}

static int confirm_save_on_exit(DList *list, const char *path) {
    char buf[INPUT_BUF_SIZE];

    if (list->dirty == 0) {
        return 1;
    }

    while (1) {
        printf("存在未保存数据，是否保存后退出？(y/n/c): ");
        if (!read_line(buf, sizeof(buf))) {
            return 0;
        }

        if (strcmp(buf, "y") == 0 || strcmp(buf, "Y") == 0) {
            save_data_ui(list, path);
            return 1;
        }
        if (strcmp(buf, "n") == 0 || strcmp(buf, "N") == 0) {
            return 1;
        }
        if (strcmp(buf, "c") == 0 || strcmp(buf, "C") == 0) {
            return 0;
        }

        printf("请输入 y(保存并退出) / n(直接退出) / c(取消退出)。\n");
    }
}

void run_cli(DList *list, const char *default_file) {
    int choice;

    if (list == NULL || default_file == NULL) {
        return;
    }

    load_data_ui(list, default_file);

    while (1) {
        int rc;

        print_menu();
        rc = prompt_menu_choice(&choice);
        if (rc == 0) {
            printf("输入结束，程序退出。\n");
            break;
        }
        if (rc < 0) {
            printf("菜单输入非法，请输入数字。\n");
            continue;
        }

        switch (choice) {
            case 1:
                load_data_ui(list, default_file);
                break;
            case 2:
                add_record_ui(list);
                break;
            case 3:
                delete_record_ui(list);
                break;
            case 4:
                update_score_ui(list);
                break;
            case 5:
                query_by_id_ui(list);
                break;
            case 6:
                query_by_name_ui(list);
                break;
            case 7:
                list_print_table(list);
                break;
            case 8:
                sort_by_id_insertion(list);
                printf("已按学号升序排序（直接插入排序）。\n");
                break;
            case 9:
                sort_by_score_quick_desc(list);
                printf("已按成绩降序排序（快速排序）。\n");
                break;
            case 10:
                print_stats_report(list);
                break;
            case 11:
                save_data_ui(list, default_file);
                break;
            case 12:
                sort_benchmark_report();
                break;
            case 13:
                import_csv_ui(list);
                break;
            case 0:
                if (confirm_save_on_exit(list, default_file)) {
                    printf("程序已退出。\n");
                    return;
                }
                break;
            default:
                printf("无效选项，请重试。\n");
                break;
        }
    }
}
