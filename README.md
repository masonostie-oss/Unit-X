# Ironfall - Phase 1 (Gauntlet slice)
core/     portable C99 sim: fx32 20.12, no floats, pilot movement (wall-run, double-jump, slide-hop), carbine, 64 m Gauntlet room, RLE ghosts
ow-core/  pinned copy of the shared Ostie Works core (fixed-point math, sin table, CRC-32 and more). Ironfall uses its math and CRC.
          Don't edit it here: refresh it with `tools/sync-ow-core.sh /path/to/checkout` (see ow-core/PINNED for where it came from).
tests/    `make test`: replays a 3000-tick run from its ghost, checks the state CRC every tick, and checks the end state's check number
pc/       Windows front end (Win32 + OpenGL): `make windows` (MinGW) builds build/Ironfall.exe
nds/      DS/DSi front end (libnds): `make -f Makefile.ds` (BlocksDS) builds build/Ironfall.nds

GitHub builds all three on every push (Actions tab, "build"); the .exe and .nds are attached to each run as artifacts.
The window, input and timing (PC) and start-up and clock (DS) come from ow-core/plat/, shared with Voxel X.
