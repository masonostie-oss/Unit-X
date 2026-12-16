# Ironfall: Status, Plan and Open Issues
Last updated: 2026-12-15. Covers everything done in the first working session.

## 1. What this project is
Ironfall is a Titanfall-style movement shooter designed to run from one portable C99 simulation core on both a Nintendo DSi (.nds) and a PC (.exe). The full design is in `docs/ironfall_design.md`. Final .exe/.nds builds are deliberately deferred until the game is done.

## 2. Decisions made with you
- Build the whole game, phase by phase (Phase 1 first).
- No existing ow-core engine or `superior_builder_spec.md` was available, so a fresh C99 core was written. It is NOT guaranteed compatible with your real ow-core (OWL_EVT_*, .owm, profile.owf are not implemented; see section 6).
- Develop PC and DSi in parallel (shared core, two thin frontends).

## 3. Repository layout
- `core/ow_fx.h`: 20.12 fixed-point (fx32) math, integer sqrt, sin/cos lookup (angles are 16-bit, 65536 = full turn, table uses the top 10 bits).
- `core/ow_sintab.c`: 1024-entry sin table, generated once with Python and baked in (never generated at runtime, so no float on the DSi or platform differences).
- `core/ow_game.h/.c`: the simulation: pilot movement, carbine hitscan, the 64 m Gauntlet room, state CRC, RLE input ghosts, CRC32.
- `tests/test_core.c`: headless tests (`make test`).
- `pc/pc_main.c` + `pc/Makefile`: SDL2 frontend.
- `nds/nds_main.c` + `nds/Makefile`: libnds frontend.
- `docs/`: this file and the original design.

## 4. What is DONE (Phase 1, core)
Sim runs at a fixed 30 Hz tick; position = foot point; units are metres in fx32 (1 m = 4096).
- Movement: ground acceleration to 7 m/s, stopping drag, overspeed drag (momentum above run speed decays slowly), air control that never reduces existing speed, gravity 24 m/s2, jump 8 m/s, one double-jump (7 m/s) that resets on landing and when a wall-run starts.
- Slide: starts when crouch is held on the ground at >= 6 m/s (including on landing), low drag, ends below ~2.5 m/s or when crouch is released. Jumping out of a slide keeps velocity (slide-hop).
- Wall-run: auto-latches while airborne, moving forward at >= 3 m/s, touching a wall flagged as a chevron lane. Slows gravity to ~15%, caps fall speed, pushes speed toward 9 m/s along the wall, camera roll tilt, max 60 ticks (2 s), wall-kick on jump (away from wall + up), no instant re-latch; counter resets on landing.
- Carbine: 7.5 shots/s hitscan, sphere targets, occluded by solid geometry (ray vs AABB slab test).
- Gauntlet room: floor, ceiling, 4 walls (west/east are wall-run lanes), low block, chevron pillar, ledge, 5 targets. Level ends when all targets are down.
- Ghosts: input stream RLE-compressed (8 bytes per run). `ow_state_crc` hashes the full sim state.
- Verified by test: a 3000-tick run replayed from its ghost matches the CRC on every tick; wall-run, slide, airborne, carbine hit, floor collision, and a scripted wall-run scenario all pass.
- PC and DS frontends are written (see section 5 for their status).

