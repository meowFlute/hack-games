/* Play games of 2048, comparing every move with the rules.  2048 PROGRAM [SCREEN.pbm] */
#include "harness.h"

static int16_t *board, *score;

/* Slide the line of cells from `at` in steps of `by`; returns the points, or -1 if nothing moves. */
static int slide(int *b, int at, int by, bool *moved)
{
    int line[4] = {0}, n = 0, points = 0;
    bool joined = false;
    for (int i = 0; i < 4; i++) {
        int v = b[at + i * by];
        if (!v) continue;
        if (n && line[n - 1] == v && !joined) line[n - 1]++, points += 1 << line[n - 1], joined = true;
        else line[n++] = v, joined = false;
    }
    for (int i = 0; i < 4; i++) {
        if (b[at + i * by] != line[i]) *moved = true;
        b[at + i * by] = line[i];
    }
    return points;
}

int main(int argc, char **argv)
{
    /* cell x * 4 + y; first cell of the first line, to the next line, to the next cell */
    static const int ways[4][4] = {{DOWN, 3, 4, -1}, {LEFT, 0, 1, 4}, {RIGHT, 12, 1, -4}, {UP, 0, 4, 1}};
    if (argc < 2) return 2;
    load(argv[1]);
    board = find("board"), score = find("score");
    frames(5);
    press(START);
    int most = 0, moves = 0;
    for (int game = 0; game < 3 && !failures; game++) {
        for (;;) {
            int w, after[16];
            uint32_t points = 0;
            bool moved = false;
            for (w = 0; w < 4 && !moved; w++) {
                for (int i = 0; i < 16; i++) after[i] = board[i];
                points = long_at(score);
                for (int l = 0; l < 4; l++) points += slide(after, ways[w][1] + l * ways[w][2], ways[w][3], &moved);
            }
            if (!moved) break;
            press(ways[w - 1][0]);
            int new = 0;
            for (int i = 0; i < 16; i++) {
                if (board[i] != after[i]) new += !after[i] && (board[i] == 1 || board[i] == 2) ? 1 : 100;
                if (board[i] > most) most = board[i];
            }
            check(new == 1, "tiles should slide by the rules, and one new one appear");
            check(long_at(score) == points, "the points should be those of the rules");
            if (failures) break;
            if (++moves == 150 && argc > 2) picture(argv[2]);
        }
        printf("2048: %u points; ", (unsigned)long_at(score));
        frames(5), press(START), frames(3);
        int tiles = 0;
        for (int i = 0; i < 16; i++) tiles += board[i] != 0;
        check(tiles == 2, "another game should begin with two tiles");
    }
    printf("%d moves, best tile %d\n", moves, 1 << most);
    check(most >= 7, "128 should be reached");
    return failures != 0;
}
