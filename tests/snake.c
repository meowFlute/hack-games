/* Eat apples, then run into the wall.  snake PROGRAM [SCREEN.pbm] */
#include "harness.h"

int main(int argc, char **argv)
{
    static const int ways[4][3] = {{0, -1, UP}, {0, 1, DOWN}, {-1, 0, LEFT}, {1, 0, RIGHT}};
    if (argc < 2) return 2;
    load(argv[1]);
    const int16_t *x = find("x"), *y = find("y"), *dx = find("dx"), *dy = find("dy");
    const int16_t *food = find("food"), *score = find("score"), *length = find("length");
    const uint16_t *taken = (uint16_t *)find("taken");
    frames(5);
    press(START);
    for (int steps = 0; *score < 25 && steps < 4000; steps++) {
        int best = -1, least = 1000;
        for (int w = 0; w < 4; w++) {
            int nx = *x + ways[w][0], ny = *y + ways[w][1], cell = ny * 32 + nx;
            if (nx < 0 || ny < 0 || nx > 31 || ny > 14 || (taken[cell >> 4] >> (cell & 15) & 1)) continue;
            if (ways[w][0] == -*dx && ways[w][1] == -*dy) continue;
            int far = abs(nx - *food % 32) + abs(ny - *food / 32);
            if (far < least) least = far, best = w;
        }
        int px = *x, py = *y;
        for (int n = 0; *x == px && *y == py && n < 200; n++)
            frame(best >= 0 && n < 6 ? ways[best][2] : 0);
        if (*x == px && *y == py) break;
    }
    int cells = 0;
    for (int i = 0; i < 480; i++) cells += taken[i >> 4] >> (i & 15) & 1;
    if (argc > 2) picture(argv[2]);
    printf("snake: %d apples, %d cells long\n", *score, *length);
    check(*score >= 10, "some apples should be eaten");
    check(*length == 4 + *score, "each apple should add a cell");
    check(cells >= *length - 1 && cells <= *length, "the cells taken should be those of the snake");
    int before = *score;
    frames(3000);                               /* into a wall */
    press(START);
    frames(5);
    check(before == 0 || (*score == 0 && *length == 4), "another game should begin");
    return failures != 0;
}
