/* common.c -- what the games share. */
#include "common.h"

unsigned int ticks;
unsigned int seed = 1;

static unsigned int held;

void frame(int turns)
{
	volatile int i;

	for (i = 0; i < turns; i++)
		;
	ticks++;
}

unsigned int pressed(void)
{
	unsigned int now, new;

	now = hack_pad();
	new = now & ~held;
	held = now;
	return new;
}

/* How long the player takes is what makes the numbers random. */
unsigned int wait_button(unsigned int which)
{
	unsigned int new;

	held = 0xffffU;
	do {
		frame(FRAME);
		random();
		new = pressed() & which;
	} while (!new);
	return new;
}

unsigned int random(void)
{
	seed ^= seed << 7;
	seed ^= seed >> 9;
	seed ^= seed << 8;
	return seed;
}

int below(int n)
{
	return random() % n;
}

/* Column by column of words, as only the first and the last need a mask. */
void rect(int x, int y, int w, int h, int how)
{
	volatile unsigned int *top, *word;
	unsigned int mask, end;
	int columns, i;

	if (w <= 0 || h <= 0)
		return;
	top = HACK_SCREEN + y * 32 + (x >> 4);
	mask = 0xffffU << (x & 15);
	x += w - 1;
	end = 0xffffU >> (15 - (x & 15));
	columns = (x >> 4) - ((x - w + 1) >> 4);
	for (;;) {
		if (!columns)
			mask &= end;
		word = top;
		if (how == SET) {
			for (i = h; i; i--) {
				*word |= mask;
				word += 32;
			}
		} else if (how == FLIP) {
			for (i = h; i; i--) {
				*word ^= mask;
				word += 32;
			}
		} else {
			mask = ~mask;
			for (i = h; i; i--) {
				*word &= mask;
				word += 32;
			}
		}
		if (!columns--)
			break;
		top++;
		mask = 0xffffU;
	}
}

/* 3 dots a row, the top row in the lowest bits, the left dot lowest */
static const unsigned int dots[10] = {
	0x7b6f, 0x7493, 0x73e7, 0x79e7, 0x49ed, 0x79cf, 0x7bcf, 0x4927, 0x7bef, 0x79ef
};

static const unsigned long powers[10] = {
	1UL, 10UL, 100UL, 1000UL, 10000UL, 100000UL, 1000000UL, 10000000UL,
	100000000UL, 1000000000UL
};

int digits_of(unsigned long n)
{
	int i;

	for (i = 1; i < 10 && n >= powers[i]; i++)
		;
	return i;
}

void digits(int x, int y, unsigned long n, int size, int how)
{
	unsigned int bits;
	int i, digit, row, column, at, down;

	for (i = digits_of(n) - 1; i >= 0; i--) {
		for (digit = 0; n >= powers[i]; digit++)
			n -= powers[i];
		bits = dots[digit];
		down = y;
		for (row = 0; row < 5; row++) {
			at = x;
			for (column = 0; column < 3; column++) {
				if (bits & 1)
					rect(at, down, size, size, how);
				bits >>= 1;
				at += size;
			}
			down += size;
		}
		x += size << 2;
	}
}

void text(int column, int row, const char *s)
{
	hack_cursor(column, row);
	while (*s)
		hack_putc(*s++);
}

void number(int column, int row, unsigned long n, int width)
{
	int i, digit, used;

	used = digits_of(n);
	hack_cursor(column, row);
	for (i = width; i > used; i--)
		hack_putc(' ');
	for (i = used - 1; i >= 0; i--) {
		for (digit = 0; n >= powers[i]; digit++)
			n -= powers[i];
		hack_putc('0' + digit);
	}
}
