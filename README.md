# Core Relay — CS-250 Lab 12

CS-250 Data Structures and Algorithms, BSCS-15A, SEECS NUST.

Group: Ali Waqas Ghauri (547738), Usman Sajjad (548684). See `GROUP_MEMBERS.txt`.

A raylib puzzle where three robots (Engineer, Scout, Runner) follow planned orders to deliver the power core to the exit by tick 12. Routes are planned with BFS, orders run from FIFO queues, and generated levels are carved with a seeded iterative DFS.

## Build and run

Needs CMake 3.16+, a C++17 compiler and raylib 5.5 (source tree or installed package).

### Windows (Visual Studio 2022)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DRELAY_RAYLIB_SOURCE_DIR="C:/Libraries/raylib-5.5"
cmake --build build --config Debug
.\build\Debug\core_relay.exe
.\build\Debug\core_relay_console.exe
.\build\Debug\relay_warmup.exe
```

### Linux / MinGW (single-config generator)

```sh
cmake -S . -B build -DRELAY_RAYLIB_SOURCE_DIR=/path/to/raylib-5.5
cmake --build build
./build/core_relay
```

Console checks only (no raylib needed):

```sh
cmake -S . -B build-core -DRELAY_BUILD_WINDOW=OFF
cmake --build build-core
./build-core/core_relay_console
```

`core_relay_console` asks for a seed, then prints the Task 1 checkpoint, the command queues, the fixed-mission traces, the repair and additional checks, the DFS maze counts and the generated level with its winning replay.

## Executables

| Target | Source | What it does |
|---|---|---|
| `relay_warmup` | `src/warmup.cpp` | 5 × 5 practice grid, tile selection, Step / Run / Pause tick counter |
| `core_relay_console` | `src/console_main.cpp` | Console traces and checks for Tasks 1–6 |
| `core_relay` | `src/main.cpp` | The playable game (Tasks 7–9) |

The simulation lives in `src/relay_game.cpp` and does not use raylib, so the console and the window run the same rules. The window also prints each tick's trace to the terminal so both runs can be compared line by line.

## Controls

| Control | Action |
|---|---|
| Click a robot | Select it |
| Click a floor tile | Append a BFS route from the selected robot's planned endpoint |
| Wait | Append one idle tick to the selected robot |
| Clear Plan | Empty the selected robot's list |
| Load Plan | Training plan on the fixed map, winning replay on a generated map |
| Run / Pause / Step | Play at 0.5 s per tick, freeze, or advance exactly one tick |
| Reset | Back to tick 0 on the same map, plans kept |
| Fixed Map | Load the training map (clears plans) |
| Seed box + Generate | Generate a 7 × 7 level from the typed seed (clears plans) |

## Files

| File | Purpose |
|---|---|
| `include/relay_support.hpp`, `src/relay_support.cpp` | Instructor helpers (training data, support placement, replay validation) |
| `include/relay_game.hpp`, `src/relay_game.cpp` | Board, BFS, plans, simulation, DFS maze and level generation |
| `docs/task4_traces.txt` | Successful, failed and repaired traces plus additional checks |
| `docs/generation_seed_2026.txt` | Maze counts, seed, accepted attempt and winning replay |
| `docs/screenshots/` | Blocked move and generated mission win |
