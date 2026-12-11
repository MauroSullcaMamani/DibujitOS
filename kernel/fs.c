#include "vfs.h"
#include "sched.h"

enum { NODES = 64, NAME = 31, DATA_LIMIT = 4096, HANDLES = 16 };
enum type { NONE, DIR, FILE, PROC };
enum { ERR_INVAL = -22, ERR_NOENT = -2, ERR_EXIST = -17, ERR_NOSPC = -28,
       ERR_NOTDIR = -20, ERR_ISDIR = -21, ERR_BUSY = -16, ERR_PERM = -13 };

struct vnode {
    enum type type;
    unsigned parent, opens;
    char name[NAME + 1];
    unsigned char *data;
    size_t size;
};
struct descriptor {
    int node, flags;
    size_t offset;
    char *snapshot;
    size_t size;
};

static struct vnode nodes[NODES];
static struct descriptor handles[HANDLES];
static unsigned cwd;
static unsigned fs_lock;

static int child(unsigned parent, const char *name)
{
    for (unsigned i = 1; i < NODES; ++i)
        if (nodes[i].type && nodes[i].parent == parent && strcmp(nodes[i].name, name) == 0)
            return (int)i;
    return ERR_NOENT;
}

static int resolve(const char *path, char *last)
{
    if (!path || strlen(path) > 255)
        return ERR_INVAL;
    int node = *path == '/' ? 0 : (int)cwd;
    while (*path == '/')
        ++path;
    if (last)
        *last = 0;
    while (*path) {
        if (nodes[node].type != DIR)
            return ERR_NOTDIR;
        char name[NAME + 1];
        size_t n = 0;
        while (*path && *path != '/') {
            if (n == NAME)
                return ERR_INVAL;
            name[n++] = *path++;
        }
        name[n] = 0;
        bool requires_directory = (*path == '/');
        while (*path == '/')
            ++path;
        if (last && !*path) {
            if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
                return ERR_INVAL;
            memcpy(last, name, n + 1);
            return node;
        }
        if (strcmp(name, "..") == 0)
            node = (int)nodes[node].parent;
        else if (strcmp(name, ".") != 0)
            node = child((unsigned)node, name);
        if (node < 0)
            return node;
        if (requires_directory && nodes[node].type != DIR)
            return ERR_NOTDIR;
    }
    return node;
}

static int create(const char *path, enum type type)
{
    size_t length = strlen(path);
    if (type == FILE && length && path[length - 1] == '/')
        return ERR_NOTDIR;
    char name[NAME + 1];
    int parent = resolve(path, name);
    if (parent < 0)
        return parent;
    if (!name[0] || nodes[parent].type != DIR)
        return ERR_INVAL;
    size_t length_absolute = strlen(name) + 1;
    for (unsigned node = (unsigned)parent; node; node = nodes[node].parent)
        length_absolute += strlen(nodes[node].name) + 1;
    if (length_absolute > 255)
        return ERR_INVAL;
    if (parent == 1 && type != PROC)
        return ERR_PERM;
    if (child((unsigned)parent, name) >= 0)
        return ERR_EXIST;
    for (unsigned i = 1; i < NODES; ++i)
        if (!nodes[i].type) {
            nodes[i] = (struct vnode){.type = type, .parent = (unsigned)parent};
            memcpy(nodes[i].name, name, strlen(name) + 1);
            return (int)i;
        }
    return ERR_NOSPC;
}

void vfs_init(void)
{
    nodes[0].type = DIR;
    (void)create("/proc", DIR);
    (void)create("/proc/cpuinfo", PROC);
    (void)create("/proc/meminfo", PROC);
    (void)create("/proc/processes", PROC);
}

static void append(char *buf, size_t *size, const char *line)
{
    size_t length = strlen(line);
    if (*size + length < DATA_LIMIT) {
        memcpy(buf + *size, line, length);
        *size += length;
    }
}

static void number(char *buf, size_t *size, uint64_t value)
{
    char digits[21] = {0};
    unsigned position = 20;
    do {
        digits[--position] = '0' + value % 10;
        value /= 10;
    } while (value);
    append(buf, size, digits + position);
}