## 5. NOT verified / known problems (fix first)
1. PC and DS frontends have never been compiled or run. SDL2 and devkitARM were not available in the sandbox. Expect compile errors, especially in `nds_main.c` (v16 macro/typedef ordering, libnds GL calls, ndstool flags).
2. Cross-platform determinism is untested. The test only proves the same binary replays itself. Next: run the same ghost on PC and DSi/emulator (melonDS/DeSmuME) and compare final CRCs. Risk points: int64 multiply/shift, signed right-shift of negatives, integer division truncation (all fine on gcc and ARM, but must be confirmed).
3. Ghost size target (~5 KB) is unproven. The test used dense random input (24 KB for 3000 ticks). Real runs need measuring; if too large, quantize look input, delta-encode yaw, or store inputs only on change. Also: no header, map id, version, or CRC in the ghost file yet, and no best-ghost sync.
4. Wall-run scenario test: wall-run ended after 33 ticks and the player had dropped to y=0.8; this was not investigated (could be the speed logic, wall probe, or running past the pillar). The wall-run speed expression in `ow_step` (`sp`) is convoluted and should be rewritten cleanly.
5. Tuning is pure guesswork (speeds, gravity, slide thresholds, wall-run feel). Needs hands-on playtesting; none has happened.
6. No ceiling check when un-crouching; no mantling/ledge grab (in the design); no step-up; collision is simple axis-separated AABB (no slopes, no BSP).
7. Wall-run requires holding forward and a chevron-flagged solid; wall-run lanes are whole walls, not panels.
8. The DS renderer draws untextured flat boxes with no culling, no lighting, no bottom-screen HUD, and uses float GL helpers (`glTranslatef`) that should become fixed-point (`glTranslate3f32`) for speed. Touch-look sensitivity is a guess.
9. PC renderer is a wireframe debug view with a basic HUD, not the intended look.
10. Targets are spheres with no weakpoints/headshots; there is no damage model, health, or enemies at all yet.

## 6. Design features NOT started (from the design doc)
Grapple, Stim, Phase tacticals; guns 2-8; mech (UNIT-85), embark/disembark, rodeo/batteries, Auto-Mech AI; AI grunts/drones/snipers; Frontier Defense, Attrition, Salvage Raids; campaign chapters and cinematics (<4 KB scripted timelines); audio (ARM7 ADPCM and PC); cosmetics/unlocks; `.owm` map loader (current room is hard-coded in `ow_init_gauntlet`); `profile.owf` save with journal + CRC32; LAN/Tailscale host-authoritative co-op (PC host, DSi 20 Hz thin client); Gauntlet leaderboard sync; DSi stylus touch-buttons (Call Mech, Guard/Follow, Tactical, Weapon Swap); polygon-budget enforcement (<= 1,600 tris/frame); DS GX v16 sector scaling beyond the simple /8 used now; mapping to OWL_EVT_* events.
Note: the original document references `ow-core`, `superior_builder_spec.md`, OWL_EVT_*, `.owm` and `profile.owf` as existing conventions. If you have those, provide them and the core should be adapted to them rather than the other way around.

## 7. Plan (phases, from the design, with concrete next steps)
Phase 1 finish (do this before Phase 2):
1. Install SDL2 and devkitPro (or use a machine that has them), compile both frontends, fix errors.
2. Playtest and tune movement on PC; then on melonDS/DeSmuME.
3. Cross-platform CRC check with the same ghost; measure real ghost size; add ghost header and CRC.
4. Fix items in section 5.4 and 5.6; add HUD/best-time display and the DS bottom-screen UI.
Phase 2: mech chassis (~200 tris), embark/disembark, Auto-Mech AI, remaining 7 guns, 3 tacticals, one Attrition arena with AI grunts.
Phase 3: Frontier Defense loop, turrets/traps, profile.owf unlocks/cosmetics, PC-host / DSi-client Wi-Fi co-op.
Phase 4: 6-chapter campaign, cinematics, boss mechs, Salvage Raids, `.owm` expansion.
Final: package into .exe (MinGW cross-compile, `make CC=x86_64-w64-mingw32-gcc`) and .nds via devkitPro (only when you say the game is done).

## 8. How to use what exists
- Run core tests: `make test` (needs gcc).
- PC: `cd pc && make && ./ironfall`. Controls: WASD, mouse, Space jump, Ctrl/Shift crouch+slide, LMB fire, R reset, Esc quit. Finishing the room saves the best ghost to `best.owg`, replayed as an orange ring.
- DS: `cd nds && make` with `DEVKITARM` set. Controls: D-pad move, R jump, B crouch/slide, L fire, X reset, touch-drag to look.
