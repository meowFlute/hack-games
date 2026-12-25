/* Play invaders.elf with a virtual controller; the state of the game is read
 * through the symbols of the ELF file.  Fails if the player cannot clear two
 * levels.  play PROGRAM [SCREEN.pbm] */
#include "hack.h"
#include "hackmap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PAD = 0x8000, START = 8, LEFT = 0x40, RIGHT = 0x80, A = 0x100, SHIP_Y = 232 };

static Hack *h;
static HackMap *map;

static int16_t *find(const char *name)
{
    for (int i = 0; i < map->nvars; i++)
        if (!strcmp(hackmap_c_name(map->vars[i].name), name)) return (int16_t *)&h->ram[map->vars[i].addr];
    fprintf(stderr, "no variable %s\n", name);
    exit(2);
}

static void frame(uint16_t buttons)
{
    hack_set_key(h, buttons ? (uint16_t)(PAD | buttons) : 0);
    HackStatus s = hack_run(h, 160000);
    if (s != HACK_STOP_MAX) {
        fprintf(stderr, "stopped at %u: %s\n", h->pc, hack_status_str(s));
        exit(1);
    }
}

static void picture(const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "P1 512 256\n");
    for (int y = 0; y < 256; y++) for (int x = 0; x < 512; x++) fprintf(f, x < 511 ? "%d " : "%d\n", hack_pixel(h, x, y));
    fclose(f);
}

int main(int argc, char **argv)
{
    char err[600];
    if (argc < 2) return 2;
    h = hack_new(NULL);
    if (hack_load_file(h, argv[1], err, sizeof err) < 0 || !(map = hackmap_load(argv[1], err, sizeof err))) {
        fprintf(stderr, "%s\n", err);
        return 2;
    }
    for (int i = 0; i < 20; i++) frame(0);
    for (int i = 0; i < 3; i++) frame(START);
    for (int i = 0; i < 6; i++) frame(0);

    const int16_t *ax = find("alien_x"), *ay = find("alien_y"), *bx = find("bomb_x"), *by = find("bomb_y");
    const int16_t *ship = find("ship_x"), *level = find("level"), *score = find("score"), *lives = find("lives");
    const int16_t *left = find("left"), *step = find("step");
    int fired_moving = 0, frames = 0, quiet = 0, last = 0;
    for (; frames < 40000 && *level < 2 && *lives > 0 && quiet < 4000; frames++) {
        quiet = *score == last ? quiet + 1 : 0;
        last = *score;
        int best = -1, direction = 0;
        for (int i = 0; i < 40; i++)            /* the lowest, then the nearest */
            if (ay[i] >= 0 && (best < 0 || ay[i] > ay[best] ||
                               (ay[i] == ay[best] && abs(ax[i] - *ship) < abs(ax[best] - *ship)))) best = i;
        bool aimed = false;
        if (best >= 0) {                        /* where it will be when a shot gets there */
            int n = *left ? *left : 1, x = ax[best], v = *step;
            for (int t = (SHIP_Y - 6 - ay[best] - 4) / 4 / n; t > 0; t--) {
                if ((v < 0 && x <= 4) || (v > 0 && x >= 490)) v = -v;   /* a step down */
                else x += v;
            }
            direction = x - *ship;
            aimed = abs(direction) < 6;
        }
        for (int b = 0; b < 4; b++)             /* dodge */
            if (by[b] > 150 && by[b] < 244 && abs(bx[b] - (*ship + 8)) < 14)
                direction = bx[b] > *ship + 8 ? (*ship > 20 ? -99 : 99) : (*ship < 470 ? 99 : -99);
        uint16_t pad = (uint16_t)((aimed ? A : 0) | (direction < -2 ? LEFT : direction > 2 ? RIGHT : 0));
        int before = *ship;
        uint16_t shots = (uint16_t)*find("reload");
        frame(pad);
        if (*ship != before && (uint16_t)*find("reload") > shots) fired_moving++;
        if (frames == 900 && argc > 2) picture(argv[2]);
    }
    printf("level %d, score %d, lives %d after %d frames; %d shots while moving\n", *level, *score, *lives, frames, fired_moving);
    return !(*level >= 2 && *score >= 1400 && fired_moving > 10);
}
