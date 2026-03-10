#ifndef JOKELAOS_KERNEL_RAMFS_H
#define JOKELAOS_KERNEL_RAMFS_H

#include <stdint.h>

#define RAMFS_MAX_FILES  32
#define RAMFS_NAME_MAX   28

typedef struct {
    char     name[RAMFS_NAME_MAX];
    uint8_t *data;
    uint32_t size;
} ramfs_file_t;

void            ramfs_init(void);
int             ramfs_create(const char *name, const uint8_t *data, uint32_t size);
ramfs_file_t   *ramfs_find(const char *name);
int             ramfs_list(const char **names, int max);

#endif
