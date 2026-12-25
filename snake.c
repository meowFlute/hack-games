/* snake.c -- eat the apples, but neither the wall nor yourself.
 *
 * The arrows steer, START pauses.  In cells of 16 by 16 pixels.  From HackOS, where it
 * is a program of the shell: https://github.com/meowFlute/hackos
 */
#include "common.h"

enum { COLUMNS = 32, ROWS = 15, LONGEST = 200 };

static const unsigned int body[16] = {
	0x0000, 0x3ffc, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe,
	0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x3ffc, 0x0000
};
static const unsigned int apple[16] = {
	0x0000, 0x0100, 0x00c0, 0x0e78, 0x1ffc, 0x3ffe, 0x3ffe, 0x3ffe,
	0x3ffe, 0x3ffe, 0x3ffe, 0x1ffc, 0x1ffc, 0x0ff8, 0x0630, 0x0000
};
static const unsigned int nothing[16];

static int cells[LONGEST];		/* a ring: head is the newest */
static unsigned int taken[COLUMNS * ROWS / 16];
static int head, length, x, y, dx, dy, food, score, best;

static void draw(int cell, const unsigned int *picture)
{
	volatile unsigned int *word;
	int i;

	word = HACK_SCREEN + 512 + (cell & ~31) * 16 + (cell & 31);
	for (i = 0; i < 16; i++) {
		*word = *picture++;
		word += 32;
	}
}

static void setup(void)
{
	int i;

	hack_screen_clear();
	text(1, 0, "SCORE");
	text(50, 0, "BEST");
	number(55, 0, (unsigned long)best, 4);
	rect(0, 15, 512, 1, SET);
	for (i = 0; i < COLUMNS * ROWS / 16; i++)
		taken[i] = 0;
	for (i = 0; i < LONGEST; i++)
		cells[i] = -1;
	head = 0;
	length = 4;
	x = 8;
	y = 7;
	dx = 1;
	dy = 0;
	food = -1;
	score = 0;
}

static void place_apple(void)
{
	do
		food = below(COLUMNS * ROWS);
	while (taken[food >> 4] & 1U << (food & 15));
	draw(food, apple);
	number(7, 0, (unsigned long)score, 4);
}

/* The time between two steps, in which one turn is possible. */
static void steer(int delay)
{
	unsigned int pad;
	int i, turned;

	turned = 0;
	for (i = 0; i < delay; i += 5) {
		frame(2600);			/* 5 ms */
		pad = hack_pad();
		if (pressed() & PAD_START) {
			text(29, 0, "PAUSE");
			wait_button(PAD_START);
			text(29, 0, "     ");
			rect(0, 15, 512, 1, SET);
		}
		if (turned)
			continue;
		if (dy && pad & (PAD_LEFT | PAD_RIGHT)) {
			dx = pad & PAD_LEFT ? -1 : 1;
			dy = 0;
			turned = 1;
		} else if (dx && pad & (PAD_UP | PAD_DOWN)) {
			dy = pad & PAD_UP ? -1 : 1;
			dx = 0;
			turned = 1;
		}
	}
}

static void play(void)
{
	int cell, tail, delay;

	setup();
	delay = 110;
	for (;;) {
		if (food < 0)
			place_apple();
		steer(delay);
		x += dx;
		y += dy;
		if (x < 0 || y < 0 || x >= COLUMNS || y >= ROWS)
			return;
		cell = y * COLUMNS + x;
		/* the tail moves out of the way first */
		tail = head - length + 1;
		if (tail < 0)
			tail += LONGEST;
		tail = cells[tail];
		if (cell == food) {
			food = -1;
			if (++score > best)
				best = score;
			if (length < LONGEST - 1)
				length++;
			else if (tail >= 0) {
				taken[tail >> 4] &= ~(1U << (tail & 15));
				draw(tail, nothing);
			}
			if (delay > 40)
				delay -= 3;
		} else if (tail >= 0) {
			taken[tail >> 4] &= ~(1U << (tail & 15));
			draw(tail, nothing);
		}
		if (taken[cell >> 4] & 1U << (cell & 15))
			return;
		if (++head == LONGEST)
			head = 0;
		cells[head] = cell;
		taken[cell >> 4] |= 1U << (cell & 15);
		draw(cell, body);
	}
}

int main(void)
{
	hack_screen_clear();
	text(29, 10, "SNAKE");
	text(23, 13, "the arrows steer");
	text(20, 15, "START or Enter to begin");
	wait_button(PAD_START | PAD_A);
	for (;;) {
		play();
		number(7, 0, (unsigned long)score, 4);
		number(55, 0, (unsigned long)best, 4);
		text(15, 0, "GAME OVER   START or Enter: again");
		wait_button(PAD_START);
	}
}
