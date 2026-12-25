/* invaders.c -- shoot them before they land.
 *
 * Controller: left and right move, A or B fires (hold it down while moving; all
 * buttons arrive in one character, see hackpad.h), START pauses.  Keyboard: the
 * arrows and space; one key at a time, or Ctrl+K in hackgui for combinations.
 * For a clock of 10 MHz.
 */
#include <hack.h>
#include <hackpad.h>

enum {
	COLUMNS = 8, ROWS = 5, ALIENS = COLUMNS * ROWS,
	SHIP_Y = 232, SHOTS = 3, BOMBS = 4, TOP = 12, SHIELD_Y = 200
};

/* 16 pixels wide, the leftmost one in bit 0 */
static const unsigned int squid[2][8] = {
	{0x0180, 0x03c0, 0x07e0, 0x0db0, 0x0ff0, 0x0240, 0x05a0, 0x0a50},
	{0x0180, 0x03c0, 0x07e0, 0x0db0, 0x0ff0, 0x05a0, 0x0810, 0x0420}
};
static const unsigned int crab[2][8] = {
	{0x0410, 0x0220, 0x07f0, 0x0dd8, 0x1ffc, 0x17f4, 0x1414, 0x0360},
	{0x0410, 0x1224, 0x17f4, 0x1ddc, 0x1ffc, 0x0ff8, 0x0410, 0x0808}
};
static const unsigned int octopus[2][8] = {
	{0x03c0, 0x1ff8, 0x3ffc, 0x399c, 0x3ffc, 0x0660, 0x0db0, 0x300c},
	{0x03c0, 0x1ff8, 0x3ffc, 0x399c, 0x3ffc, 0x0e70, 0x1998, 0x0c30}
};
static const unsigned int ship[8] = {
	0x0080, 0x01c0, 0x01c0, 0x1ffc, 0x3ffe, 0x3ffe, 0x3ffe, 0x3ffe
};
static const unsigned int bang[8] = {
	0x1088, 0x0a50, 0x0420, 0x700e, 0x0420, 0x0a50, 0x1088, 0x0000
};
static const unsigned int shield[16] = {
	0x0ff0, 0x3ffc, 0x7ffe, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
	0xffff, 0xffff, 0xffff, 0xfc3f, 0xf81f, 0xf00f, 0xf00f, 0xf00f
};

static int alien_x[ALIENS], alien_y[ALIENS];	/* y < 0: shot */
static int left, next, step, drop, turn, pose;
static int shot_x[SHOTS], shot_y[SHOTS];	/* y < 0: none */
static int bomb_x[BOMBS], bomb_y[BOMBS];
static int ship_x, lives, score, best, level, reload;
static unsigned int seed = 1;

static unsigned int random(void)
{
	seed ^= seed << 7;
	seed ^= seed >> 9;
	seed ^= seed << 8;
	return seed;
}

/* Exchange the pixels of a picture of 8 rows. */
static void draw(int x, int y, const unsigned int *picture)
{
	volatile unsigned int *word;
	unsigned int bits;
	int shift, i;

	word = HACK_SCREEN + y * 32 + (x >> 4);
	shift = x & 15;
	for (i = 0; i < 8; i++) {
		bits = *picture++;
		word[0] ^= bits << shift;
		if (shift)
			word[1] ^= bits >> (16 - shift);
		word += 32;
	}
}

/* A shot or bomb: 4 pixels high. Returns whether it covers something. */
static int streak(int x, int y)
{
	volatile unsigned int *word;
	unsigned int bit;
	int i, hit;

	word = HACK_SCREEN + y * 32 + (x >> 4);
	bit = 1U << (x & 15);
	hit = 0;
	for (i = 0; i < 4; i++) {
		if (*word & bit)
			hit = 1;
		*word ^= bit;
		word += 32;
	}
	return hit;
}

static void text(int column, int row, const char *s)
{
	hack_cursor(column, row);
	while (*s)
		hack_putc(*s++);
}

static void number(int column, int n)
{
	int digit, power;

	hack_cursor(column, 0);
	for (power = 10000; power; power /= 10) {
		digit = n / power;
		n -= digit * power;
		hack_putc('0' + digit);
	}
}

