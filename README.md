# Modwin Engine

A 2D game engine, live tile editor, and top-down action-RPG prototype written in C++17 and SDL3.

The project is built to practice low-level engine architecture and C++ ownership fundamentals while developing a playable game. Engine systems and gameplay are separated behind a versioned, pure-C ABI (`ModwinGameApi.h`) so the simulation stays native and decoupled from gameplay code.

> **Status:** Active prototype under development. Core engine, editor, map, audio, collision, and weapon-attack systems are working; enemies, combat resolution, and multi-map progression are still in progress.

## Screenshots

| Play Mode | Edit Mode |
| --- | --- |
| ![Play Mode](screenshots/play_mode_editor_interface.png) | ![Edit Mode](screenshots/editing_mode_interface.png) |

## Features

### Implemented
- **Engine & Runtime:** SDL3 windowing, rendering, input, vsync, seconds-based frame timing, fixed 60 Hz simulation step, and `spdlog` logging.
- **C ABI Boundary:** Separate `modwin_engine` and `modwin_gameplay` CMake targets communicating through a C-compatible v1 function-table ABI (`include/modwin/abi/ModwinGameApi.h`) with opaque, generation-checked entity handles and batched commands.
- **Maps & Persistence:** Finite orthogonal TMX parsing/serialization (TinyXML2) with multiple tilesets/layers, Tiled flip flags, map metadata, map objects, dirty-state tracking, and atomic temp-file saving.
- **Live Editor (Dear ImGui):** Edit/Play mode switching, layer and tileset selection, visual tile palette, click-and-drag paint/erase tools, camera controls with zoom/clamping, hovered-tile highlighting, and unsaved-changes prompt on exit.
- **Movement, Camera & Collision:** Kinematic character movement (acceleration/deceleration, normalized diagonals), rigid-body force integration, X/Y tile collision resolution (`CollisionWorld`), and a deadzone-following `GameCamera`.
- **Audio & Assets:** `AudioManager` with looping music loaded from TMX metadata and 16-channel SFX playback, plus path-independent resource resolution (`ProjectContext`) and recursive sprite texture loading.
- **Gameplay Prototype:** Animated player entity spawned from TMX map objects, saved Play-mode state across transitions, and dynamic weapon attacks (texture swap, overlay weapon entity spawning, animation sync, movement lock, and SFX).

