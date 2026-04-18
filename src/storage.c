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
