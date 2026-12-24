# Ironfall - Phase 1 (Gauntlet slice)
core/     portable C99 sim: fx32 20.12, no floats, pilot movement (wall-run, double-jump, slide-hop), carbine, 64 m Gauntlet room, RLE ghosts, best run saved as best.orp
ow-core/  pinned copy of the shared Ostie Works core (fixed-point math, sin table, CRC-32 and more), now 0.3.0. Ironfall uses its math, CRC, replay files and fixed step.
          Don't edit it here: refresh it with `tools/sync-ow-core.sh /path/to/Studio-X` (see ow-core/PINNED for where it came from).
tests/    `make test`: replays a 3000-tick run from its ghost, checks the state CRC every tick, checks the end state's check number,
          sweeps wall-run jumps, and saves, loads and damages best.orp; then checks the DSi camera against the sim
pc/       Windows front end (Win32 + OpenGL): `make windows` (MinGW) builds build/Ironfall.exe
nds/      DS/DSi front end (libnds): `make -f Makefile.ds` (BlocksDS) builds build/Ironfall.nds

GitHub builds all three on every push (Actions tab, "build"); the .exe and .nds are attached to each run as artifacts.
The window, input and timing (PC) and start-up and clock (DS) come from ow-core/plat/, shared with Voxel X.
