/* 2048.c -- slide the tiles together.
 *
 * The arrows slide all tiles; two alike become one of twice the value.  START begins
 * again.  The rules, from findTarget() to addRandom(), are from the console version by
 * Maurits van der Schee, https://github.com/mevdschee/2048.c; drawing and keys are for
 * the Hack computer.
 *
 * The MIT License (MIT)
 *
 * Copyright (c) 2024 Maurits van der Schee
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "common.h"

#define SIZE 4

enum { LEFT = 128, TOP = 26, WIDTH = 64, HEIGHT = 56 };

static int board[SIZE][SIZE];		/* [x][y]: 0 is empty, n is a tile of 2 to the n */
static int shown[SIZE][SIZE];
static unsigned long score, best;

/* ---- the rules, from 2048.c ---- */

static int findTarget(int array[SIZE], int x, int stop)
{
	int t;
	// if the position is already on the first, don't evaluate
	if (x == 0)
	{
		return x;
	}
	for (t = x - 1;; t--)
	{
		if (array[t] != 0)
		{
			if (array[t] != array[x])
			{
				// merge is not possible, take next position
				return t + 1;
			}
			return t;
		}
		else
		{
			// we should not slide further, return this one
			if (t == stop)
			{
				return t;
			}
		}
	}
}

static int slideArray(int array[SIZE], unsigned long *score)
{
	int success = 0;
	int x, t, stop = 0;

	for (x = 0; x < SIZE; x++)
	{
		if (array[x] != 0)
		{
			t = findTarget(array, x, stop);
			// if target is not original position, then move or merge
			if (t != x)
			{
				// if target is zero, this is a move
				if (array[t] == 0)
				{
					array[t] = array[x];
				}
				else if (array[t] == array[x])
				{
					// merge (increase power of two)
					array[t]++;
					// increase score
					*score += 1UL << array[t];
					// set stop to avoid double merge
					stop = t + 1;
				}
				array[x] = 0;
				success = 1;
			}
		}
	}
	return success;
}

static void rotateBoard(int board[SIZE][SIZE])
{
	int i, j, n = SIZE;
	int tmp;
	for (i = 0; i < n / 2; i++)
	{
		for (j = i; j < n - i - 1; j++)
		{
			tmp = board[i][j];
			board[i][j] = board[j][n - i - 1];
			board[j][n - i - 1] = board[n - i - 1][n - j - 1];
			board[n - i - 1][n - j - 1] = board[n - j - 1][i];
			board[n - j - 1][i] = tmp;
		}
	}
}

static int moveUp(int board[SIZE][SIZE], unsigned long *score)
{
	int success = 0;
	int x;
	for (x = 0; x < SIZE; x++)
	{
		success |= slideArray(board[x], score);
	}
	return success;
}

static int moveLeft(int board[SIZE][SIZE], unsigned long *score)
{
	int success;
	rotateBoard(board);
	success = moveUp(board, score);
	rotateBoard(board);
	rotateBoard(board);
	rotateBoard(board);
	return success;
}

static int moveDown(int board[SIZE][SIZE], unsigned long *score)
{
	int success;
	rotateBoard(board);
	rotateBoard(board);
	success = moveUp(board, score);
	rotateBoard(board);
	rotateBoard(board);
	return success;
}

static int moveRight(int board[SIZE][SIZE], unsigned long *score)
{
	int success;
	rotateBoard(board);
	rotateBoard(board);
	rotateBoard(board);
	success = moveUp(board, score);
	rotateBoard(board);
	return success;
}

static int findPairDown(int board[SIZE][SIZE])
{
	int success = 0;
	int x, y;
	for (x = 0; x < SIZE; x++)
	{
		for (y = 0; y < SIZE - 1; y++)
		{
			if (board[x][y] == board[x][y + 1])
				return 1;
		}
	}
	return success;
}

static int countEmpty(int board[SIZE][SIZE])
{
	int x, y;
	int count = 0;
	for (x = 0; x < SIZE; x++)
	{
		for (y = 0; y < SIZE; y++)
		{
			if (board[x][y] == 0)
			{
				count++;
			}
		}
	}
	return count;
}

static int gameEnded(int board[SIZE][SIZE])
{
	int ended = 1;
	if (countEmpty(board) > 0)
		return 0;
	if (findPairDown(board))
		return 0;
	rotateBoard(board);
	if (findPairDown(board))
		ended = 0;
	rotateBoard(board);
	rotateBoard(board);
	rotateBoard(board);
	return ended;
}

