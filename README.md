# hack-games

Games for the Hack computer of [nand2tetris](https://www.nand2tetris.org/), in C.

* **invaders** — shoot them before they land. Left and right move, A or B fires, START
  pauses. On the keyboard: the arrows and space.

Needs the compiler [hackcc](https://github.com/meowFlute/hackcc) and the emulators
[hackemu](https://github.com/meowFlute/hackemu), in `../hackcc` and `../hackemu` or
where `HACKCC` and `HACKEMU` say.

    make play       # in hackgui
    make test       # a program plays with a virtual controller
