# *Superior* (Alma City) — Builder AI Master Implementation Spec (Rev 2 — Audited)

**Targets:** Windows `.exe` (SDL3 + OpenGL 3.3) & Nintendo DSi `.nds` (BlocksDS + 3D GX + FAT32 + ARM7 Maxmod)  
**Language:** Strict C99 (`-std=c99 -Wall -Wextra`), **zero floats in `core/`** (20.12 signed fixed-point `fx32` everywhere).  
**Art Style:** *PEAK*-style stylized low-poly (flat/vertex-lit RGB555 colors, crisp silhouettes, minimal paletted textures).  
**Scope:** Complete grey-box + playable vertical slice (3×3 Alma starter neighborhood, custom character, 6 vehicles, enterable shops/drive-thru, climbing, Soft AI, 32-byte creatures, `city.owc` save, and DSi ↔ PC parity).

---

## 0. Critical Hardware & Portability Guardrails (READ FIRST)

The builder AI **must** enforce these five rules to prevent silent PC ↔ DSi bugs:

1. **DS 3D GX `v16` Coordinate Overflow Fix (CRITICAL):**
   - DS 3D GX hardware vertices (`v16`, 4.12 fixed-point) only span **`[-8.0, +7.999]`** units. A raw `64m × 64m` city block will wrap and explode!
   - **Mandatory Solution:** All `GfxVertex` coordinates are stored in **local `[-8.0, +7.999]` space** (`4.12` fixed-point `int16_t`). When drawing a 64m city block, center the block at `(32, 0, 32)` and pass `scale = FX_FROM_INT(8)` (so `[-4.0, +4.0]` local units map cleanly to `[-32m, +32m]` world space). For characters and vehicles (`< 6m` wide), `scale = FX_ONE` fits natively.
2. **Exact RGB555 Color Bit Layout:**
   - Standardize on DS GX native **BGR555** (`uint16_t`): bits `0..4` = Red (`0..31`), bits `5..9` = Green (`0..31`), bits `10..14` = Blue (`0..31`), bit `15` = `1` (opaque).
   - Macro: `#define OW_RGB555(r, g, b) ((uint16_t)(0x8000u | ((r)&31u) | (((g)&31u)<<5) | (((b)&31u)<<10)))`
   - `gfx_gl.c` unpacks R/G/B in this exact order so colors match identically on PC and DSi.
3. **Binary Struct Packing (`x86_64` vs. `ARM9`):**
   - Never `fwrite()` raw structs with implicit padding across architectures. All saved/networked structs (`PlayerAppearance`, `NpcMemory`, `CreatureGenome`, `SaveHeader`) are explicitly ordered and padded to 4-byte boundaries, serialized in **little-endian** byte order, and verified with `_Static_assert(sizeof(...) == N, ...)`.
4. **File Paths (PC vs. DSi FAT32):**
   - Define `OW_DATA_DIR` and `OW_SAVE_DIR` in `hal.h`:
     - **PC (`PROFILE_PC`):** `OW_DATA_DIR = "data/"`, `OW_SAVE_DIR = "saves/"`
     - **DSi (`PROFILE_DSI`):** `OW_DATA_DIR = "sd:/superior/data/"` (fallback `nitro:/data/`), `OW_SAVE_DIR = "sd:/superior/saves/"`
5. **DSi Triangle & RAM Hard Caps:**
   - Never exceed **1,700 triangles/frame** on DSi (GX hardware cap is 2,048 tris / 6,144 verts).
   - **Zero `malloc`/`free` after `hal_init()`**—all pools come from `arena.c`.

---

## 1. Repository Layout & Build Toolchains

