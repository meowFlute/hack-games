/* robots.c -- let the robots run into each other before they catch you.
 *
 * Robots by Ken Arnold, from BSD Unix, by way of NetBSD (src/games/robots); ported to the
 * Hack computer.  The rules are the original's.  Left out: playing in real time, the
 * automatic player, counts before a command, and the file of scores.
 *
 * Every move of yours is one of all robots, straight towards you.  Those that collide
 * become a heap of junk, and a heap stops others.  A move that would be your last is
 * refused; if there is no other, teleport.
 *
 * Copyright (c) 1980, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
  */
#include "common.h"

/*
 * miscellaneous constants
 */

#define Y_FIELDSIZE	23
#define X_FIELDSIZE	60
#define MAXLEVELS	4
#define MAXROBOTS	(MAXLEVELS * 10)
#define ROB_SCORE	10

#define X_OFFSET	2		/* of the field on the screen, in cells */

typedef struct {
	int y, x;
} COORD;

/* 8 x 8 pixels, bit 0 is the leftmost */
static const unsigned int NOTHING[8];
static const unsigned int ROBOT[8] = {0x3c, 0x7e, 0x5a, 0x7e, 0x3c, 0x7e, 0x5a, 0x66};
static const unsigned int HEAP[8] = {0x00, 0x00, 0x10, 0x2c, 0x5a, 0x7e, 0xdb, 0xff};
static const unsigned int PLAYER[8] = {0x18, 0x18, 0x7e, 0x99, 0x18, 0x3c, 0x24, 0x66};

static int Dead;			/* Player is now dead */
static int Running;			/* Currently in the middle of a run */
static int Waiting;			/* Player is waiting for end */
static int Run_y, Run_x;		/* The direction we are running */
static int Quit;

static int Field[Y_FIELDSIZE][X_FIELDSIZE];	/* the playing field itself */

static int Level;			/* Current level */
static int Num_robots;			/* Number of robots left */
static int Wait_bonus;			/* bonus for waiting */

static unsigned int Score, Best;

static COORD My_pos;			/* Player's current position */
static COORD Robots[MAXROBOTS];		/* Robots' current positions */

static void put(int y, int x, const unsigned int *picture)
{
	volatile unsigned int *word;
	int i;

	x += X_OFFSET;
	word = HACK_SCREEN + y * 256 + (x >> 1);
	if (x & 1)
		for (i = 0; i < 8; i++) {
			*word = (*word & 0x00ff) | *picture++ << 8;
			word += 32;
		}
	else
		for (i = 0; i < 8; i++) {
			*word = (*word & 0xff00U) | *picture++;
			word += 32;
		}
}

static void message(const char *s)
{
	text(X_OFFSET, 24, "                                                            ");
	text(X_OFFSET, 24, s);
}

/*
 * add_score:
 *	Add a score to the overall point total
 */
static void add_score(int add)
{
	Score += add;
	if (Score > Best)
		Best = Score;
	number(55, 26, (unsigned long)Score, 6);
	number(55, 28, (unsigned long)Best, 6);
}

/*
 * init_field:
 *	Lay down the initial pattern which is constant across all levels,
 *	and initialize all the global variables.
 */
static void init_field(void)
{
	int x, right, bottom;

	Dead = 0;
	Quit = 0;
	Score = 0;
	hack_screen_clear();
	x = X_OFFSET * 8 + 4;
	right = (X_OFFSET + X_FIELDSIZE) * 8 + 2;
	bottom = Y_FIELDSIZE * 8 + 2;
	rect(x, 4, right - x, 2, SET);
	rect(x, bottom, right - x, 2, SET);
	rect(x, 4, 2, bottom - 4, SET);
	rect(right, 4, 2, bottom - 2, SET);
	text(2, 26, "y k u  or arrows        t or B  teleport      SCORE");
	text(2, 28, "h   l  with shift: run  w or Y  to the end    BEST");
	text(2, 30, "b j n  q: quit          . or A  stay          LEVEL");
}

/*
 * rnd_pos:
 *	Pick a random, unoccupied position
 */
