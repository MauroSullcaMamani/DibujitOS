#include "mm.h"

enum { DATA = 0x1f0, STATUS = 0x1f7, CONTROL = 0x3f6 };

static void delay(void)
{
    for (unsigned i = 0; i < 4; ++i)
        (void)in8(CONTROL);
}

static bool ready(uint8_t required)
{
    for (unsigned i = 0; i < 1000000; ++i) {
        uint8_t status = in8(STATUS);
        if (status == 0 || status == 255)
            return false;
        if (status & 0x80)
            continue;
        if (status & 0x21)
            return false;
        if ((status & required) == required)
            return true;
    }
    return false;
}

bool ata_page(uint32_t sector, void *data, bool write)
{
    out8(CONTROL, 2);
    out8(0x1f6, 0xe0 | ((sector >> 24) & 15));
    delay();
    if (!ready(0x40))
        return false;
    out8(0x1f2, 8);
    out8(0x1f3, sector);
    out8(0x1f4, sector >> 8);
    out8(0x1f5, sector >> 16);
    out8(STATUS, write ? 0x30 : 0x20);
    delay();

    uint16_t *words = data;
    for (unsigned si = 0; si < 8; ++si) {
        if (!ready(8))
            return false;
        for (unsigned j = 0; j < 256; ++j, ++words) {
            if (write)
                __asm__ volatile("outw %0,%1" : : "a"(*words), "Nd"((uint16_t)DATA));
            else
                __asm__ volatile("inw %1,%0" : "=a"(*words) : "Nd"((uint16_t)DATA));
        }
        delay();
    }
    if (write) {
        if (!ready(0x40))
            return false;
        out8(STATUS, 0xe7);
        delay();
        return ready(0x40);
    }
    return true;
}