```text
superior/
├── CMakeLists.txt             # Builds superior.exe (Windows/Linux via SDL3 + OpenGL 3.3)
├── Makefile.dsi               # Builds superior.nds (BlocksDS, DSi-extended 16MB TWL mode)
├── core/                      # 100% pure C99, zero OS/GPU headers, bit-exact PC <-> DSi
│   ├── fx32.h / fx32.c        # 20.12 fixed-point math + 1024-entry quarter-wave sin/cos LUT
│   ├── arena.h / arena.c      # Static bump/pool allocator (zero malloc after boot)
│   ├── world.h / world.c      # 3x3 Near + 5x5 Proxy LOD grid, AABB collision, triggers
│   ├── player.h / player.c    # On-foot physics, PEAK climbing, stamina, 64B appearance
│   ├── vehicle.h / vehicle.c  # Arcade-sim fixed-point driving, 6 vehicle specs, traffic
│   ├── interior.h / interior.c# Pocket-interior templates (Safehouse, Macro, Cafe, etc.)
│   ├── npc.h / npc.c          # 16B NpcMemory, Tier 1 (DSi FSM) & Tier 2 (PC Utility AI)
│   ├── creature.h / creature.c# 32B Monster-85-compatible genome, spawning, catching
│   ├── mission.h / mission.c  # Free-form markers, Drive-Thru Guy vignette, live cutscenes
│   ├── save.h / save.c        # city.owc binary delta format + save.journal + CRC32
│   └── net.h / net.c          # 20Hz UDP cross-play client/host + Home Server sync
├── gfx/
│   ├── gfx.h                  # Hardware-neutral 12B GfxVertex + mesh/palette/UI API
│   ├── gfx_gl.c               # OpenGL 3.3 backend (PC .exe)
│   └── gfx_ds.c               # BlocksDS 3D GX backend (DSi .nds, 2048-tri cap, HW fog)
├── hal/
│   ├── hal.h                  # OW-HAL (hal_display_info, OWL_EVT_*, FAT32, ARM7, UDP)
│   ├── hal_sdl3.c             # PC SDL3 window, keyboard/mouse/gamepad, sockets
│   └── hal_dsi.c              # BlocksDS input, dual-screen touch, FAT32, dswifi, ARM7
├── data/                      # Grey-box procedural/baked assets
│   ├── map_3x3.c              # Hardcoded/baked 3x3 Wright x Superior grey-box geometry
│   └── models_greybox.c       # Procedural PEAK-style character, 6 cars, props, creatures
└── tests/
    └── test_determinism.c     # 1,000-tick CRC32 parity gate (PC vs DSi)
```

### Build Configuration
*   **PC (`CMakeLists.txt`):** `-std=c99 -DPROFILE_PC=1 -O2`. Links `SDL3`, `opengl32` (Windows) / `GL` (Linux), `ws2_32` (Windows). Default window `1280×720`, resizable, supports `OW_DISP_CANONICAL_2_1` and `OW_DISP_FLUID_FILL`.
*   **DSi (`Makefile.dsi`):** Standard **BlocksDS** template (`$(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile`), `-std=c99 -DPROFILE_DSI=1 -O2 -mthumb`. Must set `GAME_TITLE := SUPERIOR` and build in **DSi/TWL mode** (`ndstool` with DSi extended header) so **16 MB RAM** and **133 MHz ARM9** are unlocked. Links `-lnds9 -lfat -ldswifi9 -lmm9`.

---

## 2. Core Constants, Memory Arena & Controls

*   **Simulation Tick Rate:** Fixed **20 TPS** (`50 ms` per tick) accumulator loop. Render interpolates camera smoothly at 30–60 FPS (DSi) or 60–144 FPS (PC).
*   **Coordinate System:** Right-handed Y-up (`+X` East, `+Z` South, `+Y` Up). `1.0` unit = `1 meter` (`FX_ONE = 4096`).
*   **DSi 16 MB Static Arena (`arena.c`):**
    *   `4.0 MB`: Active 3×3 city blocks + collision AABBs + 5×5 proxy LODs.
    *   `3.0 MB`: Cached DS 3D GX display lists.
    *   `2.5 MB`: Entities (max 16 vehicles, 24 NPCs, 16 wild creatures, 32 dynamic props).
    *   `1.5 MB`: Save/journal buffer + streaming scratchpad.
    *   `5.0 MB`: Code, BlocksDS runtime, FAT32, Wi-Fi stack, headroom.

