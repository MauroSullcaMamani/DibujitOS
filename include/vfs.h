#ifndef DIBUJITOS_VFS_H
#define DIBUJITOS_VFS_H
#include "kernel.h"

enum { VFS_CREATE = 1, VFS_TRUNCATE = 2, VFS_WRITE = 4 };
void vfs_init(void);
int vfs_open(const char *path, int flags);
long vfs_read(int fd, void *buffer, size_t size);
long vfs_write(int fd, const void *buffer, size_t size);
int vfs_close(int fd);
int vfs_mkdir(const char *path);
int vfs_remove(const char *path);
int vfs_chdir(const char *path);
int vfs_list(const char *path);
int vfs_stat(const char *path);
void vfs_pwd(void);
void shell_run(void);
void telemetry_flush(void);

#endif