### In Progress / Not Yet Implemented
- Combat hitboxes, damage, health, death, and enemy AI (`EnemySprite`, `CollectibleSprite`, `ProjectileSprite`, and `TriggerSprite` are scaffolded only)
- Multi-map transitions, doors, inventory, NPCs, and dialogue
- Editor undo/redo, object placement, collision painting, layer management, and mouse pan/zoom
- Dynamic module loading or managed scripting hosts (the C ABI is the boundary, not yet hosted by C#/Java)

## Architecture

- **`modwin_engine`** owns platform services, rendering, audio, TMX I/O, physics/collision, animation, the Dear ImGui editor, and runtime entity storage.
- **`modwin_gameplay`** compiles only against `ModwinGameApi.h` with no link dependency on SDL or engine C++ types.
- **Boundary Rules:** Fixed-width types, plain C structs, explicit result codes, and UTF-8 borrowed strings—no C++ classes, exceptions, STL containers, or SDL types cross the ABI.
- **Frame Loop:** Process SDL/ImGui events → build editor UI & handle Edit/Play transitions → capture input & submit batched gameplay commands → step fixed 60 Hz simulation (or editor tools) → render map, entities, and UI.

### Engineering Priorities
- **Explicit ownership & RAII:** Prefer `std::unique_ptr`, automatic storage, and const-correct interfaces over raw owning pointers or manual `new`/`delete`.
- **Hard module separation:** Keep platform, rendering, and SDL types inside `modwin_engine` behind the pure-C ABI.
- **Data-driven levels:** Define maps, metadata, and gameplay objects in Tiled `.tmx` files rather than hard-coded level state.

## Tech Stack

| Dependency | Purpose |
| --- | --- |
| C++17 / C | Engine, reference gameplay module, and public ABI |
| CMake 3.28+ / vcpkg | Build system and manifest-mode dependency management |
| SDL3 / SDL3_image | Windowing, input, 2D rendering, audio, and PNG loading |
| Dear ImGui | Vendored runtime editor UI (`external/imgui`) |
| TinyXML2 | TMX map parsing and serialization |
| spdlog | Runtime logging |
| CTest | Automated test suite |

## Project Structure

```text
modwin-engine/
├── external/imgui/        # Vendored Dear ImGui + SDL3 backends
├── include/
│   ├── modwin/abi/        # Public C-compatible engine/game contract
│   ├── core/              # Engine lifecycle and ResourcePaths
│   ├── editor/            # Editor state, UI, camera, and controller
│   ├── game/              # Native gameplay module (GameSession, Player, Weapon)
│   ├── graphics/          # Textures, TileMap, MapParser, MapSerializer
│   ├── audio/             # AudioManager and SoundClip
│   ├── physics/           # Math, rigid bodies, kinematic movement, collision
│   ├── runtime/           # Engine-owned entities and handle validation
│   ├── component/         # Animation and kinematic components
│   ├── camera/            # Shared 2D camera
│   ├── input/             # SDL event/keyboard handling
│   └── time/              # Frame clock
├── src/                   # Implementations mirroring include/
├── tests/                 # Editing, TMX, physics, ABI, and contract tests
├── resources/             # Maps, sprites, tilesets, and audio assets
├── vcpkg.json             # Dependency manifest
└── CMakeLists.txt
```

## Getting Started

### Prerequisites
- CMake 3.28+
- A C++17 compiler (developed and tested on Windows with MinGW-w64 GCC)
- [vcpkg](https://github.com/microsoft/vcpkg) with `VCPKG_ROOT` set in your environment

### Build

```powershell
# Configure (pass MinGW triplets on Windows with MinGW)
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-mingw-dynamic `
  -DVCPKG_HOST_TRIPLET=x64-mingw-dynamic

# Build
cmake --build build --target modwin_game -j 4
```

On Windows, post-build steps copy runtime DLLs and `resources/` beside `build/bin/modwin_game.exe`.

### Run

```powershell
# Open the default copied map
.\build\bin\modwin_game.exe

# Or pass a specific TMX map path explicitly
.\build\bin\modwin_game.exe ".\resources\maps\map.tmx"
```

### Tests

```powershell
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

Registered CTest targets:
- `modwin_tile_editing_tests` — tile editing, coordinate math, and TMX save/reload round-trips
- `modwin_foundation_tests` — camera bounds, physics/kinematic movement, input bindings, and handle generation/invalidation
- `modwin_abi_c_test` — pure-C compilation check for `ModwinGameApi.h`
- `modwin_game_module_tests` — game-module lifecycle and command submission contract tests

## Controls

| Mode | Action | Input |
| --- | --- | --- |
| **Play** | Move | `W` `A` `S` `D` |
| **Play** | Attack | `Space` |
| **Edit** | Select tile | Click tile in palette |
| **Edit** | Paint / Erase | Select tool, left-click or drag |
| **Edit** | Select layer | Click layer name in sidebar |
| **Edit** | Camera / Zoom | Sidebar position & zoom controls |
| **Edit** | Save map | Click **Save** in sidebar |

## Roadmap

1. **Combat & Gameplay Loop:** Wire weapon hitboxes, enemy AI, health/damage, pickups, and interactable triggers.
2. **Connected World:** Add explicit level transitions, spawn points, and per-level state persistence.
3. **Editor Improvements:** Mouse pan/zoom, undo/redo, layer controls, object placement, and collision painting.
4. **Polish & Tooling:** Additional tests, CI, profiling/tile culling, and release packaging.

## License

This project is licensed under the [MIT License](LICENSE).