/* harness.h -- run a game in the emulator with a virtual controller, reading its
 * variables by name.  A frame lasts until the game has called frame() of common.c. */
#ifndef HARNESS_H
#define HARNESS_H

#include "hack.h"
#include "hackmap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PAD = 0x8000, B = 1, Y = 2, START = 8, UP = 16, DOWN = 32, LEFT = 64, RIGHT = 128, A = 0x100, X = 0x200 };

static Hack *h;
static HackMap *map;
static const uint16_t *ticks;
static int failures;

static int16_t *find(const char *name)
{
    for (int i = 0; i < map->nvars; i++)
        if (!strcmp(hackmap_c_name(map->vars[i].name), name)) return (int16_t *)&h->ram[map->vars[i].addr];
    fprintf(stderr, "no variable %s\n", name);
    exit(2);
}

static void load(const char *path)
{
    char err[600];
    setvbuf(stdout, NULL, _IOLBF, 0);
    h = hack_new(NULL);
    if (hack_load_file(h, path, err, sizeof err) < 0 || !(map = hackmap_load(path, err, sizeof err))) {
        fprintf(stderr, "%s\n", err);
        exit(2);
    }
    ticks = (uint16_t *)find("ticks");
}

/* Hold these buttons for a frame; returns how many instructions it took. It ends just
 * after `ticks` has changed, before the game reads the buttons: the first time that place is
 * found step by step, then there is a breakpoint. */
static uint64_t frame(uint16_t buttons)
{
    static bool found;
    uint64_t before = h->cycles;
    uint16_t now = *ticks;
    hack_set_key(h, buttons ? (uint16_t)(PAD | buttons) : 0);
    while (*ticks == now) {
        HackStatus s = found ? hack_run(h, 3000000000u) : hack_step(h);
        if (s != HACK_OK && s != HACK_STOP_BREAK) {
            fprintf(stderr, "no frame; stopped at %u: %s\n", h->pc, hack_status_str(s));
            exit(1);
        }
    }
    if (!found) hack_set_bp(h, h->pc, found = true);
    return h->cycles - before;
}

static inline void frames(int n) { while (n--) frame(0); }

/* Press and let go. */
static inline void press(uint16_t buttons) { frame(buttons); frame(buttons); frame(0); frame(0); }

static inline uint32_t long_at(const int16_t *p) { return (uint16_t)p[0] | (uint32_t)(uint16_t)p[1] << 16; }

static inline void picture(const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "P1 512 256\n");
    for (int y = 0; y < 256; y++) for (int x = 0; x < 512; x++) fprintf(f, x < 511 ? "%d " : "%d\n", hack_pixel(h, x, y));
    fclose(f);
}

static inline void check(bool good, const char *what)
{
    if (!good) failures++, printf("FAIL: %s\n", what);
}

#endif