static size_t proc_snapshot(unsigned node, char *buffer)
{
    size_t size = 0;
    if (strcmp(nodes[node].name, "cpuinfo") == 0) {
        for (unsigned i = 0; i < sched_online(); ++i) {
            append(buffer, &size, "cpu ");
            number(buffer, &size, i);
            append(buffer, &size, " ticks=");
            number(buffer, &size, sched_ticks(i));
            append(buffer, &size, "\n");
        }
    } else if (strcmp(nodes[node].name, "processes") == 0) {
        struct thread_view view[48];
        size_t count = sched_snapshot(view, 48);
        for (size_t i = 0; i < count; ++i) {
            number(buffer, &size, view[i].pid);
            append(buffer, &size, " ");
            number(buffer, &size, view[i].tid);
            append(buffer, &size, " ");
            append(buffer, &size, view[i].name);
            append(buffer, &size, "\n");
        }
    } else {
        uint64_t total, free;
        mm_snapshot(&total, &free);
        append(buffer, &size, "frames total=");
        number(buffer, &size, total);
        append(buffer, &size, " free=");
        number(buffer, &size, free);
        append(buffer, &size, "\n");
    }
    return size;
}

int vfs_open(const char *path, int flags)
{
    uint64_t irq = spin_lock(&fs_lock);
    int fd = ERR_NOSPC;
    for (unsigned i = 0; i < HANDLES; ++i)
        if (!handles[i].node) {
            fd = (int)i;
            break;
        }
    if (fd >= 0) {
        int node = resolve(path, NULL);
        if (node == ERR_NOENT && (flags & VFS_CREATE))
            node = create(path, FILE);
        if (node < 0)
            fd = node;
        else if (nodes[node].type == DIR)
            fd = ERR_ISDIR;
        else if (nodes[node].type == PROC && flags)
            fd = ERR_PERM;
        else {
            struct descriptor file = {.node = node, .flags = flags};
            if (nodes[node].type == PROC) {
                file.snapshot = kmalloc(DATA_LIMIT);
                if (!file.snapshot)
                    fd = ERR_NOSPC;
                else
                    file.size = proc_snapshot((unsigned)node, file.snapshot);
            }
            if (fd >= 0) {
                if (flags & VFS_TRUNCATE)
                    nodes[node].size = 0;
                handles[fd] = file;
                ++nodes[node].opens;
            }
        }
    }
    spin_unlock(&fs_lock, irq);
    return fd;
}

long vfs_read(int fd, void *buffer, size_t size)
{
    if (fd < 0 || fd >= HANDLES || !buffer)
        return ERR_INVAL;
    uint64_t irq = spin_lock(&fs_lock);
    struct descriptor *file = &handles[fd];
    long result = ERR_INVAL;
    if (file->node) {
        struct vnode *node = &nodes[file->node];
        const void *source = file->snapshot ? (void *)file->snapshot : node->data;
        size_t length = file->snapshot ? file->size : node->size;
        size_t remaining = file->offset < length ? length - file->offset : 0;
        size_t count = size < remaining ? size : remaining;
        if (count) {
            memcpy(buffer, (const unsigned char *)source + file->offset, count);
            file->offset += count;
        }
        result = (long)count;
    }
    spin_unlock(&fs_lock, irq);
    return result;
}

long vfs_write(int fd, const void *buffer, size_t size)
{
    if (fd < 0 || fd >= HANDLES || !buffer)
        return ERR_INVAL;
    uint64_t irq = spin_lock(&fs_lock);
    struct descriptor *file = &handles[fd];
    long result = ERR_INVAL;
    if (file->node && (file->flags & VFS_WRITE) && size <= DATA_LIMIT - file->offset) {
        struct vnode *node = &nodes[file->node];
        if (!node->data)
            node->data = kmalloc(DATA_LIMIT);
        result = ERR_NOSPC;
        if (node->data) {
            if (size && file->offset > node->size)
                memset(node->data + node->size, 0, file->offset - node->size);
            memcpy(node->data + file->offset, buffer, size);
            file->offset += size;
            if (size && file->offset > node->size)
                node->size = file->offset;
            result = (long)size;
        }
    }
    spin_unlock(&fs_lock, irq);
    return result;
}