static void status(void)
{
	number(6, score);
	number(29, best);
	hack_cursor(58, 0);
	hack_putc('0' + lives);
}

static const unsigned int *picture(int i)
{
	if (i < COLUMNS)
		return squid[pose];
	return i < 3 * COLUMNS ? crab[pose] : octopus[pose];
}

/* One frame lasts about 1/60 s, with 9 cycles for each turn as hackcc -O1 compiles it. */
static void wait_frame(void)
{
	volatile int i;

	for (i = 0; i < 14650; i++)
		;
}

static void wait_start(void)
{
	while (hack_pad())
		random();
	while (!(hack_pad() & (PAD_START | PAD_A | PAD_B)))
		random();
	while (hack_pad())
		;
}

static void setup(void)
{
	int i, k;

	hack_screen_clear();
	text(0, 0, "SCORE");
	text(24, 0, "BEST");
	text(51, 0, "LIVES");
	for (i = 0; i < 32; i++) {
		HACK_SCREEN[9 * 32 + i] = 0xffffU;
		HACK_SCREEN[248 * 32 + i] = 0xffffU;
	}
	left = ALIENS;
	next = ALIENS - 1;
	step = 4;
	drop = turn = pose = 0;
	reload = 0;
	for (i = 0; i < ALIENS; i++) {
		alien_x[i] = 64 + (i & 7) * 32;
		alien_y[i] = 24 + (level < 6 ? level : 6) * 8 + (i >> 3) * 16;
		draw(alien_x[i], alien_y[i], picture(i));
	}
	for (i = 0; i < SHOTS; i++)
		shot_y[i] = -1;
	for (i = 0; i < BOMBS; i++)
		bomb_y[i] = -1;
	for (i = 0; i < 4; i++)
		for (k = 0; k < 16; k++) {
			HACK_SCREEN[(SHIELD_Y + k) * 32 + 4 + i * 8 - 1] = shield[k];
		}
	draw(ship_x, SHIP_Y, ship);
	status();
}

/* Move one alien; so the fewer are left, the faster they are. */
static int move_alien(void)
{
	int i, tries;

	for (tries = 0; tries < ALIENS; tries++) {
		i = next;
		if (--next < 0) {
			next = ALIENS - 1;
			/* all have moved */
			if (drop)
				drop = 0;
			else if (turn) {
				drop = 8;
				step = -step;
			}
			turn = 0;
			pose ^= 1;
		}
		if (alien_y[i] >= 0)
			break;
	}
	if (tries == ALIENS)
		return 0;
	return i + 1;
}

/* The pose changes for all at once, so an alien remembers which it shows. */
static int shown[ALIENS];

static int aliens(void)
{
	int i, b, now;

	i = move_alien() - 1;
	if (i < 0)
		return 0;
	now = pose;
	pose = shown[i];
	draw(alien_x[i], alien_y[i], picture(i));
	pose = now;
	shown[i] = now;
	if (drop)
		alien_y[i] += drop;
	else
		alien_x[i] += step;
	if (alien_x[i] <= 4 && step < 0)
		turn = 1;
	if (alien_x[i] >= 490 && step > 0)
		turn = 1;
	draw(alien_x[i], alien_y[i], picture(i));
	if (alien_y[i] >= SHIP_Y - 8)
		return 1;			/* landed */
	if ((random() & 15) < 2 + level)
		for (b = 0; b < BOMBS; b++)
			if (bomb_y[b] < 0) {
				bomb_x[b] = alien_x[i] + 8;
				bomb_y[b] = alien_y[i] + 10;
				streak(bomb_x[b], bomb_y[b]);
				break;
			}
	return 0;
}

/* Tear a hole into a shield. */
static void damage(int x, int y)
{
	int i, k;
	unsigned int r;

	for (i = -2; i < 6; i++) {
		r = random();
		for (k = -2; k <= 2; k++, r >>= 1)
			if (r & 1 || !k)
				HACK_SCREEN[(y + i) * 32 + ((x + k) >> 4)] &= ~(1U << ((x + k) & 15));
	}
}

