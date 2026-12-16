# Ironfall - Original Design Document (as provided)

Forever FPS (working title: Ironfall, the 3D/DSi+ evolution of the Combat line), built on the ow-core C99 engine, same philosophy as Superior: tight, zero-filler core that feels good on a 2009 DSi and a 1440p PC.

## 1. Visual Identity & Tone (PEAK x Mirror's Edge x Titanfall)
- Bold readable low-poly geometry + flat/vertex lighting, no muddy realistic textures.
- Concrete/slate industrial walls, safety-orange/yellow chevron panels marking wall-run lanes, glowing cyan/amber visor and mech weakpoints.
- DSi 256x192 at 30-60 FPS with almost zero VRAM via high-contrast color coding; PC at 1440p with crisp shadows, AA, subtle bloom.
- Audio: ARM7 ADPCM streamed from SD: jetpack whooshes, hydraulic mech stomps, crisp kill-confirm chirp.

## 2. Campaign & Story (tight, zero filler)
- Premise: frontier salvage/logistics pilot stranded on an orbital mining facility after a rogue mercenary syndicate hijacks the sector's relay tower. You inherit a battered, hyper-literal Modular Mech (UNIT-85), dry deadpan tactical humor ("tool before companion").
- 6 replayable chapters (speed/score):
  1. The Gauntlet & Drop: parkour tutorial + first combat drop onto the mining outpost.
  2. The Relay Yard: open vertical industrial arena, first full Mech vs Mech fight.
  3. The Freight Line: fighting and wall-running across a moving high-speed maglev convoy.
  4. The Foundry: tight indoor factory, split from UNIT-85 (Auto-Mech Guard/Follow clears flanking routes).
  5. Low-G Dock: reduced-gravity orbital shipyard, grapple swings, mid-air dogfights.
  6. Orbital Core: combined-arms assault up the relay tower against the syndicate boss Mech.
- Real-time cinematics < 4 KB each: scripted camera + animation timelines, no video; custom-painted Pilot and Mech appear live.

## 3. Movement, Gunplay & Tacticals (20.12 fixed point, fx32)
Deterministic integer math so wall-run chains / grapple swings are bit-identical on DSi and PC.
- Pilot movement: wall-running and double-jump (left/right AABB raycasts, clamp gravity, camera roll tilt, speed boost on jump-off); slide-hopping and mantling (crouch on landing converts momentum to low-friction slide; jumping out preserves velocity); minimal HUD speedometer.
- 3 tacticals: Grapple (fixed-point spring tether, swing or latch to enemy mechs); Stim (burst of speed + instant health regen); Phase (2 s dimensional shift, brief invulnerability).
- 8 guns: Carbine (reliable all-rounder); SMG (high rate, pinpoint hipfire while wall-running); Pump Shotgun (close-range slide-hop gun); 3-Round Burst Rifle; Rail Sniper (high velocity, pierces weakpoints); Plasma Launcher (slow glowing projectile, splash, impulse-jumping); Smart-Lock Sidearm (auto-locks nearby grunts); Anti-Mech Charge Laser / Rocket (strips mech shields, hammers critical spots).

## 4. The Modular Mech (UNIT-85)
One articulated low-poly chassis (~200 tris), swappable loadouts saved in a < 50 KB profile.
- Legs: Strider (light, 3 dashes) / Vanguard (medium, 2 dashes) / Bastion (heavy, 1 dash + high armor).
- Primary arm: Autocannon / Plasma Shotgun / Railgun / Thermal Flamer.
- Shoulder ordnance: Lock-On Micro-Missiles / Arc Stun Wave / Vortex Shield (catch and throw back shots).
- Core ability: Salvo Core (missile barrage) / Laser Core (sustained beam) / Blade Core (high-speed melee).
- Rodeo and batteries: jump onto an enemy mech's back to yank its power cell (massive damage), plug it into your own or a co-op teammate's mech to restore shields.
- Auto-Mech AI: disembark anytime for pilot-only vents/buildings while the mech stays in Follow or Guard.

## 5. The 4 "Forever" Modes (solo offline + 2-4p cross-play)
All run 100% offline on PC or DSi; Host-Authoritative LAN / Tailscale co-op (PC hosts physics + AI; DSi joins over Wi-Fi as a 20 Hz thin client).
1. Frontier Defense (co-op/solo wave defense): defend a power harvester against grunts, drones, snipers, enemy mechs; between waves spend scrap at the Armory on Auto-Turrets, Arc Traps, Mech Batteries.
2. The Gauntlet (speedrun trials + 5 KB ghosts): parkour + target courses; bit-exact fx32 physics so best run saves as ~5 KB input ghost; race your PC ghost on DSi, or sync ghosts to a home server leaderboard.
3. Attrition / Bot Skirmish: team deathmatch with AI grunts, rival pilots, mechs on modular .owm arenas; solo with bots or 2-4p LAN/Tailscale.
4. Salvage Raids (endless extraction ops): drop into a compact industrial sector, hack a terminal or kill a boss mech, grab weapon/mech blueprints, reach the evac dropship before reinforcements swarm.

## 6. Customization & Co-op Accessibility
- Original Fortnite-style unlockables: pilot (visor styles, armor trim, jump-kit trail colors, victory emotes) and mech (paint patterns, glowing eye colors, nose-art decals), earned only through gameplay milestones, Gauntlet medals, Frontier Defense waves.
- Casual co-op: a less twitchy partner can pick a Heavy Bastion mech, use Smart-Lock Sidearm, place Auto-Turrets and Arc Traps between waves, or run Support/Rodeo dropping batteries onto the other player's mech.

## 7. DSi Technical & ow-core Cross-Check
- Polygon budget (2,048 tris): BSP/sector arena (~900 visible) + 2-3 modular mechs (~200 each) + low-poly/billboard grunts and projectiles = <= 1,600 tris/frame at locked 30-60 FPS.
- DS GX v16 overflow fix: arena sectors capped at 64 m local coordinates scaled into 4.12 v16 before GX submission.
- DSi controls: D-pad move, L shoot, R jump/wall-run/slide, stylus on bottom screen to aim (Metroid Prime Hunters style), large edge touch-buttons for Call Mech, Guard/Follow, Tactical, Weapon Swap. PC/console maps via OWL_EVT_*.
- Modular maps (.owm): compact 50-300 KB binary files in maps/ (BSP geometry + wall-run surface flags + AI navmesh + spawn points); new arenas/Gauntlet courses without recompiling.
- Universal save (profile.owf): < 50 KB flat binary with save.journal + CRC32: pilot rank, campaign checkpoints, weapon/mech loadouts, cosmetics, Gauntlet ghost index. Instant FAT32 pause/checkpoint saves.

## 8. Phased Build Order
1. Phase 1 - Gauntlet slice: one 64 m parkour room, wall-running, double-jump, slide-hop, 1 Carbine, target dummies, 5 KB deterministic ghost replay verified bit-exact on PC and DSi.
2. Phase 2 - Mech & combat core: modular UNIT-85, embark/disembark, Auto-Mech AI, full 8-gun arsenal, 3 tacticals, 1 Attrition arena with AI grunts.
3. Phase 3 - Frontier Defense & cross-play: harvester defense loop, turrets/traps, profile.owf unlocks/cosmetics, PC-host <-> DSi-client Wi-Fi co-op.
4. Phase 4 - 6-chapter campaign & Salvage Raids: scripted < 4 KB cinematics, boss mechs, modular .owm expansion.

## Build request
Build the game accordingly; ask clarifying questions first. A .exe and a .nds are needed eventually, but not yet: only once it is done.