static void addRandom(int board[SIZE][SIZE])
{
	int x, y;
	int r, len = 0;
	int n, list[SIZE * SIZE][2];

	for (x = 0; x < SIZE; x++)
	{
		for (y = 0; y < SIZE; y++)
		{
			if (board[x][y] == 0)
			{
				list[len][0] = x;
				list[len][1] = y;
				len++;
			}
		}
	}

	if (len > 0)
	{
		r = below(len);
		x = list[r][0];
		y = list[r][1];
		n = below(10) / 9 + 1;
		board[x][y] = n;
	}
}

static void initBoard(int board[SIZE][SIZE])
{
	int x, y;
	for (x = 0; x < SIZE; x++)
	{
		for (y = 0; y < SIZE; y++)
		{
			board[x][y] = 0;
		}
	}
	addRandom(board);
	addRandom(board);
}

/* ---- the Hack computer ---- */

/* The frame grows with the value; from 128 on tiles are black. */
static void drawTile(int x, int y, int value)
{
	int size, wide, border, ink;
	unsigned long n;

	x = LEFT + x * WIDTH + 2;
	y = TOP + y * HEIGHT + 2;
	rect(x, y, WIDTH - 4, HEIGHT - 4, CLEAR);
	if (!value) {
		rect(x + 28, y + 24, 4, 4, SET);
		return;
	}
	rect(x, y, WIDTH - 4, HEIGHT - 4, SET);
	ink = CLEAR;
	if (value < 7) {
		border = value;
		rect(x + border, y + border, WIDTH - 4 - 2 * border, HEIGHT - 4 - 2 * border, CLEAR);
		ink = SET;
	} else if (value > 7) {			/* white lines: 256 has one, 512 two ... */
		for (border = 2; border < 2 * (value - 6) && border < 12; border += 2) {
			rect(x + 4, y + border, WIDTH - 12, 1, CLEAR);
			rect(x + 4, y + HEIGHT - 5 - border, WIDTH - 12, 1, CLEAR);
		}
	}
	n = 1UL << value;
	wide = digits_of(n);
	size = wide <= 2 ? 5 : wide == 3 ? 4 : wide == 4 ? 3 : 2;
	digits(x + 30 - ((4 * wide - 1) * size >> 1), y + 26 - (5 * size >> 1), n, size, ink);
}

static void drawBoard(void)
{
	int x, y;

	for (x = 0; x < SIZE; x++)
		for (y = 0; y < SIZE; y++)
			if (shown[x][y] != board[x][y]) {
				shown[x][y] = board[x][y];
				drawTile(x, y, board[x][y]);
			}
	if (score > best)
		best = score;
	number(22, 1, score, 7);
	number(41, 1, best, 7);
}

static int highest(void)
{
	int x, y, most;

	most = 0;
	for (x = 0; x < SIZE; x++)
		for (y = 0; y < SIZE; y++)
			if (board[x][y] > most)
				most = board[x][y];
	return most;
}

static void play(void)
{
	unsigned int pad;
	int moved, won, x, y;

	hack_screen_clear();
	text(16, 1, "SCORE");
	text(36, 1, "BEST");
	rect(LEFT - 4, TOP - 4, SIZE * WIDTH + 8, SIZE * HEIGHT + 8, SET);
	rect(LEFT - 2, TOP - 2, SIZE * WIDTH + 4, SIZE * HEIGHT + 4, CLEAR);
	for (x = 0; x < SIZE; x++)
		for (y = 0; y < SIZE; y++)
			shown[x][y] = -1;
	score = 0;
	won = 0;
	initBoard(board);
	drawBoard();
	while (!gameEnded(board)) {
		pad = wait_button(PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT | PAD_START);
		if (pad & PAD_START)
			return;
		if (pad & PAD_UP)
			moved = moveUp(board, &score);
		else if (pad & PAD_DOWN)
			moved = moveDown(board, &score);
		else if (pad & PAD_LEFT)
			moved = moveLeft(board, &score);
		else
			moved = moveRight(board, &score);
		if (!moved)
			continue;
		drawBoard();
		frame(FRAME * 2);		/* to see it before the new tile comes */
		addRandom(board);
		drawBoard();
		if (!won && highest() == 11) {
			won = 1;
			text(50, 14, "2048!");
			text(50, 16, "Well done.");
			text(50, 17, "Go on ...");
		}
	}
	text(50, 20, "GAME OVER");
	text(50, 22, "START: again");
	wait_button(PAD_START);
}

int main(void)
{
	hack_screen_clear();
	digits(212, 60, 2048UL, 6, SET);
	text(22, 15, "the arrows slide tiles");
	text(20, 18, "START or Enter to begin");
	wait_button(PAD_START | PAD_A);
	for (;;)
		play();
}
