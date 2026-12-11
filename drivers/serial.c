#include "kernel.h"

enum { COM1 = 0x3f8, COM2 = 0x2f8 };

static void setup(uint16_t port)
{
    out8(port + 1, 0);
    out8(port + 3, 0x80);
    out8(port, 1);
    out8(port + 1, 0);
    out8(port + 3, 3);
    out8(port + 2, 0xc7);
    out8(port + 4, 0x03);
}

void serial_init(void)
{
    setup(COM1);
    setup(COM2);
}

void serial_put(char ch)
{
    if (ch == '\n')
        serial_put('\r');
    while (!(in8(COM1 + 5) & 0x20))
        pause_cpu();
    out8(COM1, (uint8_t)ch);
}

void serial_aux(char ch)
{
    while (!(in8(COM2 + 5) & 0x20))
        pause_cpu();
    out8(COM2, (uint8_t)ch);
}

int serial_get(void)
{
    return (in8(COM1 + 5) & 1) ? in8(COM1) : -1;
}
