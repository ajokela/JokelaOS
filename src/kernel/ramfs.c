#include "ramfs.h"
#include "mem.h"

static ramfs_file_t files[RAMFS_MAX_FILES];
static int file_count;

static int streq(const char *a, const char *b) {
    while (*a && *b) {
        if (*a++ != *b++)
            return 0;
    }
    return *a == *b;
}

static void strncopy(char *dst, const char *src, int max) {
    int i;
    for (i = 0; i < max - 1 && src[i]; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

void ramfs_init(void) {
    memset(files, 0, sizeof(files));
    file_count = 0;
}

int ramfs_create(const char *name, const uint8_t *data, uint32_t size) {
    if (file_count >= RAMFS_MAX_FILES)
        return -1;

    /* Reject duplicates */
    if (ramfs_find(name))
        return -1;

    ramfs_file_t *f = &files[file_count++];
    strncopy(f->name, name, RAMFS_NAME_MAX);

    /* Allocate and copy data via bump allocator */
    f->data = (uint8_t *)kmalloc(size);
    f->size = size;
    memcpy(f->data, data, size);

    return 0;
}

ramfs_file_t *ramfs_find(const char *name) {
    for (int i = 0; i < file_count; i++) {
        if (streq(files[i].name, name))
            return &files[i];
    }
    return 0;
}

int ramfs_list(const char **names, int max) {
    int n = file_count < max ? file_count : max;
    for (int i = 0; i < n; i++)
        names[i] = files[i].name;
    return n;
}
