/* pong.c -- the first to have 11 points wins.
 *
 * One player: up and down move the left paddle.  Two players share a controller: the
 * left one has up and down, the right one X and B, which are above each other on a
 * SNES pad.  Where the ball meets the paddle decides its angle, and each return makes
 * it faster.  START pauses.
 */
#include "common.h"

enum {
	TOP = 4, BOTTOM = 252, BALL = 8, PADDLE = 40, WIN = 11,
	LEFT_X = 24, RIGHT_X = 480,		/* of the paddles, 8 wide */
	SPEED = 5, CPU_SPEED = 3,
	SERVE = 48, FASTEST = 112		/* sixteenths of a pixel each frame */
};

static int paddle[2];			/* y of the upper end */
static int points[2];
static int ball_x, ball_y, speed_x, speed_y;	/* sixteenths of a pixel */
static int players;
static int aim;				/* where on its paddle the computer wants the ball */

/* All is drawn by exchanging pixels, so the ball passes over net and points unharmed. */
static void draw_ball(void)
{
	rect(ball_x >> 4, ball_y >> 4, BALL, BALL, FLIP);
}

static void draw_points(void)
{
	digits(points[0] > 9 ? 156 : 188, 16, (unsigned long)points[0], 8, FLIP);
	digits(300, 16, (unsigned long)points[1], 8, FLIP);
}

/* Only the ends of the paddle change. */
static void move_paddle(int side, int by)
{
	int x, y, old;

	old = paddle[side];
	y = old + by;
	if (y < TOP)
		y = TOP;
	if (y > BOTTOM - PADDLE)
		y = BOTTOM - PADDLE;
	x = side ? RIGHT_X : LEFT_X;
	if (y > old) {
		rect(x, old, 8, y - old, FLIP);
		rect(x, old + PADDLE, 8, y - old, FLIP);
	} else if (y < old) {
		rect(x, y, 8, old - y, FLIP);
		rect(x, y + PADDLE, 8, old - y, FLIP);
	}
	paddle[side] = y;
}

/* It looks only when the ball is over the net, or nobody would ever beat it. */
static void computer(void)
{
	int by;

	if (speed_x < 0 || ball_x < 256 * 16)
		return;
	by = (ball_y >> 4) + BALL / 2 + aim - (paddle[1] + PADDLE / 2);
	if (by > CPU_SPEED)
		by = CPU_SPEED;
	if (by < -CPU_SPEED)
		by = -CPU_SPEED;
	move_paddle(1, by);
}

/* The ball is at the front of a paddle: does it come back? */
static int meets(int side)
{
	int off;

	off = (ball_y >> 4) + BALL / 2 - (paddle[side] + PADDLE / 2);
	if (off <= -(PADDLE + BALL) / 2 || off >= (PADDLE + BALL) / 2)
		return 0;
	speed_y = (off << 2) + below(7) - 3;
	speed_x = -speed_x;
	if (speed_x < 0 && speed_x > -FASTEST)
		speed_x -= 4;
	if (speed_x > 0 && speed_x < FASTEST)
		speed_x += 4;
	aim = below(37) - 18;
	return 1;
}

/* Returns the side that gets a point, or -1. */
static int move_ball(void)
{
	int old;

	old = ball_x;
	ball_x += speed_x;
	ball_y += speed_y;
	if (ball_y < TOP * 16) {
		ball_y = 2 * TOP * 16 - ball_y;
		speed_y = -speed_y;
	} else if (ball_y > (BOTTOM - BALL) * 16) {
		ball_y = 2 * (BOTTOM - BALL) * 16 - ball_y;
		speed_y = -speed_y;
	}
	if (ball_x < (LEFT_X + 8) * 16 && old >= (LEFT_X + 8) * 16 && meets(0))
		ball_x = 2 * (LEFT_X + 8) * 16 - ball_x;
	else if (ball_x > (RIGHT_X - BALL) * 16 && old <= (RIGHT_X - BALL) * 16 && meets(1))
		ball_x = 2 * (RIGHT_X - BALL) * 16 - ball_x;
	if (ball_x < 0)
		return 1;
	if (ball_x > (512 - BALL) * 16)
		return 0;
	return -1;
}

static void serve(int to)
{
	ball_x = (256 - BALL / 2) * 16;
	ball_y = (64 + below(128)) * 16;
	speed_x = to ? SERVE : -SERVE;
	speed_y = below(49) - 24;
	aim = below(37) - 18;
	draw_ball();
}

static void play(void)
{
	unsigned int pad, before;
	int wait, side, y;

	hack_screen_clear();
	rect(0, 0, 512, TOP, SET);
	rect(0, BOTTOM, 512, 256 - BOTTOM, SET);
	for (y = TOP + 4; y < BOTTOM; y += 16)
		rect(255, y, 2, 8, FLIP);
	for (side = 0; side < 2; side++) {
		points[side] = 0;
		paddle[side] = (TOP + BOTTOM - PADDLE) / 2;
		rect(side ? RIGHT_X : LEFT_X, paddle[side], 8, PADDLE, FLIP);
	}
	draw_points();
	serve(random() & 1);
	wait = 40;
	before = 0xffffU;
	for (;;) {
		frame(FRAME);
		pad = hack_pad();
		if (pad & ~before & PAD_START) {
			draw_ball();		/* text would cover it */
			text(29, 2, "PAUSE");
			wait_button(PAD_START);
			text(29, 2, "     ");
			draw_ball();
			pad = PAD_START;
		}
		before = pad;
		if (pad & PAD_UP)
			move_paddle(0, -SPEED);
		if (pad & PAD_DOWN)
			move_paddle(0, SPEED);
		if (players == 1)
			computer();
		else if (pad & PAD_X)
			move_paddle(1, -SPEED);
		else if (pad & PAD_B)
			move_paddle(1, SPEED);
		if (wait) {
			wait--;
			continue;
		}
		draw_ball();
		side = move_ball();
		if (side < 0) {
			draw_ball();
			continue;
		}
		draw_points();
		points[side]++;
		draw_points();
		if (points[side] == WIN)
			break;
		serve(!side);
		wait = 40;
	}
	if (players == 1)
		text(side ? 25 : 28, 14, side ? "THE COMPUTER WINS" : "YOU WIN");
	else
		text(23, 14, side ? "THE RIGHT PLAYER WINS" : "THE LEFT PLAYER WINS");
	text(20, 17, "START or Enter: another game");
	wait_button(PAD_START);
}

int main(void)
{
	for (;;) {
		players = 0;
		hack_screen_clear();
		text(30, 8, "PONG");
		text(12, 12, "A or space   one player: up and down move");
		text(12, 14, "B or x       two players on one controller:");
		text(25, 16, "up, down against X, B");
		text(12, 19, "START        pause");
		players = wait_button(PAD_A | PAD_B) & PAD_A ? 1 : 2;
		play();
	}
}
