/* chess.c -- against mcu-max, a chess engine for small machines (mcu-max.c).
 *
 * The arrows move the frame, A (space) takes a piece and puts it down, B (x) lets it go,
 * START twice gives up.  Dots show where the piece may go; castle by moving the king two
 * squares.  A pawn always becomes a queen.  A draw is stalemate or 50 moves without a
 * capture or pawn move; the engine does not see repetitions.
 */
#include "common.h"
#include "mcu-max.h"

enum { MOVES = 218, HUMAN_FIRST = PAD_A, NOWHERE = 0x80 };

/* added to a piece in shown[] */
enum { CURSOR = 16, TAKEN = 32, TARGET = 64, LAST = 128 };

/* 16 x 16, bit 0 is the leftmost pixel; by MCUMAX_PAWN - 1 ... */
static const unsigned int art[6][16] = {
	{0x0000, 0x0000, 0x0000, 0x03c0, 0x07e0, 0x07e0, 0x07e0, 0x03c0,
	 0x07e0, 0x03c0, 0x03c0, 0x07e0, 0x0ff0, 0x1ff8, 0x1ff8, 0x0000},	/* pawn */
	{0x0000, 0x0240, 0x03c0, 0x0fe0, 0x1ff0, 0x1fd8, 0x3ffc, 0x3ffc,
	 0x3fbc, 0x3fd8, 0x3fe0, 0x1ff0, 0x0ff0, 0x1ff8, 0x1ff8, 0x0000},	/* knight */
	{0x0000, 0x0180, 0x03c0, 0x06e0, 0x0f70, 0x0fb0, 0x0ff0, 0x07e0,
	 0x03c0, 0x07e0, 0x03c0, 0x03c0, 0x0ff0, 0x3ffc, 0x3ffc, 0x0000},	/* bishop */
	{0x0000, 0x0000, 0x3bdc, 0x3bdc, 0x3ffc, 0x1ff8, 0x0ff0, 0x0ff0,
	 0x0ff0, 0x0ff0, 0x0ff0, 0x1ff8, 0x3ffc, 0x3ffc, 0x3ffc, 0x0000},	/* rook */
	{0x0000, 0x0180, 0x23c4, 0x318c, 0x3bdc, 0x3bdc, 0x3ffc, 0x3ffc,
	 0x1ff8, 0x0ff0, 0x07e0, 0x0ff0, 0x1ff8, 0x3ffc, 0x3ffc, 0x0000},	/* queen */
	{0x0000, 0x0180, 0x07e0, 0x0180, 0x3dbc, 0x7ffe, 0x7ffe, 0x7ffe,
	 0x3ffc, 0x1ff8, 0x0ff0, 0x0ff0, 0x1ff8, 0x3ffc, 0x3ffc, 0x0000}	/* king */
};

/* 32 x 32, two words a row: all of a piece, its line, and a rim that keeps it apart from
 * a dark square */
static unsigned int body[6][64], line[6][64], rim[6][64];

/* nodes and depth of a search: about 1, 2 and 8 seconds */
static const int nodes[3] = {30, 300, 1500};
static const int depths[3] = {2, 3, 4};

static mcumax_move moves[MOVES];	/* the legal ones */
static int count;
static int shown[128];
static int cursor, taken, last_from, last_to;
static int level = 1;
static int human;			/* MCUMAX_WHITE or MCUMAX_BLACK */
static int turn;			/* the side to move */
static int quiet;			/* moves since a capture or pawn move */
static int played;

/* ---- pictures ---- */

/* 0-7 become 0, 2, 4, ... */
static unsigned int spread(unsigned int bits)
{
	bits = (bits | bits << 4) & 0x0f0f;
	bits = (bits | bits << 2) & 0x3333;
	return (bits | bits << 1) & 0x5555;
}

/* Twice the size, with corners rounded (the EPX algorithm, 16 pixels at a time). */
static void enlarge(const unsigned int *from, unsigned int *to)
{
	unsigned int p, up, down, left, right, one, two, mask;
	int i, half;

	for (i = 0; i < 16; i++) {
		p = from[i];
		up = i ? from[i - 1] : 0;
		down = i < 15 ? from[i + 1] : 0;
		left = p << 1;
		right = p >> 1;
		for (half = 0; half < 2; half++) {
			mask = ~(left ^ up) & (left ^ down) & (up ^ right);
			one = (p & ~mask) | (up & mask);
			mask = ~(right ^ up) & (right ^ down) & (up ^ left);
			two = (p & ~mask) | (up & mask);
			*to++ = spread(one & 0xff) | spread(two & 0xff) << 1;
			*to++ = spread(one >> 8) | spread(two >> 8) << 1;
			mask = up;		/* the lower row is the same upside down */
			up = down;
			down = mask;
		}
	}
}

