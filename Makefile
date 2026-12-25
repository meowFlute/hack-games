# make        .hex files for hackgui, .elf files for hackdbg, and .hack and .asm files
#             for the nand2tetris web IDE
# make play   in the emulator window; make play GAME=hacktris
# make test   programs play the games; make test-hacktris
# hackcc and hackemu are repositories of their own, expected beside this one.
HACKCC  ?= $(abspath ../hackcc)
HACKEMU ?= $(abspath ../hackemu)
CC_HACK = $(HACKCC)/scripts/hack-cc
GAMES   = pong hacktris snake 2048 robots chess
ALL     = invaders $(GAMES)
RUNTIME = $(wildcard $(HACKCC)/toolchain/runtime/*) $(wildcard $(HACKCC)/toolchain/include/*) $(CC_HACK)
CORE    = $(addprefix $(HACKEMU)/emulator/, hack.c hackmap.c hackelf.c hackvar.c)
CHECK   = gcc -O2 -std=c11 -D_POSIX_C_SOURCE=200809L -I$(HACKEMU)/emulator

all: $(ALL:=.hex) $(ALL:=.elf) $(ALL:=.hack) $(ALL:=.asm)

# hack-cc writes the format that the suffix tells; .asm cannot be converted from .elf
invaders.elf invaders.asm: invaders.c $(RUNTIME)
	$(CC_HACK) $< -o $@

$(GAMES:=.elf): %.elf: %.c common.c common.h $(RUNTIME)
	$(CC_HACK) $(filter-out $(RUNTIME), $(filter %.c, $^)) -o $@

$(GAMES:=.asm): %.asm: %.c common.c common.h $(RUNTIME)
	$(CC_HACK) $(filter-out $(RUNTIME), $(filter %.c, $^)) -o $@

chess.elf chess.asm: mcu-max.c mcu-max.h

%.hex: %.elf
	$(HACKCC)/binutils/hack-objcopy $< $@

%.hack: %.elf
	$(HACKCC)/binutils/hack-objcopy $< $@

# programs play the games with a virtual controller; test-pong, ... for one of them
test: $(ALL:%=test-%)

test-invaders: invaders.elf
	$(CHECK) tests/play.c $(CORE) -lm -o tests/play
	tests/play invaders.elf

$(GAMES:%=test-%): test-%: %.elf tests/%.c tests/harness.h
	$(CHECK) tests/$*.c $(CORE) -lm -o tests/$*.run
	tests/$*.run $<

# make play, or make play GAME=hacktris
GAME ?= invaders
play: $(GAME).elf
	$(HACKEMU)/gui/hackgui $<

clean:
	rm -f *.elf *.hex *.hack *.asm tests/play tests/*.run

.PHONY: all test play clean $(ALL:%=test-%)
