# PC build: make (needs SDL2 dev). Windows .exe later via MinGW: make CC=x86_64-w64-mingw32-gcc
CC ?= gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra
all: ironfall
ironfall: pc_main.c ../core/ow_game.c ../core/ow_sintab.c
	$(CC) $(CFLAGS) $$(sdl2-config --cflags) $^ -o $@ $$(sdl2-config --libs) -lm