/* Add the four neighbours of every pixel. */
static void grow(const unsigned int *from, unsigned int *to)
{
	int i;

	for (i = 0; i < 64; i += 2) {
		to[i] = from[i] | from[i] << 1 | from[i] >> 1 | from[i + 1] << 15;
		to[i + 1] = from[i + 1] | from[i + 1] << 1 | from[i + 1] >> 1 | from[i] >> 15;
		if (i) {
			to[i] |= from[i - 2];
			to[i + 1] |= from[i - 1];
		}
		if (i < 62) {
			to[i] |= from[i + 2];
			to[i + 1] |= from[i + 3];
		}
	}
}

static void make_pictures(void)
{
	static unsigned int a[64], b[64];
	int i, k;

	for (i = 0; i < 6; i++) {
		enlarge(art[i], body[i]);
		grow(body[i], a);
		grow(a, rim[i]);
		for (k = 0; k < 64; k++)
			a[k] = ~body[i][k];
		grow(a, b);
		grow(b, a);
		for (k = 0; k < 64; k++)
			line[i][k] = body[i][k] & a[k];
	}
}

/* ---- the board ---- */

static int side_of(int piece)
{
	return MCUMAX_PIECE_COLOR(piece);
}

/* The square at this place of the screen, or the reverse: Black sits at the other side. */
static int seen(int square)
{
	return human == MCUMAX_BLACK ? square ^ 0x77 : square;
}

static void frame_of(int x, int y, int at, int thick, int how)
{
	int size;

	size = 32 - 2 * at;
	x += at;
	y += at;
	rect(x, y, size, thick, how);
	rect(x, y + size - thick, size, thick, how);
	rect(x, y, thick, size, how);
	rect(x + size - thick, y, thick, size, how);
}

static void draw_square(int square, int look)
{
	volatile unsigned int *word;
	const unsigned int *ink, *edge;
	unsigned int back;
	int place, x, y, i, piece, dark;

	place = seen(square);
	x = (place & 7) << 5;
	y = (place >> 4) << 5;
	word = HACK_SCREEN + y * 32 + (x >> 4);
	dark = ((place >> 4) + place) & 1;
	piece = look & 15;
	ink = edge = 0;
	if (piece) {
		i = MCUMAX_PIECE_TYPE(piece) - 1;
		edge = rim[i];
		ink = side_of(piece) == MCUMAX_BLACK ? body[i] : line[i];
	}
	for (i = 0; i < 32; i++) {
		back = !dark ? 0 : i & 1 ? 0x4444 : 0x1111;
		if (piece) {
			word[0] = (back & ~*edge++) | *ink++;
			word[1] = (back & ~*edge++) | *ink++;
		} else {
			word[0] = back;
			word[1] = back;
		}
		word += 32;
	}
	if (look & LAST)
		frame_of(x, y, 0, 1, SET);
	if (look & TARGET) {
		rect(x + 10, y + 10, 12, 12, CLEAR);
		rect(x + 12, y + 12, 8, 8, SET);
	}
	if (look & TAKEN)
		rect(x, y, 32, 32, FLIP);
	if (look & CURSOR) {
		frame_of(x, y, 0, 3, SET);
		frame_of(x, y, 3, 1, CLEAR);
	}
}

/* Draw the squares that look different now. */
static void show(void)
{
	int square, look, i;
	static int marks[128];

	for (i = 0; i < 128; i++)
		marks[i] = 0;
	if (last_from != NOWHERE) {
		marks[last_from] |= LAST;
		marks[last_to] |= LAST;
	}
	if (taken != NOWHERE) {
		marks[taken] |= TAKEN;
		for (i = 0; i < count; i++)
			if (moves[i].from == taken)
				marks[moves[i].to] |= TARGET;
	}
	if (cursor != NOWHERE)
		marks[cursor] |= CURSOR;
	for (square = 0; square < 128; square++) {
		if (square & 0x88)
			continue;
		look = mcumax_get_piece(square) | marks[square];
		if (look != shown[square]) {
			shown[square] = look;
			draw_square(square, look);
		}
	}
}

/* ---- beside the board ---- */

static void say(const char *s)
{
	text(35, 29, "                            ");
	text(35, 29, s);
}

static void put_square(int square)
{
	hack_putc('a' + (square & 7));
	hack_putc('8' - (square >> 4));
}

/* The moves so far, in two columns of twelve. */
static void write_move(mcumax_move move)
{
	int number_, row, column;

	number_ = played >> 1;
	while (number_ >= 24)
		number_ -= 24;
	if (!number_ && !(played & 1))
		rect(272, 32, 240, 192, CLEAR);
	column = number_ >= 12 ? 49 : 35;
	row = 4 + 2 * (number_ >= 12 ? number_ - 12 : number_);
	if (!(played & 1)) {
		number(column, row, (unsigned long)(played >> 1) + 1, 3);
		hack_putc(' ');
	} else
		hack_cursor(column + 9, row);
	put_square(move.from);
	put_square(move.to);
}

