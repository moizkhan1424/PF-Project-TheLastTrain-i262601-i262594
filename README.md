# THE LAST TRAIN

**CS-1002 — Programming Fundamentals (AI & DS)**

## Overview

The Last Train is a deterministic, text-based rescue and exploration game written in C++17. The player explores a building with five floors and four rooms per floor. The mission is to rescue the injured passenger and the cat, discover three clues, unlock the security cabinet, restore Lift 2 and board the train.

The project follows the supplied procedural skeleton: primitive variables, character arrays, multidimensional arrays, pointers and modular functions. It does not use user-defined structs or OOP classes.

## Build and run

Requirements: a C++17-compatible g++ compiler and a terminal. Open the project root (the directory containing `include`, `src`, and `data`). Make sure the `out` directory exists.

Compile all source files together:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

Run on Windows PowerShell:

```powershell
.\last_train.exe
```

Run on Linux/macOS:

```bash
./last_train
```

Run from the project root so the relative data and output paths work correctly. No external libraries are required.

## How to play

At the starting prompt, enter `new 1 1` to start in F1-R1, or `load` to resume a saved game. Starting rooms are checked for reachability.

Example commands for the first few turns:

```text
new 1 1
move 1 2
inspect
collect <
map
objectives
save
```

| Command | Description |
| --- | --- |
| `new F R` | Start a new game at the selected floor and room (start menu only). |
| `load` | Restore a saved game (start menu only). |
| `move F R` | Move to a directly connected, accessible room. |
| `inspect` | Display room contents and discover clues. |
| `collect SYMBOL` | Collect an item from the current room. |
| `use SYMBOL` | Use equipment at its required location. |
| `unlock CODE` | Attempt to unlock the security cabinet. |
| `map` | Show the building and player position. |
| `objectives` | Show the objective checklist. |
| `save` | Save progress and continue playing. |
| `pause` | Save progress and exit. |
| `quit` | Exit without saving new progress. |

### Items and entities

