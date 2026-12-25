# make        .hex files for hackgui, and .elf files for hackdbg
# make play   in the emulator window
# hackcc and hackemu are repositories of their own, expected beside this one.
HACKCC  ?= $(abspath ../hackcc)
HACKEMU ?= $(abspath ../hackemu)
CC_HACK = $(HACKCC)/scripts/hack-cc
GAMES   = invaders

all: $(GAMES:=.hex) $(GAMES:=.elf)

%.elf: %.c $(wildcard $(HACKCC)/toolchain/runtime/*) $(wildcard $(HACKCC)/toolchain/include/*) $(CC_HACK)
	$(CC_HACK) $< -o $@

%.hex: %.elf
	$(HACKCC)/binutils/hack-objcopy $< $@

# a program plays the game with a virtual controller
test: invaders.elf
	gcc -O2 -std=c11 -D_POSIX_C_SOURCE=200809L -I$(HACKEMU)/emulator tests/play.c \
	    $(addprefix $(HACKEMU)/emulator/, hack.c hackmap.c hackelf.c hackvar.c) -lm -o tests/play
	tests/play invaders.elf

play: invaders.elf
	$(HACKEMU)/gui/hackgui invaders.elf

clean:
	rm -f *.elf *.hex tests/play

.PHONY: all test play clean