### Unified Control Mapping (`hal_sdl3.c` ↔ `hal_dsi.c`)
| `OWL_BTN_*` | Action (On Foot / Driving) | DSi Input | PC Keyboard / Mouse |
| :--- | :--- | :--- | :--- |
| `UP/DOWN/LEFT/RIGHT` | Move / Steer | D-Pad | `W / S / A / D` |
| `look_dx / look_dy` | Orbit Camera / Aim | Stylus Drag (Bottom Screen) | Mouse Delta (Captured) |
| `OWL_BTN_A` | Jump / Gas / Confirm | `A` | `Space` (Foot) / `W` (Car) / `Enter` |
| `OWL_BTN_B` | Crouch / Brake / Cancel | `B` | `Ctrl` / `S` (Car) / `Backspace` |
| `OWL_BTN_X` | Interact / Enter-Exit Car | `X` | `E` / `F` |
| `OWL_BTN_Y` | Toggle 3-Mode Camera / Hold for Emote | `Y` | `V` (Cam) / `G` (Emote Wheel) |
| `OWL_BTN_L` | Aim / Punch / Glance Left | `L` | Left Mouse Button / `Q` |
| `OWL_BTN_R` | Sprint / Climb Latch / Glance Right | `R` | `Shift` / Right Mouse Button |
| `OWL_BTN_START` | Pause & Save Menu | `START` | `Esc` |
| `OWL_BTN_SELECT` | Open Smartphone / PDA | `SELECT` | `Tab` |

---

## 3. Grey-Box 3×3 Starter Map (Wright Ave × Superior St)

Each city block is **64m × 64m**. The 3×3 starter slice spans world coordinates **`X = [0..192m]`** (West → East) and **`Z = [0..192m]`** (North → South).

### Street, Curb & Collision Rules (`world.c`)
*   **Main Arteries (Superior St along `Z=96`, Wright Ave along `X=96`):** `12m` wide asphalt (`Y = 0.0m`), flanked by `3m` wide sidewalks (`Y = 0.2m`).
*   **River (`Z = 148..176m`):** Water surface at `Y = -2.5m`; concrete bridge at `(1,2)` spans `Z = 146..178m` at `Y = 0.5m` with `1.0m` guardrails.
*   **Collision Solver (Fast Fixed-Point AABB):** Each block stores a flat array of static `AABB` boxes (`min_x, min_y, min_z, max_x, max_y, max_z` in `fx32`, max 32 AABBs per block) plus a `flags` byte (`SOLID | CLIMBABLE | WATER | TRIGGER`). Player/vehicle movement resolves **X, then Z, then Y** separately for clean wall-sliding with zero tunneling.
*   **Perimeter:** Orange construction barricades + "ROAD CLOSED" signs placed at all outer road exits (`X=0, X=192, Z=0, Z=192`).

### Exact Block-by-Block Grey-Box Layout

```text
         X=0..64                  X=64..128                X=128..192
Z=0   +------------------------+------------------------+------------------------+
..64  | (0,0) CAMPUS EDGE      | (1,0) WRIGHT AVE STRIP | (2,0) MACRO CENTER     |
      | - 2x Brick Dorms (12m) | - Fast Food + DriveThru| - Big-Box Store (8m H) |
      | - Grass Quad + Paths   |   [DRIVE-THRU GUY TRIG]| - Huge Parking Lot     |
      | - Alley Shortcut       | - Gas Station & Canopy | - [STREET RACE MARKER] |
      +------------------------+------------------------+------------------------+
Z=64  | (0,1) SUPERIOR ST WEST | (1,1) MAIN CROSSROADS  | (2,1) BRICK DOWNTOWN   |
..128 | - Starter Apt (10m H)  | - Wright x Superior    | - Coffee Shop (8m H)   |
      |   + 2-Car Garage       |   4-Way Traffic Lights | - 3x Brick Storefronts |
      | - Grocery Store (6m H) | - Crosswalks & Benches | - Back Alley Fight Club|
      | - Sidewalk Parking     | - [DELIVERY MARKER]    | - Climbable Roofs      |
      +------------------------+------------------------+------------------------+
Z=128 | (0,2) TRAILHEAD & WOODS| (1,2) RIVER BRIDGE     | (2,2) RIVERSIDE PARK   |
..192 | - Paved Rail-Trail     | - Pine River (Z=148..  | - Pine River Bank      |
      | - Dirt Bike Path       |   176, Y=-2.5m water)  | - Wooden Gazebo        |
      | - 12x Stylized Trees   | - 2-Lane Concrete      | - Picnic Tables        |
      | - [WOODS CREATURE ZONE]|   Bridge (Y=0.5m)      | - [RIVER CREATURE ZONE]|
      +------------------------+------------------------+------------------------+
```