| Symbol | Item or entity | Location |
| --- | --- | --- |
| `<` | Master Key | F1-R2 |
| `)` | Energy Pack (two available) | F1-R4 |
| `\` | Emergency Toolkit | F2-R3 |
| `4` | First clue | F3-R2 |
| `*` | Fuse | F3-R2 |
| `~` | Cat | F3-R3 |
| `;` | Control Panel | F3-R4 |
| `(` | Lift Pass | F3-R4 |
| `!` | Injured passenger | F4-R1 |
| `%` | Medical Kit | F4-R2 |
| `$` | Emergency Access Card | F4-R2 |
| `2` | Second clue | F4-R3 |
| `7` | Third clue | F5-R1 |
| `^` | Cabinet / Train Key | F5-R1 |
| `@` | Cat Carrier | F5-R3 |
| `&` | Observation Token | F5-R4 |

Doors, windows, stairs and lifts provide movement between rooms. The Master Key allows passage through the locked door on Floor 3. Lift 1 operates between Floors 1 and 2. Lift 2 connects Floors 2, 4 and 5, requires a Fuse and Lift Pass for normal travel, and allows up to three emergency trips with the Emergency Access Card before repair.

Use the Medical Kit at F4-R1, the Cat Carrier at F3-R3 and the Fuse at F3-R4. Discover all three clues before unlocking the cabinet at F5-R1, then collect the Train Key. Use the Train Key at F5-R2 once the mission prerequisites are satisfied.

### Resources and score

The starting state is 100 Energy, 50 Time and 0 Score, with an empty inventory. The implementation uses `MAX_ENERGY=100` and `MAX_TIME=50` from the supplied `config.h`. Inventory capacity is 10; the maximum score is 520.

| Action | Energy change | Time change |
| --- | ---: | ---: |
| Door / staircase | -2 | -1 |
| Window | -3 | -2 |
| Lift journey | -4 | -3 |
| Inspect | -1 | -1 |
| Inventory pickup | -1 | -1 |
| Item use / cabinet unlock | -1 | -1 |
| Energy Pack | +25 | 0 |
| Emergency Toolkit | +15 | 0 |
| Observation Token | 0 | +15 |

Invalid actions do not consume resources. Clue and objective points are awarded only once. Resource pickups apply their bonuses immediately rather than occupying inventory slots. The mission ends in defeat when either resource is depleted before completion; completing the mission on the final available unit is treated as victory by this implementation.

## Architecture and files

| Module | Responsibility |
| --- | --- |
| `main_core.cpp` | Initialize state and start the simulation. |
| `level.cpp` | Parse the ASCII map, load initial values and validate starting rooms. |
| `simulator.cpp` | Read commands, control gameplay and check end conditions. |
| `physics.cpp` | Check connections, adjust resources and manage inventory. |
| `switches.cpp` | Handle lift access, locked doors, Fuse installation and cabinet verification. |
| `logger.cpp` | Save, restore and report game state. |
| `util.cpp` | Reusable utility functions. |
| `viewer_iface_core.cpp` | Display dashboard, map, room details and objectives. |

```text
include/                 Header files, constants and declarations
src/core/                Eight C++ implementation files
data/
    building.txt          Static map (read only)
    initial-state.txt     Initial configuration (read only)
    test_victory.txt      Complete mission test
    test_invalid.txt      Invalid actions and locked-door test
    test_resources.txt    Resource pickups test
    test_save.txt         Save test
    test_load.txt         Load test
    test_defeat.txt       Resource depletion test
out/
    savegame.txt          Saved game snapshot
    game_summary.txt      Final session report
docs/
    Project_Diagram.jpg   Architecture diagram
    Flowchart.png         Program flowchart
    ConsoleUI.png         Console screenshot
README.md
CMakeLists.txt
```

The map is stored using a 2D connection array and a 3D room entity array. Entity counts, inventory and objective flags are tracked with parallel arrays. The save file includes player coordinates, resources, inventory, emergency trips, objectives and remaining room entities. The current summary reports final state and objective completion.

## Testing and determinism

Place the six input test files in `data/`. On Windows PowerShell, execute the following commands from the project root:

```powershell
cmd /c ".\last_train.exe < data\test_invalid.txt"
cmd /c ".\last_train.exe < data\test_resources.txt"
cmd /c ".\last_train.exe < data\test_save.txt"
cmd /c ".\last_train.exe < data\test_load.txt"
cmd /c ".\last_train.exe < data\test_defeat.txt"
cmd /c ".\last_train.exe < data\test_victory.txt"
```

Run the save and load tests consecutively. Check that invalid commands do not change resources, repeat pickups and duplicate scoring are rejected, loading restores saved state, and depletion before mission completion produces defeat.

The complete victory run demonstrated a score of 520/520, remaining Energy of 19, remaining Time of 0, and all gameplay objective flags completed. The mission-won flag was true and mission-failed was false.

### Verify reproducible console and file outputs

Run the same fresh-game input twice, copying the generated files after each run:

```powershell
cmd /c ".\last_train.exe < data\test_victory.txt > out\run1.txt"
Copy-Item out\savegame.txt out\save1.txt
Copy-Item out\game_summary.txt out\summary1.txt

cmd /c ".\last_train.exe < data\test_victory.txt > out\run2.txt"
Copy-Item out\savegame.txt out\save2.txt
Copy-Item out\game_summary.txt out\summary2.txt

fc.exe /b out\run1.txt out\run2.txt
fc.exe /b out\save1.txt out\save2.txt
fc.exe /b out\summary1.txt out\summary2.txt
```

Each comparison should report `FC: no differences encountered`. This is the expected determinism check; retain the actual results for the presentation. On Linux/macOS, use input/output redirection with `./last_train`, `cp` to copy the generated files and `cmp` to compare each pair. Keep at least one completed sample `savegame.txt` and `game_summary.txt` in the repository.

## Project architecture diagram

![Project architecture](docs/Project_Diagram.jpg)

## Program flowchart

![Program flowchart](docs/Flowchart.png)

## Console user interface

![Console UI](docs/ConsoleUI.png)
