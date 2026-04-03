#ifndef FS_H
#define FS_H

#include <stdint.h>
#include <stddef.h>

#define FS_MAX_FILES  16
#define FS_MAX_NAME   32

typedef struct {
    char        name[FS_MAX_NAME];
    const char *data;
    uint32_t    size;
} fs_file_t;

void        fs_init(void);
int         fs_list(char names[][FS_MAX_NAME], int max);  /* returns count */
const char *fs_read(const char *name, uint32_t *size_out);
int         fs_exists(const char *name);

#endif /* FS_H */
