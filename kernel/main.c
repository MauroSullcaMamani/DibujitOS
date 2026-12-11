#include "boot.h"
#include "boot_art.h"
#include "sched.h"
#include "vfs.h"

static void boot_banner(void)
{
    puts("                         THE BACKYARDIGANS\n");
    for (size_t row = 0; row < sizeof(boot_art) / sizeof(boot_art[0]); ++row)
        puts(boot_art[row]);
    puts("             PABLO      TYRONE      UNIQUA      TASHA      AUSTIN\n");
}

void kernel_main(uint64_t boot_magic)
{
    bool bios = boot_magic == BIOS_MAGIC;
    serial_init();
    puts("DibujitOS x86-64\n");
    if (!bios && !limine_ready())
        panic("unsupported Limine handoff");
    puts(bios ? "BOOT bios-offline\n" : "BOOT limine\n");
    boot_banner();
    mm_init(bios);
    sched_init(bios);
    vfs_init();
    puts("READY\n");
    sched_start();
    shell_run();
    for (;;)
        halt_cpu();
}
