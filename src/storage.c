#include "storage.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_csv_record(const char *line_in, StudentRecord *out) {
    char line[512];
    char *token;
    char *fields[4];
    int i;
    char *endptr;
    double score;

    if (line_in == NULL || out == NULL) {
        return STORAGE_ERR_INVALID_ARG;
    }

    if (strlen(line_in) >= sizeof(line)) {
        return STORAGE_ERR_PARSE;
    }

    strcpy(line, line_in);
    str_trim_inplace(line);
    if (line[0] == '\0') {
        return STORAGE_ERR_PARSE;
    }

    token = strtok(line, ",");
    for (i = 0; i < 4; ++i) {
        if (token == NULL) {
            return STORAGE_ERR_PARSE;
        }
        str_trim_inplace(token);
        fields[i] = token;
        token = strtok(NULL, ",");
    }

    if (token != NULL) {
        return STORAGE_ERR_PARSE;
    }

    if (strlen(fields[0]) > STUDENT_ID_MAX_LEN || strlen(fields[1]) > NAME_MAX_LEN ||
        strlen(fields[2]) > COURSE_MAX_LEN) {
        return STORAGE_ERR_PARSE;
    }

    memset(out, 0, sizeof(*out));
    strcpy(out->student_id, fields[0]);
    strcpy(out->name, fields[1]);
    strcpy(out->course, fields[2]);

    errno = 0;
    score = strtod(fields[3], &endptr);
    if (errno != 0 || endptr == fields[3] || *endptr != '\0') {
        return STORAGE_ERR_PARSE;
    }
    out->score = score;

    if (record_validate(out) != LIST_OK) {
        return STORAGE_ERR_PARSE;
    }

    return STORAGE_OK;
}

int load_from_file(DList *list, const char *path, size_t *ok_cnt, size_t *bad_cnt) {
    FILE *fp;
    char line[512];
    size_t ok = 0;
    size_t bad = 0;
    size_t line_no = 0;

    if (list == NULL || path == NULL) {
        return STORAGE_ERR_INVALID_ARG;
    }

    fp = fopen(path, "r");
    if (fp == NULL) {
        if (errno == ENOENT) {
            return STORAGE_ERR_NOT_FOUND;
        }
        return STORAGE_ERR_IO;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        StudentRecord rec;
        size_t len;
        int parse_rc;
        int append_rc;

        line_no++;
        len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }

        str_trim_inplace(line);
        if (line[0] == '\0') {
            continue;
        }

        if (line_no == 1 && strcmp(line, "student_id,name,course,score") == 0) {
            continue;
        }

        parse_rc = parse_csv_record(line, &rec);
        if (parse_rc != STORAGE_OK) {
            bad++;
            continue;
        }

        append_rc = list_append(list, &rec);
        if (append_rc == LIST_OK) {
            ok++;
        } else {
            bad++;
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        return STORAGE_ERR_IO;
    }

    fclose(fp);

    if (ok_cnt != NULL) {
        *ok_cnt = ok;
    }
    if (bad_cnt != NULL) {
        *bad_cnt = bad;
    }

    return STORAGE_OK;
}

int save_to_file(const DList *list, const char *path) {
    FILE *fp;
    const DNode *cur;
    char tmp_path[512];

    if (list == NULL || path == NULL) {
        return STORAGE_ERR_INVALID_ARG;
    }

    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path) >= (int)sizeof(tmp_path)) {
        return STORAGE_ERR_IO;
    }

    fp = fopen(tmp_path, "w");
    if (fp == NULL) {
        return STORAGE_ERR_IO;
    }

    if (fprintf(fp, "student_id,name,course,score\n") < 0) {
        fclose(fp);
        remove(tmp_path);
        return STORAGE_ERR_IO;
    }

    for (cur = list->head; cur != NULL; cur = cur->next) {
        if (fprintf(fp, "%s,%s,%s,%.2f\n",
                    cur->data.student_id,
                    cur->data.name,
                    cur->data.course,
                    cur->data.score) < 0) {
            fclose(fp);
            remove(tmp_path);
            return STORAGE_ERR_IO;
        }
    }

    if (fclose(fp) != 0) {
        remove(tmp_path);
        return STORAGE_ERR_IO;
    }

    if (rename(tmp_path, path) != 0) {
        remove(tmp_path);
        return STORAGE_ERR_IO;
    }

    return STORAGE_OK;
}

