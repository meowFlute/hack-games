# hack-games — notes for agents

Games in C for the Hack computer of nand2tetris. So far one: `invaders.c`. The owner
prefers C.

Needs [hackcc](https://github.com/meowFlute/hackcc) and
[hackemu](https://github.com/meowFlute/hackemu), built, in `../hackcc` and `../hackemu`, or
where `HACKCC` and `HACKEMU` say. All of them are submodules of nand2tetris_verilog.

```sh
make            # GAME.elf (with debug information) and GAME.hex
make play       # in hackgui
make test       # tests/play.c plays with a virtual controller; must clear two levels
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
- `wait_frame()` counts cycles of a loop. If the compiler or the optimization level
  changes, measure it again.
- Input: `hack_pad()` in `<hackpad.h>`: 12 buttons in one keyboard word, or keys
  translated. `hack_getkey()` for the plain keyboard.
- API: hackcc's `toolchain/docs/libhack-api.md`.

## invaders.c

One loop per frame (about 160,000 instructions, which `tests/play.c` relies on).
Sprites are 16 pixels wide, in `const` arrays. `tests/play.c` reads the game's `static`
variables by name through the ELF file: after renaming one, change it there.

## Adding a game

Put `NAME.c` here, add it to `GAMES` in the Makefile, and a test that plays it.
Describe it in the README.

After pushing here, nand2tetris_verilog needs a commit with the new revision.
