/* Play robots until the third level, foreseeing every move.  robots PROGRAM [SCREEN.pbm] */
#include "harness.h"

enum { H = 23, W = 60, N = 40 };
struct state { int y, x, field[H][W], ry[N], rx[N], left; bool dead; };

static int sign(int n) { return (n > 0) - (n < 0); }

static bool safe(const struct state *s, int y, int x)
{
    if (y < 1 || x < 1 || y >= H || x >= W || s->field[y][x]) return false;
    for (int i = y - 1; i <= y + 1; i++) for (int k = x - 1; k <= x + 1; k++)
        if (i > 0 && k > 0 && i < H && k < W && s->field[i][k] == 1) return false;
    return true;
}

static void robots(struct state *s)
{
    for (int i = 0; i < N; i++) if (s->ry[i] >= 0) {
        s->field[s->ry[i]][s->rx[i]]--;
        s->ry[i] += sign(s->y - s->ry[i]), s->rx[i] += sign(s->x - s->rx[i]);
        s->field[s->ry[i]][s->rx[i]]++;
    }
    for (int i = 0; i < N; i++) if (s->ry[i] >= 0) {
        if (s->ry[i] == s->y && s->rx[i] == s->x) s->dead = true;
        else if (s->field[s->ry[i]][s->rx[i]] > 1) s->ry[i] = -1, s->left--;
    }
}

int main(int argc, char **argv)
{
    static const int pads[3][3] = {{UP | LEFT, UP, UP | RIGHT}, {LEFT, A, RIGHT}, {DOWN | LEFT, DOWN, DOWN | RIGHT}};
    if (argc < 2) return 2;
    load(argv[1]);
    const int16_t *field = find("Field"), *pos = find("My_pos"), *rob = find("Robots"), *left = find("Num_robots");
    const int16_t *dead = find("Dead"), *level = find("Level"), *score = find("Score");
    int highest = 0, moves = 0, games = 0, jumps = 0;
    frames(5);
    press(START);
    frames(5);
    while (highest < 3 && games < 40 && !failures) {
        struct state s = {pos[0], pos[1], {{0}}, {0}, {0}, *left, false}, best = s;
        for (int i = 0; i < H * W; i++) s.field[i / W][i % W] = field[i];
        for (int i = 0; i < N; i++) s.ry[i] = rob[2 * i], s.rx[i] = rob[2 * i + 1];
        int value = -1, pad = B, was = *level;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            if (!safe(&s, s.y + dy, s.x + dx)) continue;
            struct state t = s;
            t.y += dy, t.x += dx;
            robots(&t);
            int ways = 0, near = 100;
            for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) ways += safe(&t, t.y + a, t.x + b);
            for (int i = 0; i < N; i++) if (t.ry[i] >= 0) {
                int d = abs(t.ry[i] - t.y) > abs(t.rx[i] - t.x) ? abs(t.ry[i] - t.y) : abs(t.rx[i] - t.x);
                if (d < near) near = d;
            }
            int v = (t.left ? (ways ? 1000 : 0) : 5000) + 60 * (s.left - t.left) + 10 * ways + near;
            if (v > value) value = v, pad = pads[dy + 1][dx + 1], best = t;
        }
        frame(pad), frame(pad), frame(pad);
        frames(6);
        moves++;
        jumps += value < 0;
        if (value >= 0) {
            check(!*dead, "a safe move should not be the last");
            if (best.left) check(*left == best.left && pos[0] == best.y && pos[1] == best.x, "robots should move by the rules");
            else check(*level == was + 1, "a level should end with the last robot");
        }
        if (*level > highest) highest = *level;
        if (moves == 12 && argc > 2) picture(argv[2]);
        if (*dead) {
            games++;
            press(START), frames(3), press(START), frames(5);
            check(*level == 1 && *score == 0, "another game should begin");
        }
    }
    printf("robots: level %d after %d moves, %d of them teleports, in %d games\n", highest, moves, jumps, games + 1);
    check(highest >= 3, "the third level should be reached");
    return failures != 0;
}
