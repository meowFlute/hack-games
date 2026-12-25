# hack-games

Games for the Hack computer of [nand2tetris](https://www.nand2tetris.org/), in C. They are
played with a SNES controller, or on the keyboard: the arrows, space for A, x for B, Enter
for START.

* **invaders** — shoot them before they land. Left and right move, A or B fires, START
  pauses.
* **pong** — to 11 points, against the computer, or two players on one controller: up and
  down against X and B.
* **hacktris** — left and right move, down is faster, up drops, A and B turn. Shows where the
  piece will land.
* **snake** — eat apples, but not yourself. From [HackOS](https://github.com/meowFlute/hackos).
* **2048** — the arrows slide the tiles. From [2048.c](https://github.com/mevdschee/2048.c).
* **robots** — make the robots run into each other before they catch you. The BSD Unix
  game; arrows, or `y k u h l b j n` for all eight directions, `t` teleports, `w` waits for
  the end.
* **chess** — against [mcu-max](https://github.com/Gissio/mcu-max), in three levels; it thinks
  for some seconds. The arrows move the frame, A takes a piece and puts it down.

Needs the compiler [hackcc](https://github.com/meowFlute/hackcc) and the emulators
[hackemu](https://github.com/meowFlute/hackemu), in `../hackcc` and `../hackemu` or
where `HACKCC` and `HACKEMU` say.

    make play GAME=hacktris       # in hackgui
    make -j4 test               # programs play with a virtual controller

`make` also writes `NAME.hack` and `NAME.asm`, which can be loaded in the CPU emulator of the
[nand2tetris web IDE](https://nand2tetris.github.io/web-ide/).

## Licences

Ours is in [LICENSE](LICENSE). Parts by others keep theirs, printed in full at the top of the
file: the rules in `2048.c` (Maurits van der Schee, MIT) and `robots.c` (Ken Arnold and the University of California,
BSD). The submodule `mcu-max` (Gissio, after micro-Max by H.G. Muller) is under the MIT
licence, in its own `LICENSE`.