/* ---- the game ---- */

static int legal(int from, int to)
{
	int i;

	for (i = 0; i < count; i++)
		if (moves[i].from == from && moves[i].to == to)
			return 1;
	return 0;
}

/* Returns 0 if the player gives up. */
static int ask(mcumax_move *move)
{
	static int home[2] = {0x64, 0x13};
	unsigned int new;
	int place, piece, sure;

	sure = 0;
	cursor = home[human != MCUMAX_WHITE];
	for (;;) {
		show();
		new = wait_button(0x0fffU);
		if (new & PAD_START) {
			if (sure)
				return 0;
			sure = 1;
			say("START again to give up");
			continue;
		}
		if (sure) {
			sure = 0;
			say("Your move");
		}
		place = seen(cursor);
		if (new & PAD_UP && place >= 0x10)
			place -= 0x10;
		if (new & PAD_DOWN && place < 0x70)
			place += 0x10;
		if (new & PAD_LEFT && place & 7)
			place--;
		if (new & PAD_RIGHT && (place & 7) != 7)
			place++;
		cursor = seen(place);
		if (new & PAD_B)
			taken = NOWHERE;
		if (!(new & PAD_A))
			continue;
		if (taken != NOWHERE && legal(taken, cursor)) {
			move->from = taken;
			move->to = cursor;
			taken = NOWHERE;
			home[human != MCUMAX_WHITE] = cursor;
			cursor = NOWHERE;
			return 1;
		}
		piece = mcumax_get_piece(cursor);
		if (cursor != taken && piece && side_of(piece) == human)
			taken = cursor;
		else
			taken = NOWHERE;
	}
}

static const char *play(void)
{
	mcumax_move move;
	mcumax_game_state state;
	int piece;

	mcumax_init();
	turn = MCUMAX_WHITE;
	cursor = taken = last_from = last_to = NOWHERE;
	played = quiet = 0;
	for (;;) {
		count = mcumax_search_valid_moves(moves, MOVES);
		state = mcumax_get_game_state();
		show();
		if (state == MCUMAX_GAME_CHECKMATE)
			return turn == human ? "Checkmate. You lose." : "Checkmate. You win!";
		if (state == MCUMAX_GAME_STALEMATE)
			return "Stalemate: a draw.";
		if (quiet >= 100)
			return "50 quiet moves: a draw.";
		if (turn == human) {
			say(state == MCUMAX_GAME_CHECK ? "Check! Your move" : "Your move");
			if (!ask(&move)) {
				cursor = taken = NOWHERE;
				show();
				return "You gave up.";
			}
		} else {
			say(state == MCUMAX_GAME_CHECK ? "Check! I am thinking ..." : "I am thinking ...");
			move = mcumax_search_best_move(nodes[level], depths[level]);
			if (move.from == NOWHERE)
				move = moves[0];
		}
		quiet++;
		piece = mcumax_get_piece(move.from);
		if (MCUMAX_PIECE_TYPE(piece) == MCUMAX_PAWN || mcumax_get_piece(move.to))
			quiet = 0;
		mcumax_play_move(move);
		last_from = move.from;
		last_to = move.to;
		write_move(move);
		played++;
		turn ^= MCUMAX_BLACK;
	}
}

static void title(void)
{
	static const char *const names[3] = {"easy  ", "medium", "hard  "};
	unsigned int new;

	hack_screen_clear();
	text(29, 7, "CHESS");
	text(20, 11, "left, right:   level");
	text(20, 13, "A or space:    play White");
	text(20, 15, "B or x:        play Black");
	text(8, 20, "arrows move the frame, A takes and puts, START gives up");
	text(12, 24, "engine: mcu-max by Gissio, after micro-Max");
	text(20, 26, "by H.G. Muller");
	do {
		text(41, 11, names[level]);
		new = wait_button(PAD_A | PAD_B | PAD_LEFT | PAD_RIGHT);
		if (new & PAD_LEFT && level > 0)
			level--;
		if (new & PAD_RIGHT && level < 2)
			level++;
	} while (!(new & (PAD_A | PAD_B)));
	human = new & HUMAN_FIRST ? MCUMAX_WHITE : MCUMAX_BLACK;
}

int main(void)
{
	int i;

	make_pictures();
	for (;;) {
		title();
		hack_screen_clear();
		rect(256, 0, 2, 256, SET);
		text(35, 1, human == MCUMAX_WHITE ? "You are White" : "You are Black");
		for (i = 0; i < 128; i++)
			shown[i] = -1;
		say(play());
		text(35, 30, "START: another game");
		wait_button(PAD_START);
	}
}
