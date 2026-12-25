/* hacktris.c -- fill rows with falling pieces.
 *
 * Left and right move, down is faster, up drops the piece; A turns it to the right and B
 * to the left (space and x on the keyboard).  START pauses.
 */
#include "common.h"

enum {
	COLUMNS = 10, ROWS = 20,
	HIDDEN = 4,			/* rows above the visible ones */
	ALL = HIDDEN + ROWS,
	WALL = 3,			/* bits of a row left of the well */
	CELL = 12, WELL_X = 196, WELL_Y = 8,
	GHOST = 8
};

/* 4 x 4 cells, bit 0 is the upper left one, bits 0-3 are the upper row; each entry is
 * the previous one turned to the right */
static const unsigned int shapes[7][4] = {
	{0x00f0, 0x4444, 0x0f00, 0x2222},	/* I */
	{0x0066, 0x0066, 0x0066, 0x0066},	/* O */
	{0x0072, 0x0262, 0x0270, 0x0232},	/* T */
	{0x0036, 0x0462, 0x0360, 0x0231},	/* S */
	{0x0063, 0x0264, 0x0630, 0x0132},	/* Z */
	{0x0071, 0x0226, 0x0470, 0x0322},	/* J */
	{0x0074, 0x0622, 0x0170, 0x0223}	/* L */
};

/* Rows of 11 pixels: the first and last of a cell, and what alternates between them.
 * Cell 0 is empty, 1 to 7 are the pieces, 8 shows where the piece will land. */
static const unsigned int looks[9][3] = {
	{0, 0, 0}, {0x7ff, 0x7ff, 0x7ff}, {0x7ff, 0x401, 0x401}, {0x7ff, 0x555, 0x603},
	{0x7ff, 0x401, 0x7ff}, {0x7ff, 0x6db, 0x6db}, {0x7ff, 0x401, 0x525},
	{0x7ff, 0x7ff, 0x5ad}, {0x555, 0, 0x401}
};

/* frames for a row, by level */
static const int gravity[20] = {
	48, 43, 38, 33, 28, 23, 18, 13, 8, 6, 5, 5, 5, 4, 4, 4, 3, 3, 3, 2
};
static const unsigned long rewards[5] = {0UL, 40UL, 100UL, 300UL, 1200UL};

static unsigned int filled[ALL + 4];	/* a bit for each cell, walls and floor included */
static int cells[ALL][COLUMNS];		/* what the cells look like */
static int piece, turn, at_x, at_y;	/* the falling one; at_y counts hidden rows too */
static int next, ghost_y;
static int bag[7], in_bag;
static int start, level, lines;
static unsigned long score, best;

/* looks[] at the four places that a cell can have in a word: bits 4, 0, 12 and 8 */
static unsigned int low[4][9][3], high[4][9][3];

static void make_looks(void)
{
	int place, look, i;

	for (place = 0; place < 4; place++)
		for (look = 0; look < 9; look++)
			for (i = 0; i < 3; i++) {
				low[place][look][i] = looks[look][i] << 4 * place;
				high[place][look][i] = place < 2 ? 0 :
				    looks[look][i] >> (16 - 4 * place);
			}
}

/* Row 0 of a look, then rows 1 and 2 in turn, then row 0; x is a multiple of 4. */
static void draw_cell(int x, int y, int look)
{
	static const unsigned int keep[4][2] = {
		{0xf000U, 0xffffU}, {0x000f, 0xffffU}, {0x00ff, 0xfff0U}, {0x0fff, 0xff00U}
	};
	volatile unsigned int *word;
	const unsigned int *rows;
	unsigned int hold, first, second;
	int place, i;

	word = HACK_SCREEN + y * 32 + (x >> 4);
	place = (x >> 2) & 3;
	hold = keep[place][0];
	rows = low[place][look];
	for (;;) {
		first = rows[1];
		second = rows[2];
		*word = (*word & hold) | rows[0];
		for (i = 0; i < 5; i++) {
			word += 32;
			*word = (*word & hold) | second;
			if (i == 4)
				break;
			word += 32;
			*word = (*word & hold) | first;
		}
		word += 32;
		*word = (*word & hold) | rows[0];
		if (place < 2 || hold == keep[place][1])
			return;
		word -= 10 * 32 - 1;
		hold = keep[place][1];
		rows = high[place][look];
	}
}

