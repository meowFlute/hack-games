/* Beat the computer at pong, then lose by doing nothing.  pong PROGRAM [SCREEN.pbm] */
#include "harness.h"

static int16_t *paddle, *points, *x, *y, *vx, *vy;

static void drawn(void)
{
    for (int side = 0; side < 2; side++)
        for (int row = 4; row < 252; row++) {
            bool in = row >= paddle[side] && row < paddle[side] + 40;
            if (hack_pixel(h, side ? 484 : 28, row) != in && (row < *y >> 4 || row > (*y >> 4) + 8)) {
                check(false, "a paddle is not drawn where it is");
                return;
            }
        }
}

/* where the ball will be at the left paddle */
static int foresee(void)
{
    int bx = *x, by = *y;
    if (*vx >= 0) return 124;
    for (int dy = *vy; bx > 32 * 16; bx += *vx) {
        by += dy;
        if (by < 64) by = 128 - by, dy = -dy;
        if (by > 244 * 16) by = 2 * 244 * 16 - by, dy = -dy;
    }
    return (by >> 4) + 4;
}

int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    load(argv[1]);
    paddle = find("paddle"), points = find("points");
    x = find("ball_x"), y = find("ball_y"), vx = find("speed_x"), vy = find("speed_y");
    frames(5);
    press(A);
    uint64_t cycles = 0;
    int n = 0;
    while (points[0] < 11 && points[1] < 11 && n < 20000) {
        int middle = paddle[0] + 20, want = foresee() + (paddle[1] > 104 ? 15 : -15);
        cycles += frame(want > middle + 3 ? DOWN : want < middle - 3 ? UP : 0);
        if (++n % 50 == 0) drawn();
        if (n == 700 && argc > 2) picture(argv[2]);
    }
    printf("pong: %d to %d after %d frames of %d instructions; ", points[0], points[1], n, (int)(cycles / n));
    check(points[0] == 11, "a good player should win");
    check(cycles / n > 150000 && cycles / n < 180000, "a frame should last 1/60 s");
    frames(10), press(START), frames(5), press(A);
    check(points[0] == 0 && points[1] == 0, "another game should begin");
    for (n = 0; points[1] < 11 && n < 20000; n++) frame(0);
    printf("idle: %d to %d\n", points[0], points[1]);
    check(points[1] == 11, "who does nothing should lose");
    return failures != 0;
}
