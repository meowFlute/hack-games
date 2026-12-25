/* Play chess with random moves until the computer mates, comparing the board after each
 * move.  chess PROGRAM [SCREEN.pbm] */
#include "harness.h"

enum { PAWN = 1, QUEEN = 5, KING = 6, BLACK = 8 };
static int board[128];
static const int16_t *cursor;

static void apply(int from, int to)
{
    int p = board[from], type = p & 7;
    if (type == PAWN && (to - from) % 16 && !board[to]) board[(from & 0x70) | (to & 7)] = 0;   /* en passant */
    if (type == KING && abs(to - from) == 2) {
        int rook = to > from ? from + 3 : from - 4;
        board[(from + to) / 2] = board[rook], board[rook] = 0;
    }
    board[from] = 0;
    board[to] = type == PAWN && (to < 8 || to >= 0x70) ? (p & BLACK) | QUEEN : p;
}

static void go(int square)
{
    for (int n = 0; n < 20 && *cursor != square; n++)
        press((*cursor >> 4) > (square >> 4) ? UP : (*cursor >> 4) < (square >> 4) ? DOWN
              : *cursor > square ? LEFT : RIGHT);
    press(A);
}

int main(int argc, char **argv)
{
    static const int back[8] = {4, 2, 3, 5, 6, 3, 2, 4};
    if (argc < 2) return 2;
    load(argv[1]);
    const int16_t *moves = find("moves"), *count = find("count"), *shown = find("shown"), *played = find("played");
    const int16_t *from = find("last_from"), *to = find("last_to");
    cursor = find("cursor");
    for (int i = 0; i < 8; i++)
        board[i] = back[i] | BLACK, board[16 + i] = PAWN | BLACK, board[0x60 + i] = PAWN, board[0x70 + i] = back[i];
    frames(5);
    press(A);
    uint32_t seed = 7;
    uint64_t longest = 0;
    int n = 0;
    check(*count == 20, "there should be 20 first moves");
    for (; *count && n < 120 && !failures; n++) {
        seed = seed * 1103515245 + 12345;
        int m = (seed >> 16) % *count, f = moves[2 * m], t = moves[2 * m + 1];
        check((board[f] & 7) && !(board[f] & BLACK), "a move should begin at a white piece");
        go(f);
        uint64_t before = h->cycles;
        go(t);
        frames(3);
        if (h->cycles - before > longest) longest = h->cycles - before;
        apply(f, t);
        if (*played % 2 == 0) {                 /* not if White has won */
            check(board[*from] & BLACK, "the computer should move a black piece");
            apply(*from, *to);
        }
        check(*played >= 2 * n + 1, "the move should be accepted");
        for (int i = 0; i < 128; i++)
            if (!(i & 0x88) && (shown[i] & 15) != board[i]) {
                check(false, "the board should show the moves");
                break;
            }
        if (n == 8 && argc > 2) picture(argv[2]);
    }
    printf("chess: %s after %d moves; the longest took %.1f s of the machine's time\n",
           *count ? "still going" : "over", n, longest / 1e7);
    check(*count == 0 && *played % 2 == 0, "the computer should win against random moves");
    return failures != 0;
}
