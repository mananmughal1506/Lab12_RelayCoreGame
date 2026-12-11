# Core Relay

CS-250 Data Structures and Algorithms, Lab 12 (group work).

| Member | GitHub | Tasks |
|---|---|---|
| Abdul Manan Zaheer | mananmughal1506 | 1, 2, 3, 4, 7, 8 |
| Mahad Mukhtar | mahadmady52-cmd | 5, 6, 9, 10 |

Three robots share one board. The Engineer holds a pressure plate to open the gate, the Scout freezes the cart at a
switch, and the Runner carries the power core to the exit. The player plans every robot's moves with the mouse, then
runs the plan tick by tick. The core must be delivered by tick 12.

- **BFS** plans shortest routes (neighbor order up, right, down, left).
- **FIFO queues** hold each robot's commands. A blocked Move stays at the front and is retried.
- **Iterative DFS** with an explicit stack carves seeded 7 x 7 mazes for generated levels.

## Build

Requirements: CMake 3.16 or newer, Visual Studio 2022 (or its Build Tools) with **Desktop development with C++**,
and the raylib 5.5 source extracted somewhere on disk. In PowerShell, from this folder:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DRELAY_RAYLIB_SOURCE_DIR="C:/Libraries/raylib-5.5"
cmake --build build --config Debug
ctest --test-dir build -C Debug
```

To build only the console programs without raylib, configure a separate folder with `-DRELAY_BUILD_WINDOW=OFF`.

## Programs

| Program | Purpose |
|---|---|
| `build\Debug\core_relay.exe` | The game window |
| `build\Debug\relay_tests.exe` | Task 1 checks: board layers and BFS |
| `build\Debug\task2_tests.exe` | Task 2 checks: plan editing and FIFO queues |
| `build\Debug\task3_tests.exe` | Task 3 checks: tick order and tile rules |
| `build\Debug\mission_trace.exe` | Task 4: successful, broken and repaired mission traces |
| `build\Debug\maze_check.exe 2026` | Task 5: seeded DFS maze and its checks |
| `build\Debug\generate_level.exe 2026` | Task 6: objective placement and winning replay (add `--force-reject` to test the fallback) |

## Playing

1. **Fixed map** loads the 5 x 5 training map. **Generate 7 x 7 map** builds a level from the seed field.
2. Click a robot, then click a destination to append a BFS route. **Wait** (or W) adds an idle tick and
   **Clear plan** empties the selected robot's list.
3. **Run** / **Pause** (Space), **Step** (N) and **Reset** (R) control playback at one tick per 0.5 s.
   Plans can only be edited before a run or after Reset.
4. A blocked move is framed in red with its cause, and the recent events list shows each tick.
   **Broken plan** (fixed map) and **Replay plan** (generated map) load ready-made plans.

## Layout

| Path | Contents |
|---|---|
| `include/board.hpp`, `src/board.cpp` | Terrain layer and BFS `findPath` |
| `include/plan.hpp`, `src/plan.cpp` | Editable plans and FIFO command queues |
| `include/simulation.hpp`, `src/simulation.cpp` | `stepTick`, tile rules and the console trace |
| `include/maze.hpp`, `src/maze.cpp` | Seeded iterative DFS maze |
| `include/generator.hpp`, `src/generator.cpp` | Objective placement and replay validation |
| `include/relay_support.hpp`, `src/relay_support.cpp` | Instructor helpers (training map, placements, replay) |
| `src/main.cpp` | raylib interface |
| `tests/`, `tools/` | Console checks and evidence programs |
| `docs/` | Task 4 trace and notes, Task 10 playtest record |
