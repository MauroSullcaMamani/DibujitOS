#ifndef DIBUJITOS_SHELL_HELP_H
#define DIBUJITOS_SHELL_HELP_H

#include "kernel.h"

bool shell_help(const char *command, const char *argument);
void shell_complete(char *line, size_t *length, size_t capacity);

#endif
