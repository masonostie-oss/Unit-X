# Ironfall (Unit-X).  make test | make windows | make -f Makefile.ds
# ow-core/ is a pinned copy of the shared Ostie Works core (see ow-core/PINNED and tools/sync-ow-core.sh).
OW     := ow-core/ow_fx.c ow-core/ow_fxmath.c ow-core/ow_crc.c ow-core/ow_replay.c
OWH    := $(wildcard ow-core/*.h)
CORE   := core/ow_game.c core/if_best.c $(OW)
COREH  := core/ow_game.h core/if_best.h core/if_math.h $(OWH)
CFLAGS := -std=c99 -Wall -Wextra -O2 -Iow-core -Icore
WINCC  ?= x86_64-w64-mingw32-gcc

all: test windows

test: build/test_core build/test_view float-guard
	$(MAKE) -C ow-core
	./build/test_core
	./build/test_view

build/test_core: $(CORE) $(COREH) tests/test_core.c
	@mkdir -p build
	$(CC) $(CFLAGS) $(CORE) tests/test_core.c -o $@ -lm

# the DSi camera against the sim: up, right and the shot go where the screen shows them
build/test_view: $(CORE) $(COREH) nds/nds_view.h tests/test_view.c
	@mkdir -p build
	$(CC) $(CFLAGS) $(CORE) tests/test_view.c -o $@ -lm

# the simulation must never use floating point at run time
float-guard:
	@sh ow-core/kit/float-guard.sh core ow-core

windows: build/Ironfall.exe

build/Ironfall.exe: $(CORE) $(COREH) pc/win_main.c ow-core/plat/ow_win.c
	@mkdir -p build
	$(WINCC) $(CFLAGS) -mwindows -static -s $(CORE) ow-core/plat/ow_win.c pc/win_main.c -o $@ -lopengl32 -lgdi32 -luser32 -lshell32 -lm

clean:
	rm -rf build ow-core/build

.PHONY: all test float-guard windows clean