static COORD *rnd_pos(void)
{
	static COORD pos;

	do {
		pos.y = below(Y_FIELDSIZE - 1) + 1;
		pos.x = below(X_FIELDSIZE - 1) + 1;
	} while (Field[pos.y][pos.x] != 0);
	return &pos;
}

/*
 * make_level:
 *	Make the current level
 */
static void make_level(void)
{
	int i, x;
	COORD *cp;

	Running = 0;
	Waiting = 0;
	Wait_bonus = 0;
	for (i = 1; i < Y_FIELDSIZE; i++)
		for (x = 1; x < X_FIELDSIZE; x++) {
			Field[i][x] = 0;
			put(i, x, NOTHING);
		}
	for (cp = Robots; cp < &Robots[MAXROBOTS]; cp++)
		cp->y = -1;
	if ((i = Level * 10) > MAXROBOTS)
		i = MAXROBOTS;
	Num_robots = i;
	while (i-- > 0) {
		cp = rnd_pos();
		Robots[i] = *cp;
		Field[cp->y][cp->x]++;
		put(cp->y, cp->x, ROBOT);
	}
	My_pos = *rnd_pos();
	put(My_pos.y, My_pos.x, PLAYER);
}

/*
 * sign:
 *	Return the sign of the number
 */
static int sign(int n)
{
	return n < 0 ? -1 : n > 0;
}

/*
 * move_robots:
 *	Move the robots around
 */
static void move_robots(void)
{
	COORD *rp;

	for (rp = Robots; rp < &Robots[MAXROBOTS]; rp++) {
		if (rp->y < 0)
			continue;
		put(rp->y, rp->x, NOTHING);
		Field[rp->y][rp->x]--;
		rp->y += sign(My_pos.y - rp->y);
		rp->x += sign(My_pos.x - rp->x);
		Field[rp->y][rp->x]++;
	}
	for (rp = Robots; rp < &Robots[MAXROBOTS]; rp++)
		if (rp->y < 0)
			continue;
		else if (rp->y == My_pos.y && rp->x == My_pos.x) {
			Dead = 1;
			put(rp->y, rp->x, ROBOT);
		} else if (Field[rp->y][rp->x] > 1) {
			put(rp->y, rp->x, HEAP);
			rp->y = -1;
			Num_robots--;
			if (Waiting)
				Wait_bonus++;
			add_score(ROB_SCORE);
		} else
			put(rp->y, rp->x, ROBOT);
}

/*
 * eaten:
 *	Player would get eaten at this place
 */
static int eaten(int py, int px)
{
	int x, y;

	for (y = py - 1; y <= py + 1; y++) {
		if (y <= 0 || y >= Y_FIELDSIZE)
			continue;
		for (x = px - 1; x <= px + 1; x++) {
			if (x <= 0 || x >= X_FIELDSIZE)
				continue;
			if (Field[y][x] == 1)
				return 1;
		}
	}
	return 0;
}

static int may_go(int y, int x)
{
	return y > 0 && y < Y_FIELDSIZE && x > 0 && x < X_FIELDSIZE &&
	    Field[y][x] <= 0 && !eaten(y, x);
}

/*
 * must_telep:
 *	Must I teleport; i.e., is there anywhere I can move without
 * being eaten?
 */
static int must_telep(void)
{
	int x, y;

	for (y = -1; y <= 1; y++)
		for (x = -1; x <= 1; x++)
			if (may_go(My_pos.y + y, My_pos.x + x))
				return 0;
	return 1;
}

/*
 * do_move:
 *	Execute a move
 */
static int do_move(int dy, int dx)
{
	if (!may_go(My_pos.y + dy, My_pos.x + dx)) {
		if (Running)
			Running = 0;
		else
			message(must_telep() ? "They have you: teleport!" : "Not there.");
		return 0;
	}
	put(My_pos.y, My_pos.x, NOTHING);
	My_pos.y += dy;
	My_pos.x += dx;
	put(My_pos.y, My_pos.x, PLAYER);
	return 1;
}

static void teleport(void)
{
	Running = 0;
	put(My_pos.y, My_pos.x, NOTHING);
	My_pos = *rnd_pos();
	put(My_pos.y, My_pos.x, PLAYER);
	message("Teleport!");
}

