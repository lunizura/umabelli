# Pemetaan Materi & Referensi Laporan Responsi 2 — UMABELLI

Dokumen ini disiapkan untuk memudahkan penyusunan laporan PDF (`21114012610103_MuhammadIzzulIslam_Responsi2.pdf`) sesuai ketentuan template `.docx`.

## Alur Program (Untuk Bab 4 — Flowchart)

```mermaid
flowchart TD
    Start([Start]) --> Init[Init RNG, CLL Calendar, Load/Seed SLL Hall of Fame]
    Init --> Menu{Menu Utama CLI}
    Menu -->|1| Career[URA Career 18/78 Turn + Legacy + Skill DLL + Undo/Redo DLL]
    Menu -->|2| Exhib[Quick G1 Exhibition + Monte Carlo N=200 + Live Track]
    Menu -->|3| Roster[Browse/Search 118 Global Umas + Custom Creator]
    Menu -->|4| Cal[G1 Calendar Manager - Circular Linked List]
    Menu -->|5| Hof[Hall of Fame SLL + Recursive MergeSort + 3-Gen Pedigree]
    Menu -->|6| Exp[Export Telemetry CSV & TXT]
    Menu -->|7| Set[HUD Settings: Palette / Playback / ASCII]
    Career --> Menu
    Exhib --> Menu
    Roster --> Menu
    Cal --> Menu
    Hof --> Menu
    Exp --> Menu
    Set --> Menu
    Menu -->|0| Free[Free SLL/CLL + Cek Live Allocations == 0]
    Free --> End([Exit])
```

## Tabel Pemetaan 11 Materi Praktikum (Untuk Bab 6)

| No | Materi | File & Fungsi Utama | Penjelasan Singkat Penggunaan |
|---:|---|---|---|
| 1 | **Data Type & Variable** | `include/types.h`, `src/physics.c` | Menggunakan `int` (stat, turn, jarak), `double` (kecepatan, HP, peluang menang), `char` (grade `S..G`, kanvas lintasan), serta `#define` & `const` (`DT_SEC`, `BASHIN_M`, `STAT_SOFT_CAP`). |
| 2 | **Operators & Expression** | `src/physics.c` (`simulate_race`, `calc_phase_base_target`), `src/career.c` (`execute_training`) | Perhitungan fisika balap (konsumsi stamina kuadratik, `BaseSpeed`, target speed, persentase gagal latihan, estimasi Monte Carlo, dan rating akhir). |
| 3 | **Conditional** | `src/main.c` (`main`), `src/physics.c` (`simulate_race`), `src/roster.c` (`aptitude_rank_value`) | `switch-case` pada navigasi menu utama/browser dan konversi grade; `if-else` dan `nested if` pada transisi fase balapan, cek Last Spurt, serta cek kegagalan/rainbow latihan. |
| 4 | **Loop** | `src/main.c`, `src/physics.c`, `src/hud.c` | `do-while` pada loop menu utama dan validasi input (`read_int_range`); `while` pada simulasi tick balapan; `for` pada Monte Carlo 200×; **nested `for`** pada kanvas lintasan 2D (`hud_render_race_frame`) dan matriks kartu pendukung (`hud_render_career_dashboard`). |
| 5 | **Array & Multidimensional Array** | `src/roster.c` (`GLOBAL_ROSTER[118]`), `src/hud.c` (`track_canvas[6][49]`), `src/career.c` (`URA_TRAIN_TABLE[5][5][7]`, `support_grid[5][6]`) | Array 1D untuk katalog 118 Uma & 14 trek G1; Array 2D untuk grid lintasan balap 6 jalur serta matriks penempatan Support Card per fasilitas; Array 3D untuk tabel nilai latihan URA Lv1–Lv5. |
| 6 | **Function & Procedure** | `src/physics.c`, `src/career.c`, `src/lists.c` | Fungsi bernilai balik (`calc_uma_rating`, `history_undo`, `merge_sort_veterans_recursive`, `read_int_range`) dan prosedur `void` (`simulate_race`, `execute_training`, `hud_render_race_frame`) dengan parameter terstruktur. |
| 7 | **Pointers** | `src/lists.c`, `src/career.c`, `src/math_util.c` | *Pass by reference* (`execute_training(CareerState *cs, ...)`, `history_push(TurnSnapshotNode **head, ...)`), pointer ke struct, serta alokasi dinamis `uma_malloc`/`uma_free` yang dibebaskan seluruhnya sebelum keluar. |
| 8 | **String** | `src/math_util.c` (`read_line`, `str_contains_ci`), `src/telemetry.c` | Input string aman berbasis `fgets` (bebas bug buffer `scanf`), manipulasi string menggunakan `strcpy`, `strncpy`, `strcmp`, `strlen`, `snprintf`, dan pencarian *case-insensitive*. |
| 9 | **Struct** | `include/types.h` | Struct bersarang `UmaCard` (`StatBlock`, `AptitudeSet`, `UniqueSkillSpec`), `CourseSpec` (`SlopeSegment`), `CareerState`, `RaceResult`, serta node linked list (`VeteranNode`, `TurnSnapshotNode`, `SkillNode`, `CalendarNode`). |
| 10 | **Linked List (SLL, DLL, CLL)** | `src/lists.c` | **SLL** (`VeteranNode`: insert, delete, search, display Hall of Fame); **DLL #1** (`TurnSnapshotNode`: undo/redo karier); **DLL #2** (`SkillNode`: insert/delete/search + tampil maju/mundur); **CLL** (`CalendarNode`: rotasi jadwal balap G1 tahunan). |
| 11 | **Recursion** | `src/lists.c` (`calc_pedigree_spark_recursive`, `print_pedigree_tree_recursive`, `merge_sort_veterans_recursive`, `merge_sort_standings_recursive`) | **1)** Pewarisan Legacy Spark 3 generasi (Parent `1.0x` -> Grandparent `0.5x` -> Great-GP `0.25x`); **2)** Pengurutan top-down *MergeSort* rekursif pada daftar Hall of Fame dan hasil finis balapan. |
