# Superior roadmap: v3 to final build

## In v3 (3D, shared core)
3D low-poly Alma map, 3-mode camera, 6 cars (speed, accel, grip), climbing with stamina, mantle and jump,
paper-doll character, pedestrians, 4 creatures, race, delivery, drive-thru guy, saves.

## To reach the final build (spec section)
1. Windows: swap Win32/GL1.1 for SDL3 + OpenGL 3.3 (gfx_gl.c), 60+ FPS with camera interpolation (s1, s2)
2. DSi: display-list caching, hardware fog, tri budget check on real 3D hardware (s0.5, s1)
3. Split core into spec modules: fx32, arena (zero malloc), world (AABB blocks), player, vehicle (s1)
4. Pocket interiors at Y=-100: apartment, grocery, gas mart, Macro Center, coffee shop, drive-thru menu (s7)
5. Character creator with the 64-byte PlayerAppearance and the starting clothes kit (s4)
6. NpcMemory 16B, Tier 1 FSM (DSi) and Tier 2 utility AI (PC), full Window Guy vignette with police heat (s8)
7. CreatureGenome 32B, spawning and catching, creature PC box (s9)
8. Full city.owc (3,584 bytes, CRC32, save.journal atomic commit), PC to DSi round trip (s10)
9. Traffic, traffic lights, police cruiser, rain and day/night (s3, s5)
10. Audio: Maxmod on ARM7, SDL3 audio on PC, Central 104.7 radio (s10)
11. net.c: 20 Hz UDP cross-play and Home Server sync (s10)
12. tests/test_determinism.c: 1,000-tick CRC32 parity gate (s11)