/* A command as a character.  Of a controller, wait a little, as the two buttons of a
 * diagonal do not come at the same instant; a key that stays down repeats. */
static int command(void)
{
	static int last;
	static const char ways[9] = {'y', 'k', 'u', 'h', '.', 'l', 'b', 'j', 'n'};
	unsigned int pad;
	int c, i, way;

	c = hack_getkey();
	for (i = 0; c && c == last && i < 15; i++) {
		frame(FRAME);
		random();
		c = hack_getkey();
	}
	last = c;
	while (!c) {
		frame(FRAME);
		random();
		c = hack_getkey();
	}
	if (c > 0) {
		last = c;
		switch (c) {
		case 130: return 'h';
		case 131: return 'k';
		case 132: return 'l';
		case 133: return 'j';
		}
		return c;
	}
	pad = 0;
	for (i = 0; i < 4; i++) {
		pad |= hack_pad();
		last = hack_getkey();
		frame(FRAME);
	}
	if (pad & PAD_A)
		return '.';
	if (pad & PAD_B)
		return 't';
	if (pad & PAD_Y)
		return 'w';
	way = 4;
	if (pad & PAD_UP)
		way -= 3;
	if (pad & PAD_DOWN)
		way += 3;
	if (pad & PAD_LEFT)
		way--;
	if (pad & PAD_RIGHT)
		way++;
	return way == 4 ? 0 : ways[way];
}

/*
 * get_move:
 *	Get and execute a move from the player
 */
static void get_move(void)
{
	static const char keys[10] = "ykuh.lbjn";
	int c, i, dy, dx;

	if (Waiting) {
		frame(FRAME * 2);
		return;
	}
	for (;;) {
		if (Running) {
			frame(FRAME * 2);
			if (do_move(Run_y, Run_x))
				return;
			continue;
		}
		c = command();
		if (!c)
			continue;
		message("");
		if (c == ' ')
			c = '.';
		if (c == 'q' || c == 'Q') {
			Quit = 1;
			return;
		}
		if (c == 'w' || c == 'W') {
			Waiting = 1;
			return;
		}
		if (c == 't' || c == 'T') {
			teleport();
			return;
		}
		if (c == '>' || (c >= 'A' && c <= 'Z')) {
			c = c == '>' ? '.' : c + 'a' - 'A';
			Running = 1;
		}
		dy = -1;
		dx = -1;
		for (i = 0; i < 9 && keys[i] != c; i++)
			if (++dx > 1) {
				dx = -1;
				dy++;
			}
		if (i == 9) {
			Running = 0;
			continue;
		}
		Run_y = dy;
		Run_x = dx;
		if (do_move(dy, dx))
			return;
	}
}

/*
 * play_level:
 *	Let the player play the current level
 */
static void play_level(void)
{
	while (!Dead && !Quit && Num_robots > 0) {
		get_move();
		if (Quit)
			return;
		if (Field[My_pos.y][My_pos.x] != 0)
			Dead = 1;
		if (!Dead)
			move_robots();
	}

	/*
	 * if the player didn't die, add on the possible bonuses
	 */
	if (!Dead && Wait_bonus != 0) {
		add_score(Wait_bonus);
		message("Wait bonus:");
		number(14, 24, (unsigned long)Wait_bonus, 3);
	}
}

static void title(void)
{
	hack_screen_clear();
	text(28, 6, "ROBOTS");
	put(9, 14, PLAYER);
	text(20, 9, "you");
	put(11, 14, ROBOT);
	text(20, 11, "a robot: follows whenever you move");
	put(13, 14, HEAP);
	text(20, 13, "junk: robots that collided");
	text(20, 18, "START, Enter or A to begin");
	wait_button(PAD_START | PAD_A);
	while (hack_getkey())
		frame(FRAME);
}

int main(void)
{
	for (;;) {
		title();
		init_field();
		add_score(0);
		Level = 1;
		for (;;) {
			number(55, 30, (unsigned long)Level, 6);
			make_level();
			play_level();
			if (Dead || Quit)
				break;
			Level++;
		}
		message(Dead ? "AARRrrgghhhh....   START or Enter" : "START or Enter");
		wait_button(PAD_START);
	}
}
