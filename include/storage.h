#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>

#include "list.h"

enum {
    STORAGE_OK = 0,
    STORAGE_ERR_INVALID_ARG = -1,
    STORAGE_ERR_IO = -2,
    STORAGE_ERR_PARSE = -3,
    STORAGE_ERR_NOT_FOUND = -4
};

int load_from_file(DList *list, const char *path, size_t *ok_cnt, size_t *bad_cnt);
int save_to_file(const DList *list, const char *path);

#endif
