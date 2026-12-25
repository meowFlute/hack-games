/* engine.c -- does mcu-max play the same moves on the Hack as here? Compiled for both; the
 * result is a checksum of the moves and of what they lead to. */
#include "mcu-max.h"
#ifndef __STDC_HOSTED__
#define __STDC_HOSTED__ 1
#endif
#if __STDC_HOSTED__
#include <stdio.h>
#endif

static const char *const positions[] = {
	"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
	"1n5k/P7/8/8/8/8/7p/K5N1 w - - 0 1",		/* promotions */
	"3r3k/2P1P3/8/8/8/8/2p1p3/3R3K b - - 0 1",
	"r3k2r/pppq1ppp/2n5/3pP3/8/2N5/PPP2PPP/R2QK2R w KQkq d6 0 1",
};

int main(void)
{
	unsigned long sum = 0;

	for (int i = 0; i < 4; i++) {
		mcumax_set_fen_position(positions[i]);
		for (int turn = 0; turn < 6; turn++) {
			mcumax_move m = mcumax_search_best_move(100, 3);

			sum = (sum * 31 + m.from) & 0xffffffff;
			sum = (sum * 31 + m.to) & 0xffffffff;
			if (!mcumax_play_move(m))
				break;
			sum = (sum * 31 + mcumax_get_piece(m.to)) & 0xffffffff;
			sum = (sum * 31 + mcumax_get_game_state()) & 0xffffffff;
		}
	}
	sum = (sum ^ sum >> 16) & 0x7fff;
#if __STDC_HOSTED__
	printf("%d\n", (int)sum);
	return 0;
#else
	return (int)sum;
#endif
}
