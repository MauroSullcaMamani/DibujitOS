#include "sched.h"
#include "vfs.h"

enum { COLUMNS = 64, ROWS = 15, WIDTH = COLUMNS * 2, HEIGHT = ROWS * 4 };
enum ink {
    SPACE, STAR, RED, ORANGE, YELLOW, GREEN, BLUE, VIOLET,
    CRUST, FROSTING, SPRINKLE, FUR, CHEEK, INK_COUNT,
};

typedef uint8_t scene_t[HEIGHT][WIDTH];

static void box(scene_t scene, unsigned x, unsigned y, unsigned width, unsigned height,
                enum ink color)
{
    for (unsigned dy = 0; dy < height; ++dy)
        memset(&scene[y + dy][x], color, width);
}

static void rounded_box(scene_t scene, unsigned x, unsigned y, unsigned width, unsigned height,
                        enum ink color)
{
    for (unsigned dy = 0; dy < height; ++dy) {
        unsigned edge = dy < height - 1 - dy ? dy : height - 1 - dy;
        unsigned cut = edge < 4 ? 4 - edge : 0;
        box(scene, x + cut, y + dy, width - 2 * cut, 1, color);
    }
}

static void draw_stars(scene_t scene, unsigned frame)
{
    static const uint8_t stars[][3] = {
        {17, 7, 0}, {59, 5, 2}, {105, 10, 4}, {122, 21, 1},
        {4, 49, 3}, {42, 54, 1}, {79, 51, 5}, {116, 54, 2},
    };
    for (size_t i = 0; i < sizeof(stars) / sizeof(stars[0]); ++i) {
        unsigned x = (stars[i][0] + WIDTH - frame % WIDTH) % WIDTH;
        unsigned y = stars[i][1];
        bool bright = (frame / 2 + stars[i][2]) % 6 < 3;
        scene[y][x] = STAR;
        if (bright) {
            scene[y - 1][x] = STAR;
            scene[y + 1][x] = STAR;
            scene[y][(x + WIDTH - 1) % WIDTH] = STAR;
            scene[y][(x + 1) % WIDTH] = STAR;
        }
    }
}

static void draw_cat(scene_t scene, unsigned frame)
{
    unsigned bob = frame / 3 % 2;
    unsigned feet = frame / 2 % 2 * 3;

    for (unsigned x = 0; x < 59; ++x) {
        unsigned wave = (x + frame * 2) % 20 < 10 ? 0 : 3;
        for (unsigned band = 0; band < 6; ++band)
            box(scene, x, 19 + bob + wave + 4 * band, 1, 4, RED + band);
    }

    rounded_box(scene, 45, 31 + bob, 16, 6, FUR);
    rounded_box(scene, 59 + feet, 44 + bob, 11, 7, FUR);
    rounded_box(scene, 81 - feet, 44 + bob, 11, 7, FUR);
    rounded_box(scene, 54, 12 + bob, 44, 35, CRUST);
    rounded_box(scene, 58, 16 + bob, 36, 27, FROSTING);
    static const uint8_t crumbs[][2] = {
        {61, 24}, {67, 19}, {75, 23}, {84, 18}, {90, 22},
        {63, 34}, {71, 29}, {82, 33}, {67, 39}, {79, 38},
    };
    for (size_t i = 0; i < sizeof(crumbs) / sizeof(crumbs[0]); ++i)
        box(scene, crumbs[i][0], crumbs[i][1] + bob, 2, 2, SPRINKLE);

    for (unsigned y = 0; y < 9; ++y) {
        box(scene, 87, 18 + bob + y, y + 2, 1, FUR);
        box(scene, 114 - y, 18 + bob + y, y + 2, 1, FUR);
    }
    rounded_box(scene, 85, 25 + bob, 34, 21, FUR);
    unsigned eyes = frame % 30 < 2 ? 1 : 4;
    box(scene, 93, 31 + bob, 4, eyes, SPACE);
    box(scene, 108, 31 + bob, 4, eyes, SPACE);
    box(scene, 89, 37 + bob, 4, 2, CHEEK);
    box(scene, 113, 37 + bob, 4, 2, CHEEK);
    box(scene, 101, 36 + bob, 3, 2, SPACE);
    box(scene, 98, 39 + bob, 9, 1, SPACE);
    box(scene, 99, 40 + bob, 7, 1, SPACE);
}

static void braille(uint8_t dots)
{
    serial_put((char)0xe2);
    serial_put((char)(0xa0 | (dots >> 6)));
    serial_put((char)(0x80 | (dots & 0x3f)));
}

static void draw_nyan(unsigned frame)
{
    static const uint8_t bits[4][2] = {{1, 8}, {2, 16}, {4, 32}, {64, 128}};
    static const char *const colors[INK_COUNT] = {
        [STAR] = "\033[97m", [RED] = "\033[91m", [ORANGE] = "\033[38;5;208m",
        [YELLOW] = "\033[93m", [GREEN] = "\033[92m", [BLUE] = "\033[94m",
        [VIOLET] = "\033[95m", [CRUST] = "\033[38;5;223m",
        [FROSTING] = "\033[38;5;218m", [SPRINKLE] = "\033[38;5;198m",
        [FUR] = "\033[38;5;250m", [CHEEK] = "\033[38;5;211m",
    };
    scene_t scene = {{0}};
    draw_stars(scene, frame);
    draw_cat(scene, frame);
    puts("\033[HNYAN CAT\033[K\n");
    enum ink current = SPACE;
    for (unsigned y = 0; y < HEIGHT; y += 4) {
        for (unsigned x = 0; x < WIDTH; x += 2) {
            uint8_t dots = 0;
            unsigned votes[INK_COUNT] = {0};
            enum ink color = SPACE;
            for (unsigned dy = 0; dy < 4; ++dy) {
                for (unsigned dx = 0; dx < 2; ++dx) {
                    uint8_t dot = scene[y + dy][x + dx];
                    if (dot != SPACE) {
                        dots |= bits[dy][dx];
                        if (++votes[dot] >= votes[color])
                            color = dot;
                    }
                }
            }
            if (!dots) {
                serial_put(' ');
                continue;
            }
            if (color != current) {
                puts(colors[color]);
                current = color;
            }
            braille(dots);
        }
        puts("\033[K\n");
    }
    puts("\033[0mEscribe CHarvey para volver.\033[J");
}

void nyan_run(void)
{
    static const char exit_word[] = "CHarvey";
    size_t matched = 0;
    unsigned frame = 0;
    uint64_t previous = sched_ticks(0);
    puts("\033[?1049h\033[?25l");
    draw_nyan(frame);
    for (;;) {
        int key;
        while ((key = serial_get()) >= 0) {
            if (key == exit_word[matched]) {
                if (++matched == sizeof(exit_word) - 1) {
                    puts("\033[0m\033[?25h\033[?1049l");
                    return;
                }
            } else {
                matched = key == exit_word[0] ? 1 : 0;
            }
        }
        uint64_t tick = sched_ticks(0);
        if (tick - previous >= 10) {
            previous = tick;
            draw_nyan(++frame);
        }
        telemetry_flush();
        halt_cpu();
    }
}
