# Ironfall - Phase 1 (Gauntlet slice)
core/   portable C99 sim: fx32 20.12, no floats, pilot movement (wall-run, double-jump, slide-hop), carbine, 64 m Gauntlet room, RLE ghosts
tests/  make test: replays a 3000-tick run from its ghost and checks the state CRC every tick (bit-exact)
pc/     SDL2 frontend (not built here: no SDL2 in sandbox)   nds/  libnds frontend (not built here: no devkitARM)
