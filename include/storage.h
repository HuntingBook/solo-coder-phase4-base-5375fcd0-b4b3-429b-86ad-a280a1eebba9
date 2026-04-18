#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>

#include "list.h"

enum {
    STORAGE_OK = 0,
    STORAGE_ERR_INVALID_ARG = -1,
    STORAGE_ERR_IO = -2,
    STORAGE_ERR_PARSE = -3,
    STORAGE_ERR_NOT_FOUND = -4,
    STORAGE_ERR_NOMEM = -5
};

typedef struct {
    StudentRecord *valid_records;
    size_t valid_capacity;
    size_t valid_count;
    size_t duplicate_count;
    size_t invalid_count;
} ImportPreview;

int load_from_file(DList *list, const char *path, size_t *ok_cnt, size_t *bad_cnt);
int save_to_file(const DList *list, const char *path);

int preview_import_file(ImportPreview *preview, const DList *existing_list, const char *path);
void import_preview_init(ImportPreview *preview);
void import_preview_destroy(ImportPreview *preview);
int commit_import_records(DList *list, const ImportPreview *preview, size_t *imported_count);

#endif
