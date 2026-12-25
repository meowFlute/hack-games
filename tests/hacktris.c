/* Fill 25 rows, keeping account of the points; then let the pieces pile up.
 * hacktris PROGRAM [SCREEN.pbm] */
#include "harness.h"

enum { ALL = 24 };
static const uint16_t *filled, *shapes;

static bool fits(const uint16_t *well, int piece, int turn, int x, int y)
{
    if (x < -3 || x > 9) return false;
    for (int r = 0; r < 4; r++)
        if ((uint32_t)(shapes[piece * 4 + turn] >> 4 * r & 15) << (x + 3) & well[y + r]) return false;
    return true;
}

/* How good is it to drop the piece here? */
static double judge(int piece, int turn, int x, int y, int *full)
{
    uint16_t well[ALL + 4];
    int tall[10], total = 0, holes = 0, rough = 0, to = ALL - 1;
    memcpy(well, filled, sizeof well);
    while (fits(well, piece, turn, x, y + 1)) y++;
    for (int r = 0; r < 4; r++) well[y + r] |= (shapes[piece * 4 + turn] >> 4 * r & 15) << (x + 3);
    for (int r = ALL - 1; r >= 0; r--) if (well[r] != 0xffff) well[to--] = well[r];
    *full = to + 1;
    while (to >= 0) well[to--] = 0xe007;
    for (int c = 0; c < 10; c++) {
        int r = 0;
        while (r < ALL && !(well[r] >> (c + 3) & 1)) r++;
        tall[c] = ALL - r;
        total += tall[c];
        for (; r < ALL; r++) holes += !(well[r] >> (c + 3) & 1);
        if (c) rough += abs(tall[c] - tall[c - 1]);
    }
    return 0.76 * *full - 0.51 * total - 0.36 * holes * 3 - 0.18 * rough;
}

int main(int argc, char **argv)
{
    static const int rewards[5] = {0, 40, 100, 300, 1200};
    if (argc < 2) return 2;
    load(argv[1]);
    filled = (uint16_t *)find("filled"), shapes = (uint16_t *)find("shapes");
    const int16_t *piece = find("piece"), *turn = find("turn"), *x = find("at_x"), *y = find("at_y");
    const int16_t *lines = find("lines"), *level = find("level"), *score = find("score"), *ghost = find("ghost_y");
    frames(5);
    press(START);
    uint32_t account = 0;
    uint64_t cycles = 0;
    int pieces = 0, n = 0, rows = 0, seen = 0;
    for (; *lines < 25 && pieces < 200 && !failures; pieces++) {
        double best = -1e9;
        int to_turn = 0, to_x = 0, full = 0, f;
        for (int t = 0; t < 4; t++)
            for (int c = -3; c < 10; c++)
                if (fits(filled, *piece, t, c, *y)) {
                    double v = judge(*piece, t, c, *y, &f);
                    if (v > best) best = v, to_turn = t, to_x = c, full = f;
                }
        if (pieces < 7) seen |= 1 << *piece;
        for (int k = 0; k < 4 && *turn != to_turn; k++) frame(A), frame(0);
        for (int k = 0; k < 12 && *x != to_x; k++) frame(*x > to_x ? LEFT : RIGHT), cycles += frame(0), n++;
        check(*turn == to_turn && *x == to_x, "the piece should be where it was steered");
        if (*level == 1 && argc > 2 && full) picture(argv[2]);
        uint32_t before = long_at(score);
        int drop = *ghost - *y, factor = *level + 1;
        check(before >= account, "the score should not fall");
        account = before + drop + rewards[full] * factor;
        rows += full;
        frame(UP);
        for (int k = 0; k < 40 && (*y != 3 || k < 2); k++) frame(0);
        frame(0);                               /* it must see that UP is let go */
        check(*lines == rows, "full rows should be counted");
        check(long_at(score) == account, "the points should be those of the rules");
    }
    printf("hacktris: %d rows with %d pieces, level %d, %u points; %d instructions a frame\n", *lines, pieces, *level,
           (unsigned)account, (int)(cycles / (n ? n : 1)));
    check(*lines >= 25 && *level == *lines / 10, "25 rows should be possible, and the level should rise");
    check(seen == 127, "the first seven pieces should all differ");
    check(cycles / n > 145000 && cycles / n < 185000, "a frame should last 1/60 s");
    int first = *lines;
    for (int k = 0; k < 60; k++) press(UP), frames(3);
    frames(20);
    press(START), press(START), frames(3);
    check(*lines == 0 && first, "the game should end when the well is full, and begin again");
    return failures != 0;
}
