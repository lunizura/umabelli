# UMABELLI // Tracen Cogitator

[![CI](https://github.com/lunizura/umabelli/actions/workflows/ci.yml/badge.svg)](https://github.com/lunizura/umabelli/actions/workflows/ci.yml)
[![C11](https://img.shields.io/badge/C-11-A8B9CC?style=flat-square&logo=c&logoColor=black)](CMakeLists.txt)
[![Dependencies](https://img.shields.io/badge/Dependencies-Zero-brightgreen?style=flat-square)](Makefile)
[![Sanitizers](https://img.shields.io/badge/Sanitizers-ASan%20%2B%20UBSan-brightgreen?style=flat-square)](.github/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

> **Zero-Dependency ISO C11 *Umamusume* Career & Race Physics Cogitator**
> *118 Global Playable Cards · 14 Real JRA/NAR G1 Courses · Tick-Accurate 2nd Anniversary Engine · No `-lm` Required*

```text
┌──────────────────────────────────────────────────────────────────────────────────┐
│ [URA] UMABELLI // TRACEN COGITATOR (GLOBAL 2ND ANNI ENGINE)                      │
│ 118 Global Umas | 14 G1 Courses | Monte Carlo N=200 | Pure ISO C11               │
└──────────────────────────────────────────────────────────────────────────────────┘
```

Adapted from the tactical terminal aesthetic of [**omnisbelli**](https://github.com/lunizura/omnisbelli), **UMABELLI** pairs a full URA Finale career manager with a tick-by-tick (`dt = 0.0666s`) *Umamusume: Pretty Derby* Global 2nd Anniversary race physics simulator and Monte Carlo forecast engine — written in strict ISO C11 with zero external libraries (even `sqrt`, `ln`, `exp`, `pow`, and `log10` are implemented in pure C so it links without `-lm`).

---

## Sample Race Capture

A real deterministic capture from headless mode (`--quick-sim --seed 42 --course 11 --uma 100701 --sims 200`) at **Arima Kinen (Nakayama, 2500m Turf, Firm)** — where 6.0%-chance **Nice Nature** edges out 94.0%-favored **Gold Ship** by **0.5 L** (`2:25.01` vs `2:25.08`):

![Sample headless race telemetry](docs/assets/sample-race.png)

Plain-text capture: [`docs/assets/sample-race.txt`](docs/assets/sample-race.txt)

---

## Key Features

### 1. 118 Verified Global Playable Cards & 14 G1 Courses
- **Full Global Roster:** 118 playable cards (launch through *Mr. C.B.* and *Twin Turbo*) with verified base-stat and growth-rate invariants (checked automatically in `tests/test_engine.c`), interactive search/filter by name, distance, running style, and rarity, plus a **Custom Uma** creator.
- **14 Real JRA/NAR G1 Tracks:** Turf and Dirt courses across Sprint, Mile, Medium, and Long distances with authentic `SlopePer %` hill segments, course-threshold stat bonuses, and final-straight coordinates.

### 2. Global 2nd Anniversary Race Physics Engine (`src/physics.c`)
- **4-Phase Simulation (`dt = 0.0666s`):** Early-Race, Mid-Race, Late-Race, and Last Spurt with sub-tick finish-line interpolation and `1.18x` display-time scaling.
- **Stat & Condition Modifiers:** 1200 soft cap (half scaling above 1200) / 2000 hard cap, Mood (`Awful`–`Great`), Ground (`Firm`–`Heavy`), Surface/Distance/Strategy aptitudes, and conditional Green passive skills evaluated at gate init.
- **Stamina & Tactical Mechanics:** Quadratic HP burn with late-race Guts multiplier, Last Spurt planner, Start Delay & Start Dash, Position Keep, Rushed state, Spot Struggle, Final-Straight Dueling, downhill Wit activation, and 2nd Anniversary Charge Up (`Power > 1200`).
- **Monte Carlo Forecast:** Pre-race `N=200` (configurable `1..5000` via CLI) Win %, Top-3 %, and average finish time projections.
- **Deterministic PRNG:** Built-in xorshift32 generator seedable via `--seed <uint>` for reproducible telemetry and benchmarking.

### 3. Dual-Mode URA Career & Custom Data Structures (`src/career.c`, `src/lists.c`)
- **Quick 18-Turn** and **Full 78-Turn URA Finale** career loops with Lv1–Lv5 training tables, `support_grid[5][6]` 2D matrix, Rainbow Friendship bonuses, failure-rate curve, Rest RNG (including Night Owl), Summer Camp, and April Inspiration.
- **Hand-Rolled Data Structures & Recursion:**
  - **Doubly Linked List #1:** Career Turn History with **Undo / Redo** (branching cleanly discards and frees forward timeline nodes).
  - **Doubly Linked List #2:** Equipped Skill Deck (24 buyable White/Gold/Green skills, forward & reverse traversal, exact-before-substring deletion with SP refund).
  - **Circular Linked List:** Annual G1 Race Calendar with rotation, custom race insertion, search, and deletion.
  - **Singly Linked List:** Persistent Hall of Fame (`umabelli_hof.txt`) with 6 seeded legends and delimiter-safe serialization.
  - **Recursion:** 3-generation pedigree spark inheritance tree (Parent → Grandparents → Great-Grandparents) and top-down recursive MergeSort for both Hall of Fame rankings and race standings.

### 4. Cogitator HUD & Cross-Platform Terminal Handling (`src/hud.c`)
- **5 Phosphor Palettes:** Green, Amber, Cyan, Slate, and Plain, with player-row accent highlighting and column-aligned Unicode box-drawing borders.
- **Windows UTF-8 & ANSI Auto-Setup:** Automatically calls `SetConsoleOutputCP(CP_UTF8)`, `SetConsoleCP(CP_UTF8)`, and enables `ENABLE_VIRTUAL_TERMINAL_PROCESSING` when attached to a Windows console (preventing CP437 mojibake like `ΓöîΓöÇΓöÇ...ΓöÉ`), restoring original console settings on exit.
- **Graceful Fallbacks:** Honors [`NO_COLOR`](https://no-color.org/), falls back to plain ASCII on `TERM=dumb` or legacy consoles without VT support, and exposes `--ascii`, `--no-color`, `--palette`, and `--playback` flags.
- **Forensic Telemetry (`src/telemetry.c`):** Exports RFC 4180–escaped tick-by-tick race curves (`umabelli_telemetry.csv`) and race standings + key event feed (`umabelli_report.txt`).

---

## Quick Start

### GCC / Clang (Zero Flags, No `-lm`)
```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Iinclude src/*.c -o umabelli
./umabelli
```

### Makefile (Linux / macOS / MSYS2)
```bash
make            # Build optimized umabelli binary
make test       # Build and run automated engine test suite (441 checks)
make asan       # Run engine test suite under ASan + UBSan
make amalgamate # Generate standalone single-file dist/umabelli.c
```

### CMake (Cross-Platform / MSVC)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Windows (MinGW Batch Scripts)
```bat
build.bat
test.bat
umabelli.exe
```

### Single-File Amalgamation
```bash
python3 scripts/amalgamate.py
gcc -std=c11 -Wall -Wextra -Werror -pedantic -O2 dist/umabelli.c -o umabelli
```

---

## CLI Reference

Run with no arguments to launch the interactive menu, or pass flags for scripting and headless telemetry:

| Flag | Description |
|:---|:---|
| `-h`, `--help` | Print CLI usage and exit |
| `-v`, `--version` | Print version, roster size, and course count |
| `--ascii` | Force plain ASCII borders (`+`, `-`, `\|`) |
| `--no-color`, `--plain` | Disable ANSI colors (also honors `NO_COLOR`) |
| `--palette <name>` | Initial palette: `green`, `amber`, `cyan`, `slate`, `plain` |
| `--playback <mode>` | Race playback: `animated`, `step`, `instant` |
| `--seed <uint>` | Deterministic RNG seed |
| `--list-courses` | List all 14 G1 courses with distance, surface, and slope count |
| `--list-roster [query]` | List all 118 Global Umas, optionally filtered by name/title |
| `--quick-sim` | Run a headless exhibition race + Monte Carlo forecast |
| `--course <0..13>` | Course index for `--quick-sim` (default: `11`, Arima Kinen) |
| `--ground <cond>` | `firm`, `good`, `soft`, or `heavy` (default: `firm`) |
| `--uma <id>` | Player Uma card ID for `--quick-sim` (default: `100701`, Gold Ship) |
| `--sims <N>` | Monte Carlo iterations, `1..5000` (default: `200`) |
| `--csv <path>` | Export tick-by-tick race curve CSV after `--quick-sim` |
| `--report <path>` | Export race standings & event log TXT after `--quick-sim` |

Example:
```bash
./umabelli --quick-sim --seed 42 --course 10 --ground soft --uma 100601 --sims 500 --csv japan_cup.csv
```

---

## Architecture

```text
umabelli/
├── include/
│   ├── types.h          # Shared structs, enums, and physics/career constants
│   ├── math_util.h      # Pure-C math (no -lm), xorshift32 PRNG, tracked alloc, safe input
│   ├── roster.h         # 118 Global cards, 14 G1 courses, 24 skills, 6 support presets
│   ├── lists.h          # SLL (HoF), DLL (Undo/Redo & Skills), CLL (Calendar), recursion
│   ├── physics.h        # 4-phase race simulator, Monte Carlo forecast, rating/time helpers
│   ├── telemetry.h      # HoF persistence, RFC 4180 CSV & TXT report exporters
│   ├── hud.h            # Terminal setup/fallback, ANSI palettes, box-drawing renderers
│   └── career.h         # Interactive URA career loop & exhibition wizard
├── src/                 # Corresponding C11 implementations + CLI entry point (main.c)
├── tests/
│   └── test_engine.c    # 441-check automated suite + live heap allocation leak check
├── scripts/
│   └── amalgamate.py    # Zero-dependency single-file dist/umabelli.c generator
├── docs/assets/         # Sample deterministic race capture (PNG + TXT)
├── .github/workflows/   # CI matrix (GCC, Clang ASan+UBSan, MSVC, MinGW, macOS)
├── CMakeLists.txt
├── Makefile
├── build.bat
├── test.bat
└── LICENSE
```

---

## Verification

- **441 automated engine & invariant checks** in `tests/test_engine.c` covering pure-C math accuracy, all 118 card base-stat/growth-rate invariants, all 14 G1 courses, Monte Carlo probability sums, recursive MergeSort, 3-generation pedigree spark inheritance, SLL/DLL/CLL edge cases, race-time rounding boundaries, pipe/quote serialization safety, determinism, and zero leaked heap allocations via `uma_mem_live_count()`.
- **Continuous Integration** (`.github/workflows/ci.yml`) compiles and tests across Ubuntu GCC, Ubuntu Clang (`ASan + UBSan`), Windows MSVC (CMake/CTest), Windows MinGW GCC, and macOS Clang, including single-file amalgamation verification.

---

## License & Disclaimer

Distributed under the **MIT License**. See [`LICENSE`](LICENSE) for details.

*Umamusume: Pretty Derby* is a trademark of Cygames, Inc. This is an independent, non-commercial fan simulation project created for educational and software engineering purposes.