static void draw_piece(int y, int look)
{
	unsigned int bits;
	int row, column;

	bits = shapes[piece][turn];
	for (row = y - HIDDEN; bits; row++) {
		for (column = at_x; column < at_x + 4; column++) {
			if (bits & 1 && row >= 0)
				draw_cell(WELL_X + column * CELL, WELL_Y + row * CELL, look);
			bits >>= 1;
		}
	}
}

static int fits(int turned, int x, int y)
{
	unsigned int bits;

	if (x < -WALL || x > COLUMNS - 1 || y < 0)
		return 0;
	for (bits = shapes[piece][turned]; bits; bits >>= 4)
		if ((bits & 15) << (x + WALL) & filled[y++])
			return 0;
	return 1;
}

static void show(void)
{
	ghost_y = at_y;
	while (fits(turn, at_x, ghost_y + 1))
		ghost_y++;
	draw_piece(ghost_y, GHOST);
	draw_piece(at_y, piece + 1);
}

static void hide(void)
{
	draw_piece(ghost_y, 0);
	draw_piece(at_y, 0);
}

static int move(int turned, int x, int y)
{
	if (!fits(turned, x, y))
		return 0;
	hide();
	turn = turned;
	at_x = x;
	at_y = y;
	show();
	return 1;
}

/* If there is no room, try beside, and one row higher. */
static void rotate(int by)
{
	static const int aside[5] = {0, -1, 1, -2, 2};
	int turned, i;

	turned = (turn + by) & 3;
	for (i = 0; i < 5; i++)
		if (move(turned, at_x + aside[i], at_y))
			return;
	move(turned, at_x, at_y - 1);
}

/* All seven pieces come before one is repeated. */
static int draw_lot(void)
{
	int i, k;

	if (!in_bag)
		for (; in_bag < 7; in_bag++)
			bag[in_bag] = in_bag;
	i = below(in_bag);
	k = bag[i];
	bag[i] = bag[--in_bag];
	return k;
}

static void status(void)
{
	number(8, 5, score, 8);
	number(8, 8, best, 8);
	number(8, 11, (unsigned long)lines, 8);
	number(8, 14, (unsigned long)level, 8);
}

/* Returns 0 if there is no room for it. */
static int new_piece(void)
{
	unsigned int bits;
	int i;

	piece = next;
	next = draw_lot();
	turn = 0;
	at_x = 3;
	at_y = HIDDEN - 1;
	bits = shapes[next][0];
	for (i = 0; i < 8; i++) {
		draw_cell(368 + (i & 3) * CELL, 48 + (i >> 2) * CELL, bits & 1 ? next + 1 : 0);
		bits >>= 1;
	}
	if (!fits(0, at_x, at_y)) {
		draw_piece(at_y, piece + 1);
		return 0;
	}
	show();
	return 1;
}

static void redraw(int last)
{
	int row, column;

	for (row = HIDDEN; row <= last; row++)
		for (column = 0; column < COLUMNS; column++)
			draw_cell(WELL_X + column * CELL, WELL_Y + (row - HIDDEN) * CELL,
			    cells[row][column]);
}

/* The piece stays where it is. */
static void settle(void)
{
	unsigned int bits;
	int row, column, full, i, k;
	int which[4];

	bits = shapes[piece][turn];
	for (row = at_y; bits; row++) {
		filled[row] |= (bits & 15) << (at_x + WALL);
		for (column = at_x; column < at_x + 4; column++) {
			if (bits & 1)
				cells[row][column] = piece + 1;
			bits >>= 1;
		}
	}
	full = 0;
	for (row = at_y; row < at_y + 4 && row < ALL; row++)
		if (filled[row] == 0xffffU)
			which[full++] = row;
	if (!full)
		return;
	for (k = 0; k < 6; k++) {
		for (i = 0; i < full; i++)
			rect(WELL_X, WELL_Y + (which[i] - HIDDEN) * CELL,
			    COLUMNS * CELL, CELL - 1, FLIP);
		for (i = 0; i < 4; i++)
			frame(FRAME);
	}
	for (i = 0; i < full; i++) {
		for (row = which[i]; row > 0; row--) {
			filled[row] = filled[row - 1];
			for (column = 0; column < COLUMNS; column++)
				cells[row][column] = cells[row - 1][column];
		}
		filled[0] = 0xe007U;
		for (column = 0; column < COLUMNS; column++)
			cells[0][column] = 0;
	}
	redraw(which[full - 1]);
	for (i = 0; i <= level; i++)
		score += rewards[full];
	lines += full;
	while (level < 19 && lines >= (level + 1) * 10)
		level++;
}

