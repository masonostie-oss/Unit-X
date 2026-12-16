test:
	gcc -std=c99 -O2 tests/test_core.c core/ow_game.c core/ow_sintab.c -o tests/test_core && ./tests/test_core
