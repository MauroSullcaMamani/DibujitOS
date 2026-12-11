#include "sched.h"
#include "shell_help.h"
#include "vfs.h"

void nyan_run(void);

static char *next_arg(char *line)
{
    while (*line && *line != ' ')
        ++line;
    if (*line)
        *line++ = 0;
    while (*line == ' ')
        ++line;
    return line;
}

static void status(long code)
{
    if (code < 0) {
        puts("error ");
        print_uint((uint64_t)-code);
        puts("\n");
    }
}

static void cat(const char *path)
{
    int fd = vfs_open(path, 0);
    if (fd < 0) {
        status(fd);
        return;
    }
    unsigned char bytes[128];
    long size;
    while ((size = vfs_read(fd, bytes, sizeof(bytes))) > 0)
        for (long i = 0; i < size; ++i)
            serial_put((char)bytes[i]);
    status(size);
    serial_put('\n');
    (void)vfs_close(fd);
}

static void top(void)
{
    puts("\x1b[2J\x1b[H");
    while (serial_get() < 0) {
        puts("\x1b[H\x1b[J");
        puts("DibujitOS · pulsa una tecla para salir\n\n");
        sched_command("cpuinfo");
        mm_info();
        sched_command("ps");
        uint64_t start = sched_ticks(0);
        while (sched_ticks(0) - start < 35) {
            telemetry_flush();
            if (serial_get() >= 0)
                return;
            halt_cpu();
        }
    }
}

static void run(char *line)
{
    while (*line == ' ')
        ++line;
    char *end = line;
    while (*end && *end != ' ')
        ++end;
    char separator = *end;
    *end = 0;
    char *argument = end + (separator != 0);
    while (*argument == ' ')
        ++argument;
    if (strcmp(line, "write") != 0) {
        char *last = argument + strlen(argument);
        while (last > argument && last[-1] == ' ')
            *--last = 0;
        if (!*argument)
            separator = 0;
    }
    bool handled = shell_help(line, argument);
    *end = separator;
    if (handled)
        return;

    if (strcmp(line, "CSergio") == 0) {
        nyan_run();
        return;
    }
    if (sched_command(line) || sync_command(line))
        return;
    char *path = next_arg(line);
    if (strcmp(line, "sysinfo") == 0) {
        puts("DibujitOS x86-64\n");
        sched_command("cpuinfo");
        mm_info();
    } else if (strcmp(line, "dmesg") == 0) {
        puts("Consola inicializada, scheduler activo\n");
        sched_command("cpuinfo");
    } else if (strcmp(line, "meminfo") == 0 || strcmp(line, "pages") == 0)
        mm_info();
    else if (strcmp(line, "memtest") == 0)
        puts(mm_test() ? "PASS memory\n" : "FAIL memory\n");
    else if (strcmp(line, "swapstat") == 0)
        swap_info();
    else if (strcmp(line, "swapbench") == 0)
        puts(swap_bench() ? "PASS swapbench\n" : "FAIL swapbench\n");
    else if (strcmp(line, "swaptest") == 0)
        puts(swap_test() ? "PASS swap\n" : "FAIL swap\n");
    else if (strcmp(line, "segtest") == 0)
        puts(segment_test() ? "PASS segments\n" : "FAIL segments\n");
    else if (strcmp(line, "userfault") == 0)
        puts(user_fault_test() ? "PASS user fault\n" : "FAIL user fault\n");
    else if (strcmp(line, "ring3") == 0)
        puts(user_test() ? "PASS ring3\n" : "FAIL ring3\n");
    else if (strcmp(line, "ls") == 0)
        status(vfs_list(*path ? path : "."));
    else if (strcmp(line, "pwd") == 0)
        vfs_pwd();
    else if (strcmp(line, "cd") == 0)
        status(vfs_chdir(*path ? path : "/"));
    else if (strcmp(line, "mkdir") == 0)
        status(vfs_mkdir(path));
    else if (strcmp(line, "rm") == 0)
        status(vfs_remove(path));
    else if (strcmp(line, "stat") == 0)
        status(vfs_stat(path));
    else if (strcmp(line, "cat") == 0)
        cat(path);
    else if (strcmp(line, "touch") == 0 || strcmp(line, "write") == 0) {
        bool write = strcmp(line, "write") == 0;
        char *data = next_arg(path);
        int fd = vfs_open(path, VFS_CREATE | (write ? VFS_WRITE | VFS_TRUNCATE : 0));
        if (fd >= 0) {
            if (write)
                status(vfs_write(fd, data, strlen(data)));
            (void)vfs_close(fd);
        } else {
            status(fd);
        }
    } else if (strcmp(line, "top") == 0) {
        top();
    } else if (strcmp(line, "shutdown") == 0) {
        out8(0xf4, 0x10);
    } else if (strcmp(line, "reboot") == 0) {
        out8(0x64, 0xfe);
    } else if (*line) {
        puts("comando desconocido\n");
    }
}

void shell_run(void)
{
    char line[256];
    size_t size = 0;
    bool cr = false;
    puts("Escribe help para ver los comandos. Usa Tab para completar.\n");
    puts("dibujitos> ");
    for (;;) {
        telemetry_flush();
        int key = serial_get();
        if (key < 0) {
            sched_yield();
            halt_cpu();
            continue;
        }
        if (key == '\n' && cr) {
            cr = false;
            continue;
        }
        cr = key == '\r';
        if (key == '\r' || key == '\n') {
            puts("\n");
            line[size] = 0;
            run(line);
            size = 0;
            puts("dibujitos> ");
        } else if (key == '\t') {
            shell_complete(line, &size, sizeof(line));
        } else if ((key == 8 || key == 127) && size) {
            --size;
            puts("\b \b");
        } else if (key >= 32 && key != 127 && size + 1 < sizeof(line)) {
            line[size++] = (char)key;
            serial_put((char)key);
        }
    }
}