static void shots(void)
{
	int s, i, x, y;

	for (s = 0; s < SHOTS; s++) {
		if (shot_y[s] < 0)
			continue;
		x = shot_x[s];
		streak(x, shot_y[s]);
		y = shot_y[s] -= 4;
		if (y < TOP) {
			shot_y[s] = -1;
			continue;
		}
		if (!streak(x, y))
			continue;
		streak(x, y);
		shot_y[s] = -1;
		if (y >= SHIELD_Y - 4) {
			damage(x, y);
			continue;
		}
		for (i = 0; i < ALIENS; i++)
			if (alien_y[i] >= 0 && y < alien_y[i] + 8 && y + 4 > alien_y[i] &&
			    x >= alien_x[i] && x < alien_x[i] + 16) {
				int now;

				now = pose;
				pose = shown[i];
				draw(alien_x[i], alien_y[i], picture(i));
				pose = now;
				alien_y[i] = -1;
				left--;
				score += i < COLUMNS ? 30 : i < 3 * COLUMNS ? 20 : 10;
				if (score > best)
					best = score;
				status();
				break;
			}
	}
}

/* Returns whether the ship is hit. */
static int bombs(void)
{
	int b, x, y, hit;

	hit = 0;
	for (b = 0; b < BOMBS; b++) {
		if (bomb_y[b] < 0)
			continue;
		x = bomb_x[b];
		streak(x, bomb_y[b]);
		y = bomb_y[b] += 2;
		if (y >= 244) {
			bomb_y[b] = -1;
			continue;
		}
		if (!streak(x, y))
			continue;
		if (y >= SHIELD_Y - 4 && y < SHIELD_Y + 16) {
			streak(x, y);
			bomb_y[b] = -1;
			damage(x, y);
		} else if (y + 4 > SHIP_Y && x > ship_x && x < ship_x + 15) {
			streak(x, y);
			bomb_y[b] = -1;
			hit = 1;
		}
	}
	return hit;
}

/* Returns 0 when the aliens are gone and 1 when the game is over. */
static int play(void)
{
	unsigned int pad;
	int i, x, s;

	for (;;) {
		wait_frame();
		pad = hack_pad();
		if (pad & PAD_START) {
			text(29, 1, "PAUSE");
			wait_start();
			text(29, 1, "     ");
			for (i = 0; i < 32; i++)
				HACK_SCREEN[9 * 32 + i] = 0xffffU;
		}
		x = ship_x;
		if (pad & PAD_LEFT && x > 2)
			x -= 2;
		if (pad & PAD_RIGHT && x < 494)
			x += 2;
		if (x != ship_x) {
			draw(ship_x, SHIP_Y, ship);
			ship_x = x;
			draw(x, SHIP_Y, ship);
		}
		if (reload)
			reload--;
		if (pad & (PAD_A | PAD_B) && !reload)
			for (s = 0; s < SHOTS; s++)
				if (shot_y[s] < 0) {
					shot_x[s] = x + 7;
					shot_y[s] = SHIP_Y - 6;
					streak(x + 7, SHIP_Y - 6);
					reload = 16;
					break;
				}
		shots();
		if (!left)
			return 0;
		if (aliens())
			return 1;
		if (bombs()) {
			lives--;
			status();
			draw(ship_x, SHIP_Y, ship);
			draw(ship_x, SHIP_Y, bang);
			for (i = 0; i < 60; i++)
				wait_frame();
			draw(ship_x, SHIP_Y, bang);
			draw(ship_x, SHIP_Y, ship);
			if (!lives)
				return 1;
		}
	}
}

int main(void)
{
	int i;

	for (;;) {
		hack_screen_clear();
		text(28, 8, "INVADERS");
		for (i = 0; i < 3; i++)
			draw(216, 88 + 16 * i, i == 0 ? squid[0] : i == 1 ? crab[0] : octopus[0]);
		text(31, 11, "30 points");
		text(31, 13, "20 points");
		text(31, 15, "10 points");
		text(12, 20, "left and right to move, A or space to fire");
		text(22, 22, "START or Enter to begin");
		wait_start();
		score = level = 0;
		lives = 3;
		ship_x = 248;
		do {
			for (i = 0; i < ALIENS; i++)
				shown[i] = 0;
			setup();
			i = play();
			level++;
		} while (!i);
		text(27, 14, "GAME OVER");
		wait_start();
	}
}