### Key Interactive Trigger Boxes (Exact World Coords)
| Trigger ID | Location | Center `(X, Y, Z)` & Size | Action |
| :--- | :--- | :--- | :--- |
| `TRIG_SAFEHOUSE_DOOR` | `(0,1)` Apt Front | `(22, 0, 96)` `2×3×2m` | Enter Starter Apartment interior |
| `TRIG_GARAGE_DOOR` | `(0,1)` Apt Side | `(34, 0, 96)` `5×3×4m` | Store/retrieve up to 2 cars |
| `TRIG_GROCERY_DOOR` | `(0,1)` Grocery | `(48, 0, 108)` `3×3×2m` | Enter Grocery Store interior |
| `TRIG_DRIVETHRU_LANE` | `(1,0)` Fast Food | `(82, 0, 36)` `4×3×6m` | Opens Drive-Thru touch/HUD menu if in car |
| `TRIG_DRIVETHRU_GUY` | `(1,0)` Fast Food | `(82, 0, 36)` `80m` radius | Spawns "Window Guy" Stranger & Freak vignette |
| `TRIG_GAS_DOOR` | `(1,0)` Gas Mart | `(110, 0, 44)` `2×3×2m` | Enter Gas Mart (buy snacks or rob register) |
| `TRIG_MACRO_DOOR` | `(2,0)` Macro Ctr | `(160, 0, 32)` `4×3×2m` | Enter Macro Center (PDA, Claw Machine, back room) |
| `TRIG_RACE_MARKER` | `(2,0)` Macro Lot | `(156, 0, 52)` `4×2×4m` | Start 3-lap Wright/Superior Street Race |
| `TRIG_CAFE_DOOR` | `(2,1)` Coffee Shop | `(148, 0, 96)` `2×3×2m` | Enter Coffee Shop (espresso buffs + Barista Rush) |
| `TRIG_DELIVERY_MARKER`| `(1,1)` Crossroads | `(96, 0, 96)` `3×2×3m` | Start timed food/package delivery job |

---

## 4. *PEAK*-Style Character Model & Starting Clothes Kit

### Stylized Low-Poly Paper-Doll Hierarchy (~180–240 Triangles Total)
Built from chunky, flat-shaded *PEAK*-style boxes/beveled prisms (`models_greybox.c`):
*   **`Head`** (cube-prism, 24 tris) + **`Hair/Hat`** slot (32–48 tris) + **`Face`** (16×16 paletted eyes/mouth quad).
*   **`Torso`** (tapered box, 28 tris) + **`Backpack/Back-Bling`** slot (24–40 tris).
*   **`Arms` (L/R)** (2 segments each, 32 tris total) — procedural swing/climb/emote angles.
*   **`Legs` (L/R)** (2 segments each, 32 tris total).

### 64-Byte `PlayerAppearance` Struct (Saved in `city.owc`)
```c
typedef struct {
    uint8_t  body_frame;      // 0 = Masc, 1 = Fem, 2 = Neutral
    uint8_t  skin_pal;        // Index into 8-color skin RGB555 LUT
    uint8_t  face_style;      // 0..7 (eyes/brows/freckles)
    uint8_t  hair_mesh;       // 0..15 (buzz, messy, ponytail, bob, curly, etc.)
    uint8_t  hair_pal;        // Index into 16-color hair RGB555 LUT
    uint8_t  hat_mesh;        // 0 = None, 1..15 (beanie, cap, visor, frog hood, etc.)
    uint8_t  hat_pal;
    uint8_t  top_mesh;        // 0..15 (hoodie, flannel, racing jacket, tee, onesie)
    uint8_t  top_pal_a;       // Primary color
    uint8_t  top_pal_b;       // Accent / stripe color
    uint8_t  bottom_mesh;     // 0..15 (jeans, cargos, shorts, joggers)
    uint8_t  bottom_pal;
    uint8_t  shoe_mesh;       // 0..7 (sneakers, boots, slides)
    uint8_t  shoe_pal;
    uint8_t  back_bling;      // 0 = None, 1..15 (skateboard, mini arcade, plushie, backpack)
    uint8_t  back_pal;
    uint8_t  glasses_mesh;    // 0 = None, 1..7 (shades, round frames, goggles)
    uint8_t  emote_slots[4];  // 4 equipped emotes (Wave, Dance, Sit, High-Five)
    uint8_t  reserved[43];    // Future cosmetics / accessories
} PlayerAppearance;
_Static_assert(sizeof(PlayerAppearance) == 64, "PlayerAppearance must be 64 bytes");
```