static void setup(void)
{
	int row, column;

	hack_screen_clear();
	rect(WELL_X - 5, WELL_Y, 3, ROWS * CELL + 2, SET);
	rect(WELL_X + COLUMNS * CELL + 1, WELL_Y, 3, ROWS * CELL + 2, SET);
	rect(WELL_X - 5, WELL_Y + ROWS * CELL + 1, COLUMNS * CELL + 9, 3, SET);
	text(11, 3, "SCORE");
	text(12, 6, "BEST");
	text(11, 9, "LINES");
	text(11, 12, "LEVEL");
	text(46, 3, "NEXT");
	for (row = 0; row < ALL + 4; row++)
		filled[row] = row < ALL ? 0xe007U : 0xffffU;
	for (row = 0; row < ALL; row++)
		for (column = 0; column < COLUMNS; column++)
			cells[row][column] = 0;
	score = 0;
	lines = 0;
	level = start;
	in_bag = 0;
	next = draw_lot();
	status();
}

static void pause(void)
{
	/* so that nobody plans while time stands still */
	rect(WELL_X, WELL_Y, COLUMNS * CELL, ROWS * CELL, CLEAR);
	text(29, 15, "PAUSE");
	wait_button(PAD_START);
	rect(WELL_X, WELL_Y, COLUMNS * CELL, ROWS * CELL, CLEAR);
	redraw(ALL - 1);
	show();
}

/* One piece, until it lies. */
static void fall(void)
{
	unsigned int pad, new;
	int wait, repeat, rest, by;

	wait = gravity[level];
	rest = repeat = 0;
	for (;;) {
		frame(FRAME);
		pad = hack_pad();
		new = pressed();
		if (new & PAD_START)
			pause();
		if (new & PAD_A)
			rotate(1);
		if (new & PAD_B)
			rotate(3);
		if (new & PAD_UP) {
			hide();
			score += ghost_y - at_y;
			at_y = ghost_y;
			draw_piece(at_y, piece + 1);
			return;
		}
		by = pad & PAD_LEFT ? -1 : pad & PAD_RIGHT ? 1 : 0;
		if (!by)
			repeat = 0;
		else if (new & (PAD_LEFT | PAD_RIGHT) || repeat <= 0) {
			move(turn, at_x + by, at_y);
			repeat = new & (PAD_LEFT | PAD_RIGHT) ? 10 : 2;
		} else
			repeat--;
		if (ghost_y == at_y) {		/* it lies, but may still be moved a while */
			if (++rest >= 30)
				return;
			continue;
		}
		if (pad & PAD_DOWN && wait > 2)
			wait = 2;
		if (--wait > 0)
			continue;
		move(turn, at_x, at_y + 1);
		if (pad & PAD_DOWN)
			score++;
		rest = 0;
		wait = gravity[level];
	}
}

static void title(void)
{
	unsigned int new;

	hack_screen_clear();
	text(28, 6, "HACKTRIS");
	text(18, 9, "left, right     move");
	text(18, 11, "down            faster");
	text(18, 13, "up              drop");
	text(18, 15, "A or space      turn right");
	text(18, 17, "B or x          turn left");
	text(18, 19, "START           pause");
	text(18, 22, "left, right:    level");
	text(18, 25, "START or Enter to begin");
	do {
		number(40, 22, (unsigned long)start, 2);
		new = wait_button(PAD_START | PAD_LEFT | PAD_RIGHT);
		if (new & PAD_LEFT && start > 0)
			start--;
		if (new & PAD_RIGHT && start < 9)
			start++;
	} while (!(new & PAD_START));
}

int main(void)
{
	make_looks();
	for (;;) {
		title();
		setup();
		while (new_piece()) {
			fall();
			settle();
			if (score > best)
				best = score;
			status();
		}
		rect(WELL_X, 116, COLUMNS * CELL, 32, CLEAR);
		text(27, 16, "GAME OVER");
		wait_button(PAD_START);
	}
}
