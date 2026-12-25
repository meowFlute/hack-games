/* common.h -- what the games share: rectangles, digits, text, time, buttons. */
#ifndef COMMON_H
#define COMMON_H

#include <hack.h>
#include <hackpad.h>

/* Turns of the loop in frame(), of 19 instructions, for 1/60 s at 10 MHz, less some for
 * the game's own work.  Measured for hackcc -O1; tests print the instructions of a frame. */
#define FRAME 8600

enum { CLEAR, SET, FLIP };

extern unsigned int ticks;		/* calls of frame(); the tests wait for them */
extern unsigned int seed;

void frame(int turns);			/* wait */
unsigned int pressed(void);		/* buttons that went down since the last call */
unsigned int wait_button(unsigned int which);	/* let go, then press; returns it */

unsigned int random(void);
int below(int n);			/* a random number, 0 to n - 1 */

void rect(int x, int y, int w, int h, int how);
void digits(int x, int y, unsigned long n, int size, int how);	/* 3 x 5 dots, 4 apart */
int digits_of(unsigned long n);
void text(int column, int row, const char *s);
void number(int column, int row, unsigned long n, int width);	/* at the right */

#endif
