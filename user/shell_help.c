#include "shell_help.h"

enum group { GUIDES, SYSTEM, PROCESSES, MEMORY, FILES, SYNC };

struct option {
    const char *name;
    const char *summary;
};

struct command {
    const char *name;
    enum group group;
    const char *syntax;
    const char *summary;
    const struct option *options;
};

static const struct option spawn_options[] = {
    {"short", "Crea una tarea de tres ticks, con prioridad 2."},
    {"long", "Crea una tarea de doce ticks, con prioridad 1. Es el valor por defecto."},
    {NULL, NULL},
};
static const struct option sched_options[] = {
    {"rr", "Round Robin con un quantum de cinco ticks."},
    {"fcfs", "Primero en llegar, primero en ejecutar. Sin expropiación por quantum."},
    {"priority", "Prioridad con aumento gradual durante la espera."},
    {"sjf", "Ejecuta primero la ráfaga más corta entre las tareas listas."},
    {NULL, NULL},
};
static const struct option sync_options[] = {
    {"demo", "Prueba mutex con cuatro workers y semáforos con productor-consumidor."},
    {NULL, NULL},
};
static const struct option deadlock_options[] = {
    {"demo", "Crea el ciclo controlado de dos mutex y muestra el grafo."},
    {"scan", "Muestra las dependencias entre hilos y detecta ciclos."},
    {"recover", "Despierta a una víctima del laboratorio para que libere su recurso."},
    {"order", "Comprueba que se rechaza un orden de adquisición inválido."},
    {NULL, NULL},
};