int vfs_close(int fd)
{
    if (fd < 0 || fd >= HANDLES)
        return ERR_INVAL;
    uint64_t irq = spin_lock(&fs_lock);
    int result = ERR_INVAL;
    if (handles[fd].node) {
        --nodes[handles[fd].node].opens;
        kfree(handles[fd].snapshot);
        handles[fd] = (struct descriptor){0};
        result = 0;
    }
    spin_unlock(&fs_lock, irq);
    return result;
}

int vfs_mkdir(const char *path)
{
    uint64_t irq = spin_lock(&fs_lock);
    int result = create(path, DIR);
    spin_unlock(&fs_lock, irq);
    return result < 0 ? result : 0;
}

int vfs_chdir(const char *path)
{
    uint64_t irq = spin_lock(&fs_lock);
    int result = resolve(path, NULL);
    if (result >= 0) {
        if (nodes[result].type == DIR)
            cwd = (unsigned)result;
        else
            result = ERR_NOTDIR;
    }
    spin_unlock(&fs_lock, irq);
    return result < 0 ? result : 0;
}

int vfs_remove(const char *path)
{
    uint64_t irq = spin_lock(&fs_lock);
    int index = resolve(path, NULL);
    if (index >= 0) {
        struct vnode *node = &nodes[index];
        if (index <= 1 || node->type == PROC)
            index = ERR_PERM;
        else if (node->opens || (unsigned)index == cwd)
            index = ERR_BUSY;
        else {
            for (unsigned i = 1; i < NODES; ++i)
                if (nodes[i].type && nodes[i].parent == (unsigned)index) {
                    spin_unlock(&fs_lock, irq);
                    return ERR_BUSY;
                }
            kfree(node->data);
            *node = (struct vnode){0};
        }
    }
    spin_unlock(&fs_lock, irq);
    return index < 0 ? index : 0;
}

int vfs_list(const char *path)
{
    char entries[NODES][NAME + 1];
    size_t items = 0;
    uint64_t irq = spin_lock(&fs_lock);
    int parent = resolve(path, NULL);
    if (parent >= 0) {
        if (nodes[parent].type != DIR)
            parent = ERR_NOTDIR;
        else
            for (unsigned i = 1; i < NODES; ++i)
                if (nodes[i].type && nodes[i].parent == (unsigned)parent)
                    memcpy(entries[items++], nodes[i].name, NAME + 1);
    }
    spin_unlock(&fs_lock, irq);
    for (size_t i = 0; i < items; ++i) {
        puts(entries[i]);
        puts("\n");
    }
    return parent < 0 ? parent : 0;
}

int vfs_stat(const char *path)
{
    uint64_t irq = spin_lock(&fs_lock);
    int index = resolve(path, NULL);
    enum type type = index >= 0 ? nodes[index].type : NONE;
    size_t size = index >= 0 ? nodes[index].size : 0;
    spin_unlock(&fs_lock, irq);
    if (index < 0)
        return index;
    if (type == DIR)
        puts("directory\n");
    else if (type == PROC)
        puts("proc read-only; size determined on open\n");
    else {
        puts("file bytes=");
        print_uint(size);
        puts("\n");
    }
    return 0;
}

void vfs_pwd(void)
{
    char path[256] = {0};
    size_t offset = sizeof(path) - 1;
    uint64_t irq = spin_lock(&fs_lock);
    for (unsigned node = cwd; node; node = nodes[node].parent) {
        size_t length = strlen(nodes[node].name);
        offset -= length;
        memcpy(path + offset, nodes[node].name, length);
        path[--offset] = '/';
    }
    spin_unlock(&fs_lock, irq);
    puts(path[offset] ? path + offset : "/");
    puts("\n");
}