void import_preview_init(ImportPreview *preview) {
    if (preview == NULL) {
        return;
    }
    memset(preview, 0, sizeof(*preview));
}

void import_preview_destroy(ImportPreview *preview) {
    if (preview == NULL) {
        return;
    }
    if (preview->valid_records != NULL) {
        free(preview->valid_records);
        preview->valid_records = NULL;
    }
    preview->valid_capacity = 0;
    preview->valid_count = 0;
    preview->duplicate_count = 0;
    preview->invalid_count = 0;
}

static int preview_ensure_capacity(ImportPreview *preview) {
    size_t new_cap;
    StudentRecord *new_buf;

    if (preview == NULL) {
        return STORAGE_ERR_INVALID_ARG;
    }

    if (preview->valid_count < preview->valid_capacity) {
        return STORAGE_OK;
    }

    new_cap = (preview->valid_capacity == 0) ? 16 : preview->valid_capacity * 2;
    new_buf = (StudentRecord *)realloc(preview->valid_records, new_cap * sizeof(StudentRecord));
    if (new_buf == NULL) {
        return STORAGE_ERR_NOMEM;
    }

    preview->valid_records = new_buf;
    preview->valid_capacity = new_cap;
    return STORAGE_OK;
}

int preview_import_file(ImportPreview *preview, const DList *existing_list, const char *path) {
    FILE *fp;
    char line[512];
    size_t line_no = 0;
    int rc;

    if (preview == NULL || path == NULL) {
        return STORAGE_ERR_INVALID_ARG;
    }

    import_preview_init(preview);

    fp = fopen(path, "r");
    if (fp == NULL) {
        if (errno == ENOENT) {
            return STORAGE_ERR_NOT_FOUND;
        }
        return STORAGE_ERR_IO;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        StudentRecord rec;
        size_t len;
        int parse_rc;

        line_no++;
        len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }

        str_trim_inplace(line);
        if (line[0] == '\0') {
            continue;
        }

        if (line_no == 1 && strcmp(line, "student_id,name,course,score") == 0) {
            continue;
        }

        parse_rc = parse_csv_record(line, &rec);
        if (parse_rc != STORAGE_OK) {
            preview->invalid_count++;
            continue;
        }

        if (existing_list != NULL &&
            list_find_by_id_course((DList *)existing_list, rec.student_id, rec.course) != NULL) {
            preview->duplicate_count++;
            continue;
        }

        {
            size_t i;
            int is_dup_in_import = 0;
            for (i = 0; i < preview->valid_count; ++i) {
                if (strcmp(preview->valid_records[i].student_id, rec.student_id) == 0 &&
                    strcmp(preview->valid_records[i].course, rec.course) == 0) {
                    is_dup_in_import = 1;
                    break;
                }
            }
            if (is_dup_in_import) {
                preview->duplicate_count++;
                continue;
            }
        }

        rc = preview_ensure_capacity(preview);
        if (rc != STORAGE_OK) {
            fclose(fp);
            import_preview_destroy(preview);
            return rc;
        }

        preview->valid_records[preview->valid_count] = rec;
        preview->valid_count++;
    }

    if (ferror(fp)) {
        fclose(fp);
        import_preview_destroy(preview);
        return STORAGE_ERR_IO;
    }

    fclose(fp);
    return STORAGE_OK;
}

int commit_import_records(DList *list, const ImportPreview *preview, size_t *imported_count) {
    size_t i;
    size_t imported = 0;

    if (list == NULL || preview == NULL) {
        return STORAGE_ERR_INVALID_ARG;
    }

    for (i = 0; i < preview->valid_count; ++i) {
        int rc = list_append(list, &preview->valid_records[i]);
        if (rc == LIST_OK) {
            imported++;
        }
    }

    if (imported_count != NULL) {
        *imported_count = imported;
    }

    return STORAGE_OK;
}