static const struct command commands[] = {
    {"help", GUIDES, "help [comando]", "Lista los comandos por categoría o abre su ayuda.", NULL},
    {"man", GUIDES, "man [comando]", "Muestra la sintaxis y las opciones del comando.", NULL},
    {"sysinfo", SYSTEM, "sysinfo", "Muestra la versión de arquitectura, CPU y memoria.", NULL},
    {"dmesg", SYSTEM, "dmesg", "Muestra el estado de arranque y el scheduler.", NULL},
    {"cpuinfo", SYSTEM, "cpuinfo", "Muestra las CPU activas y sus ticks de temporizador.", NULL},
    {"shutdown", SYSTEM, "shutdown", "Cierra la máquina virtual QEMU.", NULL},
    {"reboot", SYSTEM, "reboot", "Solicita un reinicio al controlador del sistema.", NULL},
    {"ps", PROCESSES, "ps", "Muestra PID, TID, CPU, estados y tiempos de las tareas.", NULL},
    {"threads", PROCESSES, "threads", "Muestra la misma tabla de hilos y procesos de ps.", NULL},
    {"spawn", PROCESSES, "spawn [short | long]", "Crea una tarea de laboratorio y muestra su TID.", spawn_options},
    {"sched", PROCESSES, "sched [rr | fcfs | priority | sjf]", "Consulta o cambia la política de planificación.", sched_options},
    {"schedbench", PROCESSES, "schedbench", "Compara RR, FCFS, prioridad y SJF con la misma carga.", NULL},
    {"bench", PROCESSES, "bench", "Prueba la concurrencia en CPU, la expropiación RR y el orden FCFS.", NULL},
    {"top", PROCESSES, "top", "Actualiza CPU, memoria y procesos. Pulsa una tecla para salir.", NULL},
    {"meminfo", MEMORY, "meminfo", "Muestra marcos libres, totales y fallos de página.", NULL},
    {"pages", MEMORY, "pages", "Muestra los mismos contadores de memoria que meminfo.", NULL},
    {"memtest", MEMORY, "memtest", "Prueba el heap y un acceso con fallo de página recuperable.", NULL},
    {"segtest", MEMORY, "segtest", "Comprueba traduccion, limite y permisos de segmentos logicos.", NULL},
    {"userfault", MEMORY, "userfault", "Verifica que una excepcion de Ring 3 termina su tarea.", NULL},
    {"ring3", MEMORY, "ring3", "Ejecuta la prueba de espacio de usuario y sus llamadas al kernel.", NULL},
    {"swapstat", MEMORY, "swapstat", "Cuenta lecturas y escrituras de páginas de swap.", NULL},
    {"swapbench", MEMORY, "swapbench", "Compara Clock y FIFO con las mismas referencias.", NULL},
    {"swaptest", MEMORY, "swaptest", "Prueba swap Clock en el disco IDE de laboratorio.", NULL},
    {"pwd", FILES, "pwd", "Muestra el directorio actual.", NULL},
    {"ls", FILES, "ls [ruta]", "Lista un directorio. Por defecto usa el directorio actual.", NULL},
    {"cd", FILES, "cd [ruta]", "Cambia de directorio. Sin ruta vuelve a /.", NULL},
    {"mkdir", FILES, "mkdir <ruta>", "Crea un directorio en RAMFS.", NULL},
    {"touch", FILES, "touch <ruta>", "Crea un archivo vacío o abre uno existente.", NULL},
    {"write", FILES, "write <ruta> <texto>", "Crea o reemplaza el archivo con el texto indicado.", NULL},
    {"stat", FILES, "stat <ruta>", "Muestra el tipo de entrada y el tamano de un archivo.", NULL},
    {"cat", FILES, "cat <ruta>", "Lee un archivo RAMFS o una entrada de /proc.", NULL},
    {"rm", FILES, "rm <ruta>", "Borra un archivo o un directorio vacío de RAMFS.", NULL},
    {"sync", SYNC, "sync demo", "Ejecuta la demostración de sincronización.", sync_options},
    {"deadlock", SYNC, "deadlock <demo | scan | recover | order>", "Ejecuta el laboratorio de interbloqueo.", deadlock_options},
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static bool matches(const char *word, const char *prefix, size_t length)
{
    for (size_t i = 0; i < length; ++i)
        if (!word[i] || word[i] != prefix[i])
            return false;
    return true;
}

static void column(const char *name, size_t width)
{
    puts(name);
    for (size_t i = strlen(name); i < width; ++i)
        serial_put(' ');
}

static void list_commands(void)
{
    static const char *const groups[] = {
        "Ayuda", "Sistema", "Procesos y CPU", "Memoria", "Archivos",
        "Sincronización",
    };
    puts("DibujitOS · comandos\n");
    for (size_t group = 0; group < sizeof(groups) / sizeof(groups[0]); ++group) {
        puts("\n");
        puts(groups[group]);
        puts("\n");
        size_t listed = 0;
        for (size_t i = 0; i < COMMAND_COUNT; ++i) {
            if (commands[i].group != group)
                continue;
            if (listed % 5 == 0)
                puts(listed ? "\n  " : "  ");
            column(commands[i].name, 13);
            ++listed;
        }
        puts("\n");
    }
    puts("\nman <comando> · <comando> --help · Tab completa comandos y opciones\n");
}

static const struct command *find_command(const char *name, size_t length)
{
    for (size_t i = 0; i < COMMAND_COUNT; ++i)
        if (strlen(commands[i].name) == length && matches(commands[i].name, name, length))
            return &commands[i];
    return NULL;
}

static void show_manual(const struct command *command)
{
    puts("Uso  ");
    puts(command->syntax);
    puts("\n");
    puts(command->summary);
    puts("\n");
    if (command->options) {
        puts("\nOpciones\n");
        for (const struct option *option = command->options; option->name; ++option) {
            puts("  ");
            column(option->name, 12);
            puts(option->summary);
            puts("\n");
        }
    }
    puts("\n  -h, --help   Muestra esta ayuda.\n");
}

bool shell_help(const char *command, const char *argument)
{
    if (strcmp(command, "help") == 0 || strcmp(command, "man") == 0) {
        if (!*argument) {
            list_commands();
            return true;
        }
        if (strcmp(argument, "--help") == 0 || strcmp(argument, "-h") == 0)
            argument = command;
        const char *end = argument;
        while (*end && *end != ' ')
            ++end;
        const struct command *entry = find_command(argument, (size_t)(end - argument));
        if (entry)
            show_manual(entry);
        else
            puts("No hay manual para ese comando. Escribe help.\n");
        return true;
    }
    if (strcmp(argument, "--help") != 0 && strcmp(argument, "-h") != 0)
        return false;
    const struct command *entry = find_command(command, strlen(command));
    if (!entry)
        return false;
    show_manual(entry);
    return true;
}

void shell_complete(char *line, size_t *length, size_t capacity)
{
    line[*length] = 0;
    size_t start = 0;
    while (line[start] == ' ')
        ++start;
    size_t command_end = start;
    while (line[command_end] && line[command_end] != ' ')
        ++command_end;

    const char *candidates[COMMAND_COUNT + 1];
    size_t count = 0;
    size_t prefix = start;
    bool command_names = !line[command_end];
    if (!command_names) {
        const struct command *entry = find_command(line + start, command_end - start);
        if (!entry)
            return;
        prefix = command_end;
        while (line[prefix] == ' ')
            ++prefix;
        for (size_t i = prefix; i < *length; ++i)
            if (line[i] == ' ')
                return;
        command_names = strcmp(entry->name, "help") == 0 || strcmp(entry->name, "man") == 0;
        if (!command_names) {
            if (entry->options)
                for (const struct option *opt = entry->options; opt->name; ++opt)
                    if (matches(opt->name, line + prefix, *length - prefix))
                        candidates[count++] = opt->name;
            if (line[prefix] == '-' && matches("--help", line + prefix, *length - prefix))
                candidates[count++] = "--help";
        }
    }
    if (command_names)
        for (size_t i = 0; i < COMMAND_COUNT; ++i)
            if (matches(commands[i].name, line + prefix, *length - prefix))
                candidates[count++] = commands[i].name;

    if (!count)
        return;
    if (count == 1) {
        const char *rest = candidates[0] + *length - prefix;
        while (*rest && *length + 1 < capacity) {
            line[(*length)++] = *rest;
            serial_put(*rest++);
        }
        if (!*rest && *length + 1 < capacity) {
            line[(*length)++] = ' ';
            serial_put(' ');
        }
        return;
    }
    puts("\n");
    for (size_t i = 0; i < count; ++i) {
        column(candidates[i], 13);
        if ((i + 1) % 5 == 0 || i + 1 == count)
            puts("\n");
    }
    puts("dibujitos> ");
    puts(line);
}
