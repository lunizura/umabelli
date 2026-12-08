# UMABELLI // Tracen Cogitator

Pure ISO C11 Umamusume career and race physics simulator built for **Responsi 2 — Praktikum Konsep Pemrograman** (Muhammad Izzul Islam, `21114012610103`).

## Build & Run

Zero external libraries and no `-lm` flag required:

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude src/*.c -o umabelli
./umabelli
```

Or on Windows:

```bat
build.bat
umabelli.exe
```

Run automated tests + leak check:

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude tests/test_engine.c src/math_util.c src/roster.c src/lists.c src/physics.c src/telemetry.c -o test_engine
./test_engine
```

## Features

- **118 Global Playable Cards** (Launch through Dec 2026 *Mr. C.B.* & *Twin Turbo*) with search/filter by name, distance, running style, and rarity, plus a Custom Uma creator.
- **Global 2nd Anniversary Race Engine:** 4 phases (`dt = 0.0666s`), 1200 soft cap / 2000 hard cap, Mood/Ground/Aptitude/Course-Threshold modifiers, 14 real JRA/NAR G1 tracks with `SlopePer %` hills, quadratic HP burn + Guts multiplier, Last Spurt planner, Start Delay, Position Keep, Rushed, Spot Struggle, Dueling, 2nd Anni Charge Up (`Power > 1200`), and `N=200` pre-race Monte Carlo Win%/Top-3% forecast.
- **Dual-Mode URA Career:** Quick 18-turn demo mode and full 78-turn URA Finale mode with Lv1–Lv5 training values, `support_grid[5][6]` 2D matrix, Rainbow Friendship bonuses, Rest RNG, April Inspiration, Skill Shop (DLL), Turn Undo/Redo (DLL), Circular G1 Calendar (CLL), and persistent Hall of Fame (SLL) with 3-generation recursive pedigree inheritance and recursive MergeSort.
- **Forensic Telemetry:** Exports tick-by-tick race curves to `umabelli_telemetry.csv` and race standings to `umabelli_report.txt`.