### Starting Clothes Kit (Unlocked at Character Creation)
*   **Tops (5):** Everyday Hoodie, Midwestern Flannel, Graphic Tee, Track Jacket, Denim Jacket.
*   **Bottoms (4):** Classic Jeans, Cargo Pants, Athletic Shorts, Comfy Joggers.
*   **Hats/Hair (6):** 6 base hairstyles + Beanie, Baseball Cap, None.
*   **Shoes (3):** Retro Sneakers, Work Boots, Canvas Low-Tops.
*   **Back-Bling (3):** Canvas Backpack, Strapped Skateboard, None.
*   **Unlockable *Fortnite*-Style Shop/Claw Items:** Raccoon Onesie, Frog Bucket Hat, Mini-Arcade Backpack, Creature Plushie Backpack, Fast-Food Visor (Drive-Thru Guy reward), Racing Leather Jacket.

---

## 5. The Starting 6 Vehicles (1 Per Parody Company)

Each vehicle is a **40–70 triangle** *PEAK*-style low-poly body + 4 rotating 8-sided cylinder wheels, using hardware RGB555 palette swaps for paint jobs.

| ID | Brand | Model Name | Box Dimensions (W×H×L) | Top Speed (`m/s`) | Accel | Grip | Mass | Seats | Notes |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `0` | **OWA** | **OWA Cube-E** | `1.8×1.6×3.8m` | `22.0` | High | High | Light | 4 | **Player starter car.** Snappy EV hatchback. |
| `1` | **Huron** | **Huron Saginaw** | `1.9×1.5×4.6m` | `25.0` | Med | Med | Med | 4 | Common traffic + Police cruiser variant. |
| `2` | **Brimmer** | **Brimmer E300** | `1.85×1.4×4.4m` | `29.0` | High | Med-Low | Med | 4 | Boxy 2000s Euro sedan; slides in rain. |
| `3` | **Tanuki** | **Tanuki Civic-R** | `1.75×1.35×4.0m` | `28.0` | High | High | Light | 2 | Parked at Macro Center lot; street racer. |
| `4` | **Timberline**| **Timberline 250**| `2.1×1.9×5.2m` | `23.0` | Med | Off-road | Heavy | 2 | Zero speed penalty on dirt bike trails. |
| `5` | **Bellini** | **Bellini Cuneo** | `2.0×1.15×4.3m` | `38.0` | V.High| High | Light | 2 | Rare wedge supercar / race reward. |

*All physics constants convert to `fx32` at compile time. Driving uses a simplified arcade-sim model (forward velocity + steering yaw rate scaled by speed + lateral velocity damping) so it stays rock-solid at 20 TPS.*

---

## 6. Camera, Controls & Grounded *PEAK* Climbing

*   **3-Mode Camera (`OWL_BTN_Y` tap):**
    1.  `CAM_THIRD_PERSON`: Over-the-shoulder (`2.8m` back, `1.6m` up) on foot; speed-pulled chase cam (`5.0–6.5m` back) in vehicles.
    2.  `CAM_FIRST_PERSON`: Eye level (`1.55m` Y) on foot; hood/dash view in vehicles.
    3.  `CAM_OVERHEAD`: Angled top-down (`18m` up, `60°` pitch).
*   **PEAK-Style Climbing (`player.c`):**
    *   Pressing `OWL_BTN_R` while facing a `CLIMBABLE` AABB face within `0.6m` latches the player onto the surface (`STATE_CLIMBING`).
    *   Stamina pool: `100` units (`FX_FROM_INT(100)`). Drains `12/sec` while climbing (`24/sec` if raining; Coffee Shop espresso buff halves drain for 180 seconds).
    *   Reaching a ledge top (`0.5m` upward clearance check) triggers an auto-mantle onto the roof.
    *   Pressing `OWL_BTN_A` while climbing leaps upward for `20` stamina.

