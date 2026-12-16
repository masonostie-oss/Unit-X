# Ironfall: Status, Plan and Open Issues
Last updated: 2026-12-16. Covers the first working session and the move onto ow-core.

## 1. What this project is
Ironfall is a Titanfall-style movement shooter designed to run from one portable C99 simulation core on both a Nintendo DSi (.nds) and a PC (.exe). The full design is in `docs/ironfall_design.md`. GitHub builds a test .exe and .nds on every push; they are for testing, not releases.

## 2. Decisions made with you
- Build the whole game, phase by phase (Phase 1 first).
- Ironfall now runs on ow-core, the shared X-line core whose main copy lives in the Studio-X repo (moved Dec 16, 2026). Unit-X keeps a pinned copy in `ow-core/`. The rules every X-line game follows are in Studio-X's `docs/shared-rules.md`. OWL_EVT_*, .owm and profile.owf are still not implemented (section 6).
- The PC front end uses Win32 and OpenGL through ow-core's Windows layer, not SDL2. The DS front end builds with official BlocksDS.
- Develop PC and DSi in parallel (shared core, two thin frontends).

## 3. Repository layout
- `ow-core/`: pinned copy of ow-core: 20.12 fixed point (`fx_mul` rounds toward zero), 65,536-step angles and the sine table, CRC-32, and the Windows and DS layers in `ow-core/plat/`. Don't edit it here; refresh it with `tools/sync-ow-core.sh /path/to/Studio-X` (`ow-core/PINNED` says which commit it came from).
- `core/if_math.h`: Ironfall's own game-side math helpers on top of ow-core's `ow_fx.h`.
- `core/ow_game.h/.c`: the simulation: pilot movement, carbine hitscan, the 64 m Gauntlet room, state CRC, RLE input ghosts.
- `tests/test_core.c`: headless tests (`make test`), including the check number `c98e505e`.
- `pc/win_main.c`: Windows front end (`make windows`, MinGW), wireframe debug view.
- `nds/nds_main.c` + `Makefile.ds`: DS/DSi front end (BlocksDS).
- `.github/workflows/build.yml`: tests, check number, Windows and DSi builds on every push.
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
- Moved onto ow-core on Dec 16, 2026: ow-core's multiply rounds toward zero, so the check number changed once, to `c98e505e`. It has stayed the same since.
- PC and DS front ends build on GitHub on every push (see section 5 for what is still untested).

## 5. NOT verified / known problems (fix first)
1. Both front ends now build on GitHub (Windows with MinGW, DSi with BlocksDS), but neither has been played on a real PC or DSi yet.
2. Cross-platform determinism is untested. The test only proves the same binary replays itself. Next: run the same ghost on PC and DSi and compare final CRCs. ow-core's rounding and `floor_shift` remove the signed-shift risk, but the PC-to-DSi match still needs a real run.
3. Ghost size target (~5 KB) is unproven. The test used dense random input (24 KB for 3000 ticks). Real runs need measuring; if too large, quantize look input, delta-encode yaw, or store inputs only on change. Also: no header, map id, version, or CRC in the ghost file yet, and no best-ghost sync. The shared rules give ghosts the `.orp` extension, so `best.owg` becomes `best.orp` with the next change (`.owg` is the garage save).
4. Wall-run scenario test (still true on Dec 16): wall-run ended after 33 ticks and the player had dropped to y=0.8; this was not investigated (could be the speed logic, wall probe, or running past the pillar). The wall-run speed expression in `ow_step` (`sp`) is convoluted and should be rewritten cleanly.
5. Tuning is pure guesswork (speeds, gravity, slide thresholds, wall-run feel). Needs hands-on playtesting; none has happened.
6. No ceiling check when un-crouching; no mantling/ledge grab (in the design); no step-up; collision is simple axis-separated AABB (no slopes, no BSP).
7. Wall-run requires holding forward and a chevron-flagged solid; wall-run lanes are whole walls, not panels.
8. The DS renderer draws untextured flat boxes with no culling, no lighting, no bottom-screen HUD, and still has one float GL call that should become fixed point for speed. Touch-look sensitivity is a guess.
9. PC renderer is a wireframe debug view with a basic HUD, not the intended look.
10. Targets are spheres with no weakpoints/headshots; there is no damage model, health, or enemies at all yet.

## 6. Design features NOT started (from the design doc)
Grapple, Stim, Phase tacticals; guns 2-8; mech (UNIT-85), embark/disembark, rodeo/batteries, Auto-Mech AI; AI grunts/drones/snipers; Frontier Defense, Attrition, Salvage Raids; campaign chapters and cinematics (<4 KB scripted timelines); audio (ARM7 ADPCM and PC); cosmetics/unlocks; `.owm` map loader (current room is hard-coded in `ow_init_gauntlet`); `profile.owf` save with journal + CRC32; LAN/Tailscale host-authoritative co-op (PC host, DSi 20 Hz thin client); Gauntlet leaderboard sync; DSi stylus touch-buttons (Call Mech, Guard/Follow, Tactical, Weapon Swap); polygon-budget enforcement (<= 1,600 tris/frame); DS GX v16 sector scaling beyond the simple /8 used now; mapping to OWL_EVT_* events.
Note: the original document references `ow-core`, `superior_builder_spec.md`, OWL_EVT_*, `.owm` and `profile.owf` as existing conventions. If you have those, provide them and the core should be adapted to them rather than the other way around.

## 7. Plan (phases, from the design, with concrete next steps)
Phase 1 finish (do this before Phase 2):
1. Done Dec 16: both front ends build on GitHub, on ow-core.
2. Playtest and tune movement on PC (Galvatron), then on the DSi.
3. Cross-platform CRC check with the same ghost; measure real ghost size; add a ghost header and CRC; rename to `best.orp`.
4. Fix items in section 5.4 and 5.6; add HUD/best-time display and the DS bottom-screen UI.
Phase 2: mech chassis (~200 tris), embark/disembark, Auto-Mech AI, remaining 7 guns, 3 tacticals, one Attrition arena with AI grunts.
Phase 3: Frontier Defense loop, turrets/traps, profile.owf unlocks/cosmetics, PC-host / DSi-client Wi-Fi co-op.
Phase 4: 6-chapter campaign, cinematics, boss mechs, Salvage Raids, `.owm` expansion.
Final: release the .exe and .nds (GitHub already builds both) only when you say the game is done.

## 8. How to use what exists
- Run core tests: `make test` (needs gcc).
- PC: `make windows` builds `build/Ironfall.exe` (or download it from the latest GitHub run). Controls: WASD, mouse, Space jump, Ctrl/Shift crouch+slide, LMB fire, R reset, Esc quit. Finishing the room saves the best ghost to `best.owg`, replayed as an orange ring.
- DS: `make -f Makefile.ds` with BlocksDS builds `build/Ironfall.nds` (or download it from the latest GitHub run). Controls: D-pad move, R jump, B crouch/slide, L fire, X reset, touch-drag to look.
