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

# The chess engine is a submodule, compiled as it is; mcu-max-hack/ has the headers it needs.
ENGINE = mcu-max/src/mcu-max.c
ENGINE_FLAGS = --std=c99 -Imcu-max-hack -Imcu-max/src
chess.elf chess.asm: $(ENGINE) $(wildcard mcu-max-hack/*.h)
chess.elf chess.asm: CC_HACK += $(ENGINE_FLAGS)

$(ENGINE):
	git submodule update --init mcu-max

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

# the engine plays the same moves here and there
test-chess: test-engine
test-engine: tests/engine.elf tests/engine.run
	@here=$$(tests/engine.run); \
	there=$$($(HACKEMU)/emulator/hackemu -n 2000000000 -d R13 $< 2>&1 | \
	    sed -n 's/^RAM.*= *\([-0-9]*\) .*/\1/p'); \
	echo "engine: $$there on the Hack, $$here here"; test "$$here" = "$$there"

tests/engine.elf: tests/engine.c $(ENGINE) $(wildcard mcu-max-hack/*.h) $(RUNTIME)
	$(CC_HACK) $(ENGINE_FLAGS) -w $< $(ENGINE) -o $@

tests/engine.run: tests/engine.c $(ENGINE)
	gcc -O2 -w -Imcu-max/src $^ -o $@

# make play, or make play GAME=hacktris
GAME ?= invaders
play: $(GAME).elf
	$(HACKEMU)/gui/hackgui $<

clean:
	rm -f *.elf tests/*.elf *.hex *.hack *.asm tests/play tests/*.run

.PHONY: all test test-engine play clean $(ALL:%=test-%)