---

## 7. Pocket Interiors, Drive-Thru & Cozy Minigames

Entering any door teleports the player to an isolated pocket room at `Y = -100m` (zero overworld unloading, instant transition):
*   **Starter Apartment (`10m × 8m`):** Bed (Save & Sleep), Mirror (Character Creator), Creature PC Box, and a **10×8 Furniture Decor Grid** (`uint8_t decor_grid[80]`).
*   **Macro Center (`20m × 16m`):** Tech counter (PDA apps, creature scanners, decor), **Claw Machine** (timing minigame for plushies/hats), and retro-console back room.
*   **Coffee Shop (`12m × 10m`):** Counter (Espresso climbing buff), Job Corkboard, and **Barista Rush** (touch / key-sequence drink minigame for cash).
*   **Fast Food Drive-Thru:** Driving into `TRIG_DRIVETHRU_LANE` opens a non-pausing bottom-screen/HUD menu to buy burgers/fries/creature snacks without exiting the car.
*   **Phone Arcade (`OWL_BTN_SELECT`):** 2 lightweight minigames (10×20 Block-Dropper and Endless Runner) playable anytime—including while riding shotgun in co-op.

---

## 8. Scalable Soft AI (`NpcMemory`) & Drive-Thru Vignette

```c
#define NPC_FLAG_PUNCHED    (1u << 0)
#define NPC_FLAG_SAW_WEAPON (1u << 1)
#define NPC_FLAG_ROBBED     (1u << 2)
#define NPC_FLAG_HELPED     (1u << 3)

typedef struct {
    uint16_t npc_id;
    int8_t   disposition;    // -128 (hostile) to +127 (friendly)
    uint8_t  flags;          // NPC_FLAG_*
    uint16_t last_seen_day;
    uint8_t  hp;             // 0..100
    uint8_t  state;          // 0=IDLE, 1=WALK, 2=FLEE, 3=FIGHT, 4=TALK
    int16_t  last_x, last_z; // Meter coords
    uint32_t reserved;
} NpcMemory;
_Static_assert(sizeof(NpcMemory) == 16, "NpcMemory must be 16 bytes");
```

*   **Tier 1 Brain (`#ifdef PROFILE_DSI`):** 3-step contextual passing barks (*"Oh hey"* → *"Hey..."* → *"Have a good one!"* if distance increases, or *"What's up?"* if player stops). Simple fight/flee FSM on `NPC_FLAG_PUNCHED`.
*   **Tier 2 Brain (`#ifdef PROFILE_PC`):** Utility AI reading `NpcMemory`—flees and calls police if `NPC_FLAG_SAW_WEAPON` is set, holds grudges across days, and comments on outfit/weather/active creature.

### Organic Vignette: "The Drive-Thru Window Guy" (`mission.c`)
1.  **Trigger:** Player enters `80m` of `(1,0)` Fast Food while not in a mission.
2.  **Scene:** Crooked **Huron Saginaw** in the drive-thru lane; NPC actor pitched horizontally halfway through the window with oscillating leg angles. Blip `?` appears on PDA radar; cashier barks *"Sir, you can't just climb in here!"*.
3.  **Resolution:** Interact (`X`) with guy → pulls him out, sets `NPC_FLAG_HELPED`, awards `$150` + unlocks **Fast-Food Visor**. Enter his running Huron → steals car, sets `NPC_FLAG_ROBBED`, triggers 1-star police heat.

---

## 9. 32-Byte Creature Genome (`Monster 85` Compatible)

```c
typedef struct {
    uint16_t species_id;     // 0..255
    uint8_t  level;          // 1..100
    uint8_t  pal_variant;    // 0 = Normal, 1 = Rare/Shiny, 2..7 = Color morph
    uint8_t  stats[6];       // HP, ATK, DEF, SPD, SP_ATK, STAMINA
    uint8_t  moves[4];       // Move IDs
    uint8_t  loyalty;        // 0..255 (boosted by Grocery Store treats)
    uint8_t  accessory_id;   // Matching hat/bow
    char     nickname[12];   // Null-terminated ASCII
    uint32_t genome_seed;    // Deterministic trait hash
} CreatureGenome;
_Static_assert(sizeof(CreatureGenome) == 32, "CreatureGenome must be 32 bytes");
```

