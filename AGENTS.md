# hack-games — notes for agents

Games in C for the Hack computer of nand2tetris; the README lists them. The owner prefers C.

Needs [hackcc](https://github.com/meowFlute/hackcc) and
[hackemu](https://github.com/meowFlute/hackemu), built, in `../hackcc` and `../hackemu`, or
where `HACKCC` and `HACKEMU` say. All of them are submodules of nand2tetris_verilog.

```sh
make            # GAME.elf (with debug information), GAME.hex, and GAME.hack and GAME.asm for the web IDE
make play GAME=pong     # in hackgui
make -j4 test           # tests/NAME.c plays each game with a virtual controller
make test-pong          # one of them
tests/pong.run pong.elf screen.pbm      # the same, with a picture of the screen
../hackemu/emulator/hackdbg invaders.elf
../hackcc/binutils/hack-size invaders.elf
```

## The machine, for a game

- `char`, `int` and pointers are 16 bits, one word each; `sizeof(char) == sizeof(int)`.
  32K words of ROM, 16K of RAM. No interrupts, no timer: time is counted in
  instructions, for hackgui's default clock of 10 MHz.
- Multiplication, division and variable shifts are calls of helpers, `float` and
  `double` are slow software. Prefer tables and additions.
- Screen: `HACK_SCREEN`, 512 x 256, 32 words a row, bit 0 is the leftmost pixel.
- `frame()` in `common.c` waits by counting turns of a loop (`wait_frame()` in invaders). If
  the compiler or the optimization level changes, measure it again; the tests of pong and
  hacktris print the instructions of a frame, which should be about 166,000.
- Input: `hack_pad()` in `<hackpad.h>`: 12 buttons in one keyboard word, or keys
  translated. `hack_getkey()` for the plain keyboard.
- API: hackcc's `toolchain/docs/libhack-api.md`.

## Files

- `common.c`: rectangles, large digits, text, random numbers, `frame()`, `pressed()` (buttons
  that went down) and `wait_button()`. All games but invaders use it.
- `invaders.c` stands alone. One loop per frame (about 160,000 instructions, which
  `tests/play.c` relies on). Sprites are 16 pixels wide, in `const` arrays.
- `mcu-max/` is the chess engine, a submodule of upstream's repository: do not change it.
  `chess.c` is the board. `mcu-max-hack/` has the headers it needs and hackcc lacks. There,
  `uint8_t` is `int`, not `unsigned`: comparisons rely on signed arithmetic. `make
  test-engine` compares its moves on the Hack with those on the PC; run it after updating.
- `2048.c`, `robots.c`: the rules are upstream's code, drawing and keys are ours. Keep the
  notices at the top of these files.

## Tests

`tests/harness.h` runs a game until it calls `frame()` again, so a test acts once a frame. It
reads `static` variables by name through the ELF file: after renaming one, change it in the
test. The tests know the rules themselves and compare.

A button counts as pressed only if the game has seen it released: hold it for a frame or
two, then let go for one.

## Adding a game

Write `NAME.c` with `common.h`, add it to `GAMES` in the Makefile, and `tests/NAME.c` that
plays it. Describe it in the README. Take code of others only under a licence that allows
it, and keep the notice.

After pushing here, nand2tetris_verilog needs a commit with the new revision.