### 4 Starter Species (Grey-Boxed for 3×3 Slice)
1.  **Pinekit** *(Woods/Trailhead `(0,2)`)* — Small blocky forest fox/raccoon; fast scout.
2.  **Rivulet** *(Riverside Park `(2,2)`)* — Chunky blue river otter/frog; water-edge spawn.
3.  **Cinderpug** *(Downtown Alley `(2,1)`)* — Stubby warm-orange street pup; tough brawler.
4.  **Sparkjay** *(Campus Edge `(0,0)`)* — Bright yellow/blue stylized bird; perches near dorms.

---

## 10. Binary Save (`city.owc`), Talk Radio & Cross-Play

*   **`city.owc` Layout (All Little-Endian, Fixed Size = `3,584 bytes`):**
    *   `[0..63]` `SaveHeader` (64B: `magic "OWC1"`, `version=1`, `day`, `time_of_day`, `cash`, `player_x/y/z` in `fx32`, `crc32`).
    *   `[64..127]` `PlayerAppearance` (64B).
    *   `[128..383]` Owned vehicles (`16 × 16B = 256B`).
    *   `[384..463]` Safehouse Decor Grid (`80B`).
    *   `[464..527]` Mission/Story & Unlock Flags (`64B`).
    *   `[528..1551]` `NpcMemory[64]` (`1,024B`).
    *   `[1552..3599]` `CreatureGenome[64]` (`2,048B`).
    *   **Atomic Saves:** Pause-menu save writes to `save.journal` with trailing CRC32, flushes FAT32 (`hal_file_flush`), then renames/commits to `city.owc`.
*   **Lazlow-Style Talk Radio (`Central 104.7`):** Streams `data/radio_1047.adpcm` (IMA-ADPCM, 16 KB/sec) via `hal_audio_stream_start()` on ARM7 (DSi) or SDL3 audio thread (PC). Reactive news stingers trigger when mission flags flip.
*   **DSi ↔ PC Cross-Play (`net.c`):** PC hosts authoritative 20 TPS sim; DSi sends `12-byte` input packets at 20 Hz over UDP and receives compact entity snapshots inside its 3×3 bubble.
*   **Home Server Shared Pool:** Optional local UDP/HTTP sync to `shared_home.bin` (`pooled_cash`, `decor_grid[80]`, `shared_garage[4]`, `shared_creatures[16]`).

---

## 11. Builder AI Execution Checklist (Build in This Exact Order)

1.  **Step 1 (M0 Compile Gate):** Implement `fx32.c`, `arena.c`, `hal_sdl3.c`, `gfx_gl.c`, `hal_dsi.c`, `gfx_ds.c`. Render a spinning RGB555 cube and bottom-screen/overlay text. **Verify both `superior.exe` and `superior.nds` compile and boot cleanly.**
2.  **Step 2 (Grey-Box 3×3 + Character):** Implement `map_3x3.c` (using `scale = FX_FROM_INT(8)` for 64m blocks), `world.c`, `player.c`, 64B Character Creator, 3-mode camera, and PEAK climbing. **Verify 30+ FPS on melonDS (DSi mode) and 60+ FPS on PC.**
3.  **Step 3 (6 Vehicles + Interiors + Saves):** Implement `vehicle.c` (all 6 parody cars), `interior.c` (Safehouse, Macro Center, Coffee Shop, Drive-Thru, Gas Mart), and `save.c` (`city.owc` + `save.journal`). **Verify SD-card save round-trip between `.exe` and `.nds`.**
4.  **Step 4 (Soft AI + Creatures + Vignette + Cross-Play):** Implement `npc.c` (Tier 1/2), `creature.c` (4 starter species), `mission.c` (Drive-Thru Window Guy + Street Race), and `net.c` (20Hz UDP). **Verify `test_determinism.c` CRC32 match on PC and DSi.**