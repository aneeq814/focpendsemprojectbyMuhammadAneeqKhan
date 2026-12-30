# SHOOTING RANGE SIMULATOR GAME
### Technical Specification, Architectural Layout, Pseudocode, Complete Flow Sheet & Development Evolution *(Clean Hybrid C++ Edition)*

---

> **Project Identity & Academic Credit**
>
> | Field | Details |
> | :--- | :--- |
> | **Official Title** | Virtual Firearm Pre-Screening & Shooting Range Simulator Game *(Clean Hybrid C++ Edition)* |
> | **Author / Owner** | **Muhammad Aneeq Khan** — *A proud NUSTIAN* (*Aneeq's Shooting Club*) |
> | **Academic Context** | **FOCP End Semester Project** *(Fundamentals of Computer Programming — Weeks 1–16)* |
> | **Architecture Style** | **Clean Hybrid C++**: 100% FOCP core concepts (`struct`, `enum`, 1D/2D arrays, 2×2 rotation matrices, pointers & pointer arithmetic, `new[]`/`delete[]` dynamic heap memory, recursion, Linear Search & Selection Sort, `<fstream>` file I/O) organized cleanly inside 7 beginner-level OOP `class`es |
> | **Software Version** | `2.0.0` (C99 Prototype → C++20 Enhanced Edition → Clean Hybrid FOCP Edition) |
> | **Core Stack** | ISO C++ (compiled cleanly with `/W4 /permissive-` / `-Wall -Wextra -Wpedantic`), raylib `5.5`, CMake `3.16+`, CTest, Windows Media Foundation (`mfplat`, `mfreadwrite`) |
> | **Codebase Metrics** | **3,775 lines of C++** across 18 files (`613` header, `3,036` source, `126` test — **48/48 assertions passing**) + `95` lines CMake |
> | **Document Date** | December 10, 2026 |

---

## Table of Contents

1. [Complete Project Specifications](#1-complete-project-specifications)
   - [1.1 System, Build & Rendering Specifications](#11-system-build--rendering-specifications)
   - [1.2 Clean Hybrid C++ & FOCP Syllabus Coverage](#12-clean-hybrid-c--focp-syllabus-coverage)
   - [1.3 Arsenal Specifications (6 Weapons)](#13-arsenal-specifications-6-weapons)
   - [1.4 Drill Mode Specifications (4 Modes)](#14-drill-mode-specifications-4-modes)
   - [1.5 Scoring, Hitbox Geometry, Streak & Rank Rules](#15-scoring-hitbox-geometry-streak--rank-rules)
   - [1.6 Instructor ANEEQ Live Range Officer AI](#16-instructor-aneeq-live-range-officer-ai)
   - [1.7 High-Fidelity Streaming Audio, Procedural SFX, VFX & Persistence](#17-high-fidelity-streaming-audio-procedural-sfx-vfx--persistence)
   - [1.8 Input Controls & Accessibility Matrix](#18-input-controls--accessibility-matrix)
   - [1.9 Automated Unit Test Specifications (`range_tests`)](#19-automated-unit-test-specifications-range_tests)
2. [Project Layout & Architectural Design](#2-project-layout--architectural-design)
   - [2.1 Repository Directory Layout](#21-repository-directory-layout)
   - [2.2 Subsystem Dependency Architecture](#22-subsystem-dependency-architecture)
   - [2.3 Source Module Responsibility Matrix](#23-source-module-responsibility-matrix)
   - [2.4 Visual Screen Layouts & UI Palette (1280×720 Canvas)](#24-visual-screen-layouts--ui-palette-1280x720-canvas)
3. [Complete Flow Sheet Diagrams](#3-complete-flow-sheet-diagrams)
   - [3.1 Master End-to-End Game Flow Sheet](#31-master-end-to-end-game-flow-sheet)
   - [3.2 Shot Trigger, Spread, Recursive Hit Detection & Heap Logging Pipeline](#32-shot-trigger-spread-recursive-hit-detection--heap-logging-pipeline)
   - [3.3 Application State Machine (`GameState`)](#33-application-state-machine-gamestate)
   - [3.4 Evaluation Clipboard Staged Reveal Sequence](#34-evaluation-clipboard-staged-reveal-sequence)
4. [Complete Project Pseudocode](#4-complete-project-pseudocode)
   - [4.1 Application Entrypoint & Main Game Loop](#41-application-entrypoint--main-game-loop)
   - [4.2 Asset Discovery, Initialization & Borderless Fullscreen](#42-asset-discovery-initialization--borderless-fullscreen)
   - [4.3 State Machine Routing, Audio-First Video Update, Settings, Terms & Armory](#43-state-machine-routing-audio-first-video-update-settings-terms--armory)
   - [4.4 Core Range Simulation Tick & Pointer-Arithmetic Target Loop (`Session::Update`)](#44-core-range-simulation-tick--pointer-arithmetic-target-loop-sessionupdate)
   - [4.5 Trigger Execution, Recursive Hit Search & Dynamic Heap Shot Log](#45-trigger-execution-recursive-hit-search--dynamic-heap-shot-log)
   - [4.6 2×2 Rotation Matrix Algebra & Recursive Number Formatting](#46-2x2-rotation-matrix-algebra--recursive-number-formatting)
   - [4.7 Procedural Heap PCM Audio Synthesizer & High-Buffer Streaming Mixer](#47-procedural-heap-pcm-audio-synthesizer--high-buffer-streaming-mixer)
   - [4.8 Instructor ANEEQ Reactive Coaching Engine](#48-instructor-aneeq-reactive-coaching-engine)
   - [4.9 Fixed-Array Visual Effects & Shell Ejection Physics (`VfxManager`)](#49-fixed-array-visual-effects--shell-ejection-physics-vfxmanager)
   - [4.10 Windows Media Foundation MP4 Decoder with Pointer-Arithmetic Swizzling](#410-windows-media-foundation-mp4-decoder-with-pointer-arithmetic-swizzling)
   - [4.11 Evaluation Clipboard Staged Reveal & Statistical Shot Grouping](#411-evaluation-clipboard-staged-reveal--statistical-shot-grouping)
   - [4.12 Run History Selection Sort & `<fstream>` File Handling](#412-run-history-selection-sort--fstream-file-handling)
5. [Evolution & Development History of the Game](#5-evolution--development-history-of-the-game)
   - [5.1 High-Level Evolution Roadmap](#51-high-level-evolution-roadmap)
   - [5.2 Chronological Development Log (Git + Session Progress)](#52-chronological-development-log-git--session-progress)
   - [5.3 Quantitative Milestone Progression](#53-quantitative-milestone-progression)
   - [5.4 Key Engineering Refinements & Bug Fixes](#54-key-engineering-refinements--bug-fixes)

---

## 1. Complete Project Specifications

### 1.1 System, Build & Rendering Specifications

The **Shooting Range Simulator Game** is a real-time 2D desktop tactical pre-screening and target-interaction simulator engineered with strict separation between the display-independent simulation rule library (`range_core`) and the hardware-accelerated presentation layer (`shooting_range`).

| Specification Category | Implementation Detail |
| :--- | :--- |
| **Language & Style** | Clean Hybrid C++: zero cryptic STL container templates (`std::vector`, `std::array`, `std::optional`, `std::unique_ptr`, `std::string_view`), zero lambdas, zero `enum class`, zero `try/catch`; built on FOCP fundamentals inside 7 clean OOP classes |
| **Compiler Hygiene** | Builds with **0 warnings / 0 errors** under MSVC `/W4 /permissive-` and GCC/Clang `-Wall -Wextra -Wpedantic`, optional ASan/UBSan (`SR_ENABLE_SANITIZERS`) |
| **Graphics & Windowing** | **raylib 5.5** (auto-fetched via CMake `FetchContent` with SHA-256 verification if not pre-installed, `SUPPORT_FILEFORMAT_MP3=ON`) |
| **Logical Coordinate Space** | `1280 × 720` (16:9) native-resolution vector & sprite rendering scaled dynamically via `Camera2D` with aspect-preserving letterboxing and logical scissor clipping |
| **Rendering Quality** | `FLAG_MSAA_4X_HINT`, `FLAG_VSYNC_HINT`, `FLAG_WINDOW_RESIZABLE`, `FLAG_WINDOW_HIGHDPI` (macOS), **60 FPS** target frame rate |
| **Fullscreen Mode** | Native borderless fullscreen (`FLAG_WINDOW_UNDECORATED` matched to current monitor bounds) with prior window position/size/maximized restoration (`F` on Main Menu, `F11`, or `Alt+Enter`) |
| **Typography** | Bundled **Barlow Semi Condensed** (Regular & SemiBold, SIL OFL 1.1) rasterized at `96px` base size with 96 glyphs (ASCII `32–126` + `©` `U+00A9`), GPU mipmaps, and `TEXTURE_FILTER_TRILINEAR` |
| **Menu Video Playback** | Hardware/OS-native 1080p MP4 background decoding via **Windows Media Foundation** (`IMFSourceReader`, 32-bit word pointer-arithmetic BGRA→RGBA conversion into a heap RGBA buffer, seamless looping, zero external DLLs); automatic fallback to animated tactical slate grid on Linux/macOS |
| **Asset Discovery Order** | Relative resolution with zero hardcoded paths: 1) `<exe_dir>/assets/<path>`, 2) `./assets/<path>`, 3) `<exe_dir>/../assets/<path>` |
| **Command-Line Interface** | `shooting_range [--music <path/to/track.mp3>] [--no-audio] [--help \| -h]` |
| **CMake Targets** | `range_core` (static rule library), `shooting_range` (desktop app), `range_assets` (asset sync target), `range_tests` (CTest suite — 48/48 assertions passing) |
| **Graceful Degradation** | Fully playable even if external textures, fonts, video, or audio devices are missing (falls back to raylib shapes, procedural gun silhouettes, 5-ring paper targets, procedural instructor avatar, and silent mode) |

---

### 1.2 Clean Hybrid C++ & FOCP Syllabus Coverage

Every core mechanic maps directly to the **FOCP (Weeks 1–16, Lectures 1–45)** curriculum while using only **4 foundational OOP concepts** (`class`, `public`/`private` encapsulation, constructors/destructors, and `const` getters):

| Programming Concept | Where It Is Implemented in the Game |
| :--- | :--- |
| **1D Arrays & Indexing** *(Lectures 25–26)* | `kGuns[6]`, `kTermsTitles[5]`, `kTermsText[5]`, `targets_[32]`, `termsChecked_[5]`, `scores_[5]`, `particles_[240]`, `shells_[32]`, `popups_[28]`, `slots_[SND_COUNT]`, `characters[64]` |
| **2D Arrays & Matrix Algebra** *(Lectures 31–32)* | `BuildRotationMatrix2D(angleDeg, float matrix[2][2])` & `MultiplyMatrix2x2Vec()` rotate clipboard paper coordinates, stamps, and gun parts; `kVaultGrid[2][3]` lays out the 2×3 Armory card grid using nested loops |
| **Searching & Sorting Arrays** *(Lecture 27)* | **Linear Search**: `FindFreeTargetSlot()` finds empty target slots & nearest target on misses; **Selection Sort**: `RunHistory::GetSortedScoresDescending()` sorts run history scores descending |
| **Recursion** *(Lectures 28–30)* | `FormatPositiveGroupedRecursive()` formats scores with commas (`1,250`); `AllTermsCheckedRecursive()` validates the 5 safety terms; `FindHitTargetRecursive()` scans targets front-to-back (`31 → 0`) |
| **Pointers & Pointer Arithmetic** *(Lectures 37–38, 40)* | `for (Target* target = targets_; target < targets_ + kMaxTargets; ++target)` updates active targets via `->`; `srcPtr += 4; dstPtr += 4;` advances BGRA/RGBA pixel pointers in `VideoBgImpl` |
| **Dynamic Heap Memory (`new[]` / `delete[]`)** *(Lecture 39)* | `Session::shots_` grows dynamically on the Heap via `AppendShot()` (`new ShotRecord[newCap]` + copy + `delete[]`) and frees in `~Session()`; `AudioEngine` synthesizes waveforms in heap `float*`/`short*` arrays; `VideoBackground` manages `VideoBgImpl*` and heap `unsigned char* rgba` |
| **Standard Enums & Structs** *(Lectures 36, 41–42)* | Plain `enum` (`GameState`, `DrillMode`, `FireMode`, `SoundId`, `InstructorMood`) and plain `struct` (`Gun`, `Target`, `ShotRecord`, `TriggerOutcome`, `UpdateEvents`, `DrillConfig`, `Particle`, `ShellCasing`, `FloatingPopup`) |
| **Text Processing & File Handling** *(Lectures 33–35, 43–45)* | Safe `<cstdlib>`/`<cctype>`/`<cstring>` parsing (`strtol`, `strtof`, `isspace`, `strlen`, `strcmp`) and `<fstream>` `ofstream`/`ifstream` persistence in `RunHistory::SaveToFile()` / `LoadFromFile()` |
| **Clean Basic OOP** *(7 Classes)* | `Session`, `RunHistory`, `AudioEngine`, `VfxManager`, `InstructorCoach`, `VideoBackground`, `App` — encapsulating private state and releasing resources cleanly in destructors |

---

### 1.3 Arsenal Specifications (6 Weapons)

Defined in the global read-only 1D array `sr::kGuns[6]` (`src/range_model.cpp`), each weapon features unique handling, scoring risk/reward, custom artwork (`assets/guns/*.png`), barrel-aligned muzzle coordinates (`kMuzzleRelY[6]`), and bespoke synthesized acoustics (`src/audio.cpp`):

| # | Weapon Name | Role Tag | Fire Mode | Score Mult | Range | Mag Cap | Accuracy | Fire Rate | Pellets | Reload (s) | Recoil / Shot | Recoil Recov (/s) | Shake (px) | Fire Interval (s) |
| :-: | :--- | :--- | :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: |
| **1** | **P9 Sidearm** | `BALANCED` | `FIRE_SEMI_AUTO` | `1.0×` | 55% | 15 | 85% | 65% | 1 | `1.15s` | `0.14` | `0.95` | `2.2` | `0.192s` |
| **2** | **SMG-9** | `HIGH ROF` | `FIRE_AUTOMATIC` | `1.0×` | 40% | 32 | 72% | 90% | 1 | `1.40s` | `0.16` | `0.85` | `2.6` | `0.139s` |
| **3** | **AR-7 Carbine** | `VERSATILE` | `FIRE_AUTOMATIC` | `1.1×` | 80% | 30 | 78% | 85% | 1 | `1.55s` | `0.22` | `0.80` | `3.4` | `0.147s` |
| **4** | **SG-12 Scatter** | `SCATTER x5` | `FIRE_SEMI_AUTO` | `1.1×` | 35% | 8 | 25% | 25% | **5** | `1.70s` | `0.34` | `0.75` | `6.2` | `0.500s` |
| **5** | **MK-2 DMR** | `MARKSMAN 2x` | `FIRE_SEMI_AUTO` | `2.0×` | 95% | 10 | 92% | 35% | 1 | `1.50s` | `0.20` | `0.90` | `4.4` | `0.357s` |
| **6** | **JF-40 Revolver** | `MAGNUM 2.5x` | `FIRE_SEMI_AUTO` | `2.5×` | 75% | 6 | 88% | 28% | 1 | `1.65s` | `0.30` | `0.82` | `6.8` | `0.446s` |

*Ballistic Formulas:*
- **Fire Cooldown**: $\text{fireCooldown} = \frac{1}{\text{fireRate} \times 8.0}$ seconds.
- **Dynamic Spread**: $\text{Spread}_{\text{px}} = (1 - \text{accuracy}) \times 45.0 + \text{recoilBloom} \times 22.0$, where `recoilBloom` climbs by `+recoilPerShot` (clamped to `[0, 1]`) and decays linearly at `recoilRecovery` per second.
- **SG-12 Scatter**: Projects 5 pellets into `TriggerOutcome::pellets[kMaxPelletsPerShot]` (`kMaxPelletsPerShot = 8`), each resolved independently for impacts, headshots, and points.

---

### 1.4 Drill Mode Specifications (4 Modes)

Configured via `sr::GetDrillConfig(DrillMode)` (`src/range_model.cpp`):

| Drill Mode (`enum DrillMode`) | UI Short Label | Duration | Pass Score | Target Radius | Target Lifetime | Spawn Interval | Bonus Chance | Bonus Speed Scale | Special Mechanics |
| :--- | :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :--- |
| **`DRILL_EVALUATION`** | `EVALUATION (60s)` | `60.0s` | **500 pts** | `46 – 62 px` | `4.5s` | `0.70 – 1.30s` | `20%` | `1.00×` | Official qualification baseline; requires Terms & Name sign-in |
| **`DRILL_RAPID`** | `RAPID (60s)` | `60.0s` | **250 pts** | `44 – 58 px` | `4.5s` | `0.45 – 0.85s` | `25%` | `1.15×` | High-tempo target cycling with faster bonus targets |
| **`DRILL_PRECISION`** | `PRECISION (90s)` | `90.0s` | **400 pts** | `34 – 48 px` | `3.9s` | `0.58 – 1.05s` | `30%` | `1.28×` | Compact targets (34px bonus radius) and shorter dwell window |
| **`DRILL_FREE_PRACTICE`** | `FREE PRACTICE` | Untimed | `500 pts` *(ref)* | `46 – 62 px` | `4.5s` | `0.65 – 1.20s` | `22%` | `1.00×` | Direct Armory access; live `1–6` weapon switching; `Enter` finishes drill |

---

### 1.5 Scoring, Hitbox Geometry, Streak & Rank Rules

#### Active Firing Lane & Boundary Discipline
- **Firing Area**: `0 ≤ x < 1280` and `58 < y < 680` (clicks on the 58px Top HUD Bar or 40px Bottom Footer Bar are ignored).
- **Target Spawn Lane**: `x ∈ [36 + pad, 1244 - pad]`, `y ∈ [110 + pad, 574 - pad]`, up to `32` concurrent target slots (`targets_[32]`) with 24 nested-loop anti-overlap placement retries (`separation = r1 + r2 + 24px`).

#### Dual-Zone Hitbox & Recursive Priority Scan
`FindHitTargetRecursive()` scans active unhit targets recursively from index **`31` down to `0`** so the topmost rendered target always absorbs overlapping impacts first:
1. **Elliptical Headshot Zone** (evaluated first):
   - Center: $(x_h, y_h) = (x_t,\; y_t - 1.52 \cdot R)$
   - Semi-axes: $r_x = 0.27 \cdot R$, $r_y = 0.35 \cdot R$
   - Hit test: $\left(\frac{x - x_h}{r_x}\right)^2 + \left(\frac{y - y_h}{r_y}\right)^2 \le 1.0$
   - Awards **Ring Score = `5`** (counts as both Bullseye and Headshot) and activates **`×2` Headshot Multiplier**.
2. **Concentric 5-Ring Torso Zone**:
   - Euclidean distance: $d = \sqrt{(x - x_t)^2 + (y - y_t)^2}$
   - Ring Score $r \in \{5, 4, 3, 2, 1\}$ where $d \le R \cdot \frac{6 - r}{5}$ (`5` = red bullseye ≤ 20% radius; `1` = outer ring ≤ 100% radius; `0` = miss).

#### Point Calculation Formula
$$\text{Points} = \left\lfloor \text{RingScore} \times M_{\text{bonus}} \times M_{\text{headshot}} \times M_{\text{weapon}} + 0.5 \right\rfloor$$
where $M_{\text{bonus}} \in \{1, 3\}$, $M_{\text{headshot}} \in \{1, 2\}$, and $M_{\text{weapon}} \in [1.0, 2.5]$.
- *Maxima*: P9 bullseye = `5 pts`; P9 headshot = `10 pts`; JF-40 Bonus bullseye = `38 pts`; **JF-40 Bonus Headshot = `75 pts`**.

#### Moving Gold Bonus Target Physics
- Spawn radius: `40 px` (`34 px` in Precision Gauntlet), shrinking continuously at `-4.0 px/s` down to `22.0 px`.
- Steering: Velocity magnitude `170–285 px/s × bonusSpeedScale`, randomly re-steered every `0.18–0.42s`, reflecting off lane walls.

#### Streaks, Timers & Fair-Play Edge Rules
- **Hit Display**: Hit targets freeze for `0.8s` showing the bullet hole and green/gold brackets before despawning.
- **Streak Bonus**: Every `5` consecutive hits (`currentStreak_ % 5 == 0`) awards **`+5` bonus points**, plays `SND_STREAK_UP`, and spawns a gold banner popup. Any miss resets `currentStreak_ = 0`.
- **Deadline-First Rule**: When `dt >= timeLeft_` on a timed drill, the session terminates immediately (`timeLeft_ = 0.0`, `finished_ = true`) before processing target expirations. Active targets remaining at `0.0s` are **not** expired, and expired targets are **not** counted as misses.
- **Best Shot Index**: Stored as a sentinel integer `bestShotIndex_` (`-1` when none), picking highest `points` and breaking ties by lowest `reactionTime`.

#### Scaled Rank Classification
| Rank | Scaling Factor | Standard Eval (`500`) | Rapid Drill (`250`) | Precision Gauntlet (`400`) |
| :--- | :-: | :-: | :-: | :-: |
| **Expert** | `1.20×` | `≥ 600 pts` | `≥ 300 pts` | `≥ 480 pts` |
| **Sharpshooter** | `0.80×` | `≥ 400 pts` | `≥ 200 pts` | `≥ 320 pts` |
| **Marksman** | `0.40×` | `≥ 200 pts` | `≥ 100 pts` | `≥ 160 pts` |
| **Recruit** | `< 0.40×` | `< 200 pts` | `< 100 pts` | `< 160 pts` |

---

### 1.6 Instructor ANEEQ Live Range Officer AI

`sr::InstructorCoach` (`include/instructor.hpp`, `src/instructor.cpp`) provides state-aware live tactical coaching across every phase:

- **Visual Presence**: Framed Main Menu hero portrait (`assets/instructor_aneeq.png`) with animated green "INSTRUCTOR ON DUTY" pulse LED; circular live avatar (`assets/instructor_avatar.png` with procedural fallback `UiInstructorAvatar`) + mood-colored accent border + animated 3-bar radio equalizer on all briefing/coaching banners.
- **5 Mood States (`enum InstructorMood`)**: `MOOD_NEUTRAL` (blue), `MOOD_ENCOURAGING` (gold), `MOOD_EXCITED` (green), `MOOD_ALERT` (orange), `MOOD_PROUD` (green).
- **Typewriter & Priority Engine**: Reveals live dialogue at `78 chars/s` with radio cue ticks; respects `holdTimer_` unless overridden by `force = true` events (5-hit streak, pass threshold cleared, 15s/5s warnings, dry-fire, 3/6 consecutive misses).
- **Stage-Specific Intelligence**:
  - **Terms & Name**: Counts remaining unchecked acknowledgments and prompts for trainee name.
  - **Gun Vault**: Updates live on weapon hover/selection with handling tips, drill parameters, and ammo mode.
  - **Live Shooting Range**: Reacts to drill start, first hit, rotating bullseye lines (4 variants), rotating headshot lines (3 variants), moving bonus target spawns (11s cooldown) & bonus hits, 5-hit streaks, low ammo (9s cooldown), reloads, dry-fires, Free Practice weapon switches, 3-miss recoil coaching, 6-miss reticle discipline alerts, halfway accuracy checks, pass celebration, and 15s/5s warnings.
  - **Evaluation Clipboard Debrief**: Generates a personalized signed note based on `ShotsFired`, `IsPassed`, `DetermineRank`, `Accuracy`, and `BestStreak`.

---

### 1.7 High-Fidelity Streaming Audio, Procedural SFX, VFX & Persistence

#### High-Fidelity Streaming Audio Engine (`sr::AudioEngine`)
- **Dual Streaming MP3 Soundtracks (`48 kHz` Stereo)**:
  - `assets/menu_theme.mp3`: Seamless looping soundtrack across Main Menu, How to Play, Terms, and Gun Vault.
  - `assets/gta6_theme.mp3` (or `--music <path>`): Looping results soundtrack on the Evaluation Clipboard.
- **Anti-Stutter High-Headroom Streaming Architecture**:
  - Configures `SetAudioStreamBufferSizeDefault(32768)` (~682 ms per sub-buffer / **1.36 seconds** double-buffer at `48 kHz` — **20× larger** than raylib's default ~33 ms buffer), eliminating underrun crackles during 1080p MP4 decode and 8-second loop seeks.
  - Applies `kStereoUnityGain = 1.45f` to compensate for raylib's center pan-law attenuation (`0.6875`), restoring full studio loudness (`~0.997` unity gain at 100% with zero clipping).
  - Prefills stream buffers immediately inside `StartMenuMusic()`, `StartResultsMusic()`, and on unmute in `ToggleMusicMute()`, and pumps `audio_.UpdateMusic()` **before and after** Main Menu video frame uploads.
- **19 Procedural 16-bit 44.1 kHz Mono PCM Sound Effects** synthesized at startup using dynamic heap buffers (`new float[]`, `new short[]`, `delete[]`) with **4-voice round-robin polyphony** (`aliases[4]`) and Xorshift32 micro pitch jitter:

| Group | Sound IDs (`enum SoundId`) | Synthesis Method |
| :--- | :--- | :--- |
| **6 Weapons** | `SND_GUN_P9`, `SND_GUN_SMG`, `SND_GUN_AR`, `SND_GUN_SHOTGUN`, `SND_GUN_DMR`, `SND_GUN_REVOLVER` | White-noise crack (`e^-95t`) + 1-pole lowpass boom tail + pitch-dropping sine body + metallic resonance + `tanh()` soft clipping |
| **Target Hits** | `SND_HIT_PAPER`, `SND_HIT_BULLSEYE`, `SND_HIT_BONUS`, `SND_MISS_THUD` | Filtered paper snap + thump; Bullseye adds D6/A6 bells (`1174.66 Hz`, `1760 Hz`); Bonus adds staggered A5→E6+A6 triad |
| **Weapon Handling** | `SND_DRY_FIRE`, `SND_RELOAD_START`, `SND_RELOAD_FINISH` | Dual-stage metallic impulse clicks (`920/640 Hz` eject; `1450/2150 Hz` bolt lock) |
| **UI & Session** | `SND_UI_HOVER`, `SND_UI_CLICK`, `SND_COUNTDOWN_TICK`, `SND_STREAK_UP` | Dual-harmonic damped tones; Streak plays ascending D5→A5→D6 arpeggio |
| **Clipboard Foley** | `SND_TYPEWRITER_KEY`, `SND_STAMP_THUD` | Mechanical key click (`1650/2900 Hz` + noise); heavy pitch-dropping bass rubber-stamp thud (`110→32 Hz`) |

#### Fixed-Array Visual Effects (`sr::VfxManager`)
- **Particle Array** (`particles_[240]`): Gravity-driven square/circular paper bursts (9 normal, 16 bullseye, 22 bonus/headshot), miss dust (6 puffs), and upward muzzle smoke (4 puffs), compacted in-place with a single `for` loop.
- **Shell Ejection Array** (`shells_[32]`): Rotating brass casings (red hull for SG-12) ejected under `980 px/s²` gravity with a damped tabletop bounce at `y = 656` (`restitution = 0.42`).
- **Floating Score Popups** (`popups_[28]`): Upward-decelerating score popups (`+10`, `+75`) with tags (`BULLSEYE!`, `BONUS x3`, `HEADSHOT! x2`, `HEADSHOT x3!`, `N HIT STREAK!`).
- **Camera & Reticle Feedback**: Decaying sinusoidal screen shake (clamped to `10 px`), weapon recoil kick & tilt, 3-layer barrel-aligned muzzle flash, dynamic spread crosshair (green when hovering an active hitbox, radial reload progress arc, dashed spread ring when spread > `14 px`), and gold/green `X` hitmarkers.

#### Persistent Save File (`shooting_range_save.cfg`)
Plain-text `key=value` file managed via `<fstream>` (`std::ofstream` / `std::ifstream`) with safe `<cstdlib>` parsing:
```ini
personal_best=1450
total_runs=7
count=5
scores=820,960,1120,1450,1280
player_name=
music_muted=0
sfx_enabled=1
master_volume=1
music_volume=0.65
sfx_volume=1
infinite_ammo=0
```
*(Privacy/multi-user design: `player_name` is intentionally saved blank and ignored on startup so each trainee signs in fresh.)*

---

### 1.8 Input Controls & Accessibility Matrix

| Input | Active Context | Action |
| :--- | :--- | :--- |
| **Left Click / Hold** | Shooting Range | Fire weapon (single pull for Semi-Auto; hold for Automatic) |
| **R / Right Click** | Shooting Range | Initiate tactical reload |
| **1 – 6** | Gun Vault / Free Practice | Browse weapons in Armory / instant live weapon switch in Free Practice |
| **P / Esc** | Shooting Range | Toggle Pause overlay (`Resume`, `Restart`, `SFX Toggle`, `Abort to Menu`) |
| **Enter** | Free Practice / Menus / Terms | Finish Free Practice / activate focused button / proceed when ready |
| **Tab / Arrows / A / D** | Menus / Terms / Armory | Full keyboard focus cycling & weapon card navigation |
| **Space** | Terms / Clipboard | Toggle focused checkbox / skip 4-second clipboard reveal animation |
| **F** | Main Menu | Toggle native-resolution borderless fullscreen |
| **F11 / Alt+Enter** | Global (All Screens) | Toggle native-resolution borderless fullscreen |
| **M** | Global *(except while typing name)* | Mute / unmute background & results music |
| **V** | Global *(except while typing name)* | Enable / disable synthesized sound effects |
| **R / N / Esc** | Evaluation Clipboard *(after reveal)* | Retry same drill / Next Drill (Armory) / Proceed to Ending Screen |

---

### 1.9 Automated Unit Test Specifications (`range_tests`)

The headless CTest executable `range_tests` (`tests/test_range.cpp`, 126 lines) links strictly against `range_core` and passes **48 / 48 assertions (0 failures)** across **6 test groups**:
1. **Ring Scoring & Multiplier Rounding**: Boundary checks at `0.0`, `10.0`, `10.01`, `50.0`, `50.01` (`R=50`); verifies `CalculatePoints` for bonus (`38`), headshot (`10`), and bonus headshot (`75`).
2. **Elliptical Headshot Geometry & Recursive Impact Scan (`1b`)**: Verifies head-marker inclusion (`y - 1.578 × R`), lateral/torso exclusion, `Headshots() == 1`, `TotalPoints() == 10`, and `Shots()[0].isHeadshot`.
3. **Magazine, Auto-Reload & Cooldown Lifecycle**: Fires all 6 rounds of `JF-40 Revolver`, verifies auto-reload trigger at `0`, advances `2.0s`, and verifies full `6`-round refill.
4. **Deadline-First Termination Rule**: Advances `DRILL_RAPID` past `0.01s` remaining with `dt = 0.02s`, verifying `sessionEnded == true`, `IsFinished() == true`, and `TimeLeft() == 0.0f`.
5. **RunHistory, Selection Sort, Recursion & 2×2 Matrix Rotation**: Verifies `GetSortedScoresDescending()` (`1200, 850, 500`), `DetermineRank(...)` across all 4 ranks and scaled drill modes (`Recruit`, `Marksman`, `Sharpshooter`, `Expert`), recursive `AllTermsChecked()`, and 90° 2×2 rotation matrix accuracy (`(10, 0) → (0, 10)`).
6. **Portable File Save/Load Roundtrip**: Writes `test_save_roundtrip.cfg` via `SaveToFile()`, reloads into a fresh `RunHistory` via `LoadFromFile()`, asserts every persisted field, and removes the temp file cleanly on Windows/Linux/macOS.

---

## 2. Project Layout & Architectural Design

### 2.1 Repository Directory Layout

```text
c:\ArmsSim\shooting-range-cpp\
├── CMakeLists.txt                       # CMake 3.16+ build config (range_core, shooting_range, range_tests)
├── README.md                            # Quickstart guide, features, build & controls overview
├── PROJECT_DOCUMENTATION.md             # Complete technical specification, layout, flow sheet & evolution
├── THIRD_PARTY_NOTICES.md               # raylib 5.5 (zlib/libpng), Barlow (SIL OFL), audio & project credits
├── .gitignore                           # Excludes build*/, out/, .vs/, and runtime save files
│
├── include/                             # Clean Hybrid C++ headers (613 LOC total)
│   ├── range_model.hpp                  # Constants, enums, structs, 2x2 matrix, Session & RunHistory (204 LOC)
│   ├── app.hpp                          # TextureId enum, Input, App controller & layout rects (164 LOC)
│   ├── audio.hpp                        # SoundId enum (19 SFX), SoundSlot, AudioEngine class (68 LOC)
│   ├── vfx.hpp                          # Particle/Popup/Shell structs & fixed-array VfxManager (68 LOC)
│   ├── instructor.hpp                   # InstructorMood enum & InstructorCoach AI class (43 LOC)
│   ├── ui.hpp                           # Color palette (sr::colors) & reusable UI primitives (39 LOC)
│   └── video_bg.hpp                     # Raw-pointer VideoBackground wrapper for MP4 playback (27 LOC)
│
├── src/                                 # Clean Hybrid C++ implementations (3,036 LOC total)
│   ├── range_model.cpp                  # kGuns, 2x2 matrix, recursion, heap shots, Selection Sort, File I/O (586 LOC)
│   ├── app.cpp                          # Array-driven texture loader, input, fullscreen, audio-first FSM (510 LOC)
│   ├── screens.cpp                      # 6 screen renderers, 2D Armory grid, Settings & Pause overlays (478 LOC)
│   ├── clipboard.cpp                    # Wooden desk, 2x2 matrix paper rotation, shot replay, stamps, 3D coins (316 LOC)
│   ├── audio.cpp                        # Data-driven Heap PCM SFX (19), 32768-frame MP3 streams & unity gain (306 LOC)
│   ├── ui.cpp                           # Typography, recursive commas, cover-crop helper, crosshair, coach (221 LOC)
│   ├── instructor.cpp                   # Table-driven coaching dialogue, triggers & debrief generator (211 LOC)
│   ├── video_bg.cpp                     # Windows Media Foundation decoder + pointer-arithmetic RGBA swizzle (192 LOC)
│   ├── vfx.cpp                          # Fixed-array particles, bouncing shells, popups & screen shake (154 LOC)
│   └── main.cpp                         # CLI parser, raylib window init, viewport scaling & 60 FPS loop (62 LOC)
│
├── tests/                               # Automated display-independent unit tests (126 LOC)
│   └── test_range.cpp                   # 6-group test suite (48 assertions, 0 failures)
│
└── assets/                              # Runtime visual, typographic, video & audio media
    ├── README.md                        # Asset discovery & optional music instructions
    ├── menu_bg.mp4                      # Seamless 8-second ping-pong 1080p Main Menu background loop (3.15 MB)
    ├── menu_theme.mp3                   # Main Menu & Armory background soundtrack (1.84 MB, 48 kHz Stereo)
    ├── gta6_theme.mp3                   # Evaluation Clipboard results soundtrack (3.60 MB, 48 kHz Stereo)
    ├── instructor_aneeq.png             # High-res framed Main Menu Instructor ANEEQ hero portrait
    ├── instructor_avatar.png            # Circular Instructor ANEEQ live HUD/banner avatar
    ├── club_logo.png                    # Aneeq's Shooting Club circular emblem & clipboard seal
    ├── aneeq_logo.png                   # Secondary personal brand emblem on Main Menu
    ├── unit_badge.png                   # Evaluation Clipboard 3D spinning unit medallion
    ├── force_badge.png                  # Evaluation Clipboard 3D spinning force medallion
    ├── gun_vault_bg.png                 # Tactical Armory backdrop for Gun Vault screen
    ├── target_sprite.png                # Tactical silhouette target with torso rings & head zone
    ├── settings_icon.png                # Spinning gear icon for Settings button & modal header
    ├── stamp_passed.png                 # Rubber stamp graphic for PASSED evaluation
    ├── stamp_try_again.png              # Rubber stamp graphic for TRY AGAIN evaluation
    ├── fonts/
    │   ├── BarlowSemiCondensed-Regular.ttf
    │   ├── BarlowSemiCondensed-SemiBold.ttf
    │   └── OFL.txt                      # SIL Open Font License 1.1
    └── guns/                            # 6 custom firearm sprites
        ├── p9_sidearm.png
        ├── smg9.png
        ├── ar7_carbine.png
        ├── sg12_scatter.png
        ├── mk2_dmr.png
        └── jf40_revolver.png
```

---

### 2.2 Subsystem Dependency Architecture

```mermaid
flowchart TB
    Main["src/main.cpp (Entrypoint, CLI, Window, 60 FPS Loop)"]
    App["sr::App (src/app.cpp - 7-State FSM, Assets, Input, Audio-First Loop)"]

    subgraph CoreLib["range_core (Display-Independent Static Library)"]
        Model["sr::Session & sr::RunHistory (1D Arrays, Heap Shots, Recursion, 2x2 Matrix, Selection Sort, File I/O)"]
    end

    subgraph Presentation["Presentation, Media & Feedback Layer"]
        Screens["Screen Renderers (src/screens.cpp - 2D Armory Grid & Tactical Range)"]
        Clipboard["Evaluation Clipboard (src/clipboard.cpp - 2x2 Matrix Paper & 3D Coins)"]
        UI["UI Kit & Crosshair (src/ui.cpp - Recursive Commas & Gun Sprites)"]
        Audio["sr::AudioEngine (src/audio.cpp - Heap PCM SFX & 32768-Frame MP3 Streams)"]
        Coach["sr::InstructorCoach (src/instructor.cpp - Live Coaching AI)"]
        VFX["sr::VfxManager (src/vfx.cpp - Fixed-Array Particles & Shells)"]
        Video["sr::VideoBackground (src/video_bg.cpp - Win32 MF + Pointer Swizzle)"]
    end

    subgraph External["External & OS Libraries"]
        Raylib["raylib 5.5 (OpenGL / miniaudio / Input)"]
        WinMF["Windows Media Foundation (mfplat, mfreadwrite)"]
        SaveFile["shooting_range_save.cfg"]
    end

    Tests["range_tests (tests/test_range.cpp - 48/48 CTest Assertions)"]

    Main --> App
    App --> Model
    App --> Screens
    App --> Clipboard
    App --> Audio
    App --> Coach
    App --> VFX
    App --> Video

    Screens --> UI
    Clipboard --> UI
    Clipboard --> Coach
    UI --> Raylib
    Audio --> Raylib
    Video --> WinMF
    Coach --> Model
    Model --> SaveFile
    Tests --> Model
```

---

### 2.3 Source Module Responsibility Matrix

| File | LOC | Primary Symbols | Architectural Responsibility |
| :--- | :-: | :--- | :--- |
| `include/range_model.hpp` / `src/range_model.cpp` | 204 / 586 | `Session`, `RunHistory`, `Gun`, `Target`, `ShotRecord`, `BuildRotationMatrix2D`, `FindHitTargetRecursive`, `AllTermsCheckedRecursive` | Deterministic simulation core: 1D `targets_[32]` with pointer-arithmetic updates, dynamic Heap `ShotRecord* shots_` (`new[]`/`delete[]`), recursive hit search & terms validation, 2×2 rotation matrices, Linear Search, Selection Sort, scaled ranks, and `<fstream>` persistence |
| `include/app.hpp` / `src/app.cpp` | 164 / 510 | `App`, `Input`, `TextureId` | Top-level controller: enum-indexed `textures_[17]` loader/unloader, viewport-mapped input polling into fixed `characters[64]`, borderless fullscreen preservation, Settings modal sliders/toggles, 7-state FSM, and audio-first frame loop |
| `src/screens.cpp` | 478 | `DrawMainMenu`, `DrawHowToPlay`, `DrawTermsAndName`, `DrawGunVault`, `DrawShootingRange`, `DrawEndingScreen` | Renders 6 screens, 2D Armory weapon grid (`kVaultGrid[2][3]`) with nested loops, Settings & Pause overlays, spotlight-lit range bay, silhouette targets, first-person weapon kick/muzzle flash, and HUD |
| `src/clipboard.cpp` | 316 | `DrawEndClipboard`, `DrawTargetSheet`, `DrawScorecard`, `DrawSpinningMedallion` | Wooden desk, spring-animated clipboard, 2×2 matrix-rotated paper coordinates, normalized shot-hole replay, RMS dashed grouping circle & mean-impact arrow, typewriter scorecard, 5-run sparkline, rubber stamps, and 3D spinning medallions |
| `include/ui.hpp` / `src/ui.cpp` | 39 / 221 | `sr::colors`, `UiPanel`, `UiButton`, `UiDrawTextureCover`, `UiCrosshair`, `UiGunSprite`, `UiInstructorBanner`, `FormatGroupedNumber` | Reusable UI toolkit: word-wrapped typography, recursive comma formatter, shared aspect-cover texture renderer, 2×2 matrix barrel-tip transform, dynamic spread/reload crosshair, and coach banner |
| `include/audio.hpp` / `src/audio.cpp` | 68 / 306 | `AudioEngine`, `SoundId`, `SoundSlot` | Data-driven synthesis of 19 16-bit 44.1 kHz PCM SFX via heap `new[]`/`delete[]`, 4-voice polyphony with pitch jitter, and high-buffer (`32768`-frame) unity-gain (`1.45×`) dual MP3 streaming |
| `include/instructor.hpp` / `src/instructor.cpp` | 43 / 211 | `InstructorCoach`, `InstructorMood` | Table-driven live range officer AI: typewriter dialogue, priority hold timers, mood badges, reactive firing-line callouts, and personalized clipboard debrief notes |
| `include/video_bg.hpp` / `src/video_bg.cpp` | 27 / 192 | `VideoBackground`, `VideoBgImpl` | Raw-pointer (`new`/`delete`) wrapper over Windows Media Foundation (`IMFSourceReader`), heap RGBA buffer (`new unsigned char[]`/`delete[]`), and fast 32-bit pointer-arithmetic BGRA→RGBA conversion |
| `include/vfx.hpp` / `src/vfx.cpp` | 68 / 154 | `VfxManager`, `Particle`, `FloatingPopup`, `ShellCasing` | Fixed-size 1D arrays (`240` particles, `32` bouncing shells, `28` floating popups) with in-place array compaction, hitmarkers, weapon kick, and camera shake |
| `src/main.cpp` | 62 | `main`, `ComputeViewport` | Parses CLI flags, configures 4× MSAA/VSync resizable raylib window, hides OS cursor, runs 60 FPS `PollInput → Update → Draw` loop, and shuts down cleanly |
| `tests/test_range.cpp` | 126 | `main`, `CHECK` | 6-group headless unit test suite verifying scoring, headshots, reload, deadline-first rule, Selection Sort, recursion, 2×2 matrix math, and portable file save/load (48/48 passing) |

---

### 2.4 Visual Screen Layouts & UI Palette (1280×720 Canvas)

#### Tactical Color System (`sr::colors` in `include/ui.hpp`)

| Constant | RGB / Hex | Role |
| :--- | :--- | :--- |
| `kBg` | `#0C1015` `(12, 16, 21)` | Deep tactical slate backdrop |
| `kPanel` / `kPanelHi` | `#222931` / `#2D3640` | Card surfaces and hover/selected elevations |
| `kInset` | `#14191F` `(20, 25, 31)` | Top HUD bar, footer bar, stat troughs, disabled states |
| `kGold` | `#F4C238` `(244, 194, 56)` | Primary accent, titles, BONUS x3, headshots, streaks |
| `kGreen` | `#74E094` `(116, 224, 148)` | Confirmed hits, on-target reticle, personal bests, healthy ammo |
| `kOrange` | `#F5883E` `(245, 136, 62)` | Miss markers, low-time warning (`≤15s`), low ammo, Alert mood |
| `kBlue` | `#88B2EE` `(136, 178, 238)` | Fire rate bars, SFX slider, Neutral instructor mood |
| `kPaper` / `kInk` / `kPencil` | `#F5F0E1` / `#2E2D28` / `#AC372E` | Clipboard paper sheets, scorecard ink, Best Shot & instructor red pencil |

#### Screen 1 — Main Menu (`1280×720`, over looping `menu_bg.mp4` + readability scrim)
```text
+------------------------------------------------------------------------------+
|  === FOCP END SEMESTER PROJECT     [Club Logo] [Aneeq Logo]         [GEAR]   |
|  VIRTUAL FIREARM PRE-SCREENING                      +----------------------+ |
|  SHOOTING RANGE                                     | (*) INSTRUCTOR ON    | |
|  SIMULATOR GAME                                     |     DUTY             | |
|                                                     |                      | |
|  +----------------------------------------+         |   INSTRUCTOR ANEEQ   | |
|  | [GOLD]  Start Evaluation               |         |    Hero Portrait     | |
|  +----------------------------------------+         |  (instructor_aneeq)  | |
|  |         How to Play?                   |         |                      | |
|  +----------------------------------------+         |  === INSTRUCTOR ANEEQ| |
|  |         Free Practice                  |         |  RANGE OFFICER       | |
|  +----------------------------------------+         |  "Ready to qualify?" | |
|  | Quit (I cannot handle a weapon :) ...) |         +----------------------+ |
|  +----------------------------------------+                                  |
|  Personal Best: X,XXX pts (N completed runs)                                 |
|  F / F11: Fullscreen | Open Settings (top-right) for audio & display         |
|------------------------------------------------------------------------------|
|       © Copyright Reserved By Respective Owner Muhammad Aneeq Khan.          |
+------------------------------------------------------------------------------+
  * Clicking [GEAR] opens centered 620x528 GAME SETTINGS modal:
    3 sliders (Master / Music / SFX with [-] [track] [+]), 2x2 toggles
    (Music, SFX, Fullscreen/Windowed, Infinite/Tactical Ammo), Reset & Save.
```

#### Screen 2 — Terms & Conditions + Trainee Sign-In (`1280×720`)
```text
+------------------------------------------------------------------------------+
|  EVALUATION TERMS & CONDITIONS        +------------------------------------+ |
|  Read and accept each acknowledgment. | [AVATAR] INSTRUCTOR ANEEQ          | |
|                                       | Dynamic checklist / name guidance  | |
|  [x] 1. Prototype & Non-Certification +------------------------------------+ |
|  [x] 2. Abstract Simulation Scope                                            |
|  [x] 3. Boundary & Lane Discipline                                           |
|  [x] 4. Session Timer Compliance                                             |
|  [x] 5. Provisional Scoring Threshold                                        |
|  5 of 5 acknowledgments accepted                       [ SELECT ALL / DESEL ]|
|  +---------------------------------------+  +------------------------------+ |
|  | Enter Trainee Name:           12 / 24 |  |     PROCEED TO ARMORY >>     | |
|  | Muhammad Aneeq|                       |  +------------------------------+ |
|  +---------------------------------------+     [MUSIC: ON (M)] [SFX: ON (V)] |
|------------------------------------------------------------------------------|
|   Tab: focus  |  Space: check  |  Enter: proceed when ready  |  Esc: back    |
+------------------------------------------------------------------------------+
```

#### Screen 3 — Gun Vault / Armory (`1280×720`, 2D Grid `kVaultGrid[2][3]` over `gun_vault_bg.png`)
```text
+------------------------------------------------------------------------------+
| [EVALUATION] [RAPID] [PRECISION] [FREE PRAC]  [MUSIC] [SFX] [TACTICAL RELOAD]|
| +----------------------+ +----------------------+ +------------------------+ |
| |       SELECTED       | | HIGH ROF             | | VERSATILE              | |
| |      P9 Sidearm      | |        SMG-9         | |      AR-7 Carbine      | |
| | Score/Cap/Acc/ROF    | | Score/Cap/Acc/ROF    | | Score/Cap/Acc/ROF      | |
| |        [Gun Sprite]  | |        [Gun Sprite]  | |        [Gun Sprite]    | |
| +----------------------+ +----------------------+ +------------------------+ |
| | SCATTER x5           | | MARKSMAN 2x          | | MAGNUM 2.5x            | |
| |    SG-12 Scatter     | |       MK-2 DMR       | |     JF-40 Revolver     | |
| | Score/Cap/Acc/ROF    | | Score/Cap/Acc/ROF    | | Score/Cap/Acc/ROF      | |
| |        [Gun Sprite]  | |        [Gun Sprite]  | |        [Gun Sprite]    | |
| +----------------------+ +----------------------+ +------------------------+ |
| +--------------------------------------------------------------------------+ |
| | [AVATAR] INSTRUCTOR ANEEQ  ARMORY GUIDE | Live weapon & drill tip        | |
| +--------------------------------------------------------------------------+ |
| Arrows/A/D or 1-6: browse | Enter or double-click card: start | Esc: back    |
+------------------------------------------------------------------------------+
```

#### Screen 4 — Live Shooting Range (`1280×720`)
```text
+------------------------------------------------------------------------------+
| TIME LEFT | HITS | MISSES | POINTS  | ACCURACY | WEAPON / MAG & RELOAD | STRK|
|==============================================================================|
|   \   /        \   /        \   /        \   /     (Overhead Pulley Rail &   |
|    \ /          \ /          \ /          \ /       4 Spotlight Cones)       |
|         |                 |                                                  |
|      [HEAD]           BONUS x3                                               |
|      ( 5 )             [HEAD]    <-- Moving/Shrinking Gold Silhouette Target |
|     [=====]            ( 5 )         with Elliptical Headshot + 5 Torso Rings|
|      Timer            [=====]        & Lifetime Progress Bar                 |
|                                               * Orange miss rings            |
|                         (+) Dynamic Crosshair * Brass shells & hit particles |
|==============================================================================|
| [AVATAR] INSTRUCTOR ANEEQ  LIVE COACH | Live callouts  | [First-Person Gun]  |
|------------------------------------------------------------------------------|
|  LMB: Fire | Hold: Auto | R/RMB: Reload | (1-6/Enter in Free) | P/Esc: Pause |
+------------------------------------------------------------------------------+
```

#### Screen 5 — Instructor Aneeq's Evaluation Clipboard (`1280×720`)
```text
+------------------------------------------------------------------------------+
| [3D Coin]         ( Instructor Aneeq's Evaluation Clipboard )                |
|  Club    +=========================== [CLIP] ===========================+    |
|  Logo    | +-------------------------+   +----------------------------+ |    |
|          | | QUALIFICATION TARGET    |   | INSTRUCTOR ANEEQ'S         | |    |
| [3D Coin]| |   [Silhouette Replay]   |   | CLIPBOARD        [ RANK ]  | |    |
|  Unit    | |   * Bullet Holes        |   | TRAINEE: Name   [ PATCH  ] | |    |
|  Badge   | |   o Dashed Group Circle |   | Weapon / Drill Mode        | |    |
|          | |   -> Mean Impact Vector |   | Shots fired .......    XX  | |    |
| [3D Coin]| |   O Best Shot Callout   |   | Hits / Bullseyes .. XX/XX  | |    |
|  Force   | |                         |   | Accuracy / Streak / Score  | |    |
|  Badge   | | BEST SHOT: +XX pts      |   | INSTRUCTOR ANEEQ'S NOTE:   | |    |
|          | |                [SEAL]   |   | [LAST 5 RUNS]   [ PASSED / | |    |
|          | +-------------------------+   | [Sparkline  ]   [TRY AGAIN]| |    |
|          |                               +----------------------------+ |    |
|          +==============================================================+    |
|             [ Retry (R) ] [ Next Drill (N) ] [ Menu (Esc) ] [ Mute (M) ]     |
+------------------------------------------------------------------------------+
```

---

## 3. Complete Flow Sheet Diagrams

### 3.1 Master End-to-End Game Flow Sheet

```mermaid
flowchart TD
    Start(["Program Launch (main.cpp)"]) --> ParseCLI["Parse CLI Args (--music, --no-audio, --help)"]
    ParseCLI --> InitWin["Init raylib Window (1280x720, 4x MSAA, VSync, 60 FPS, HideCursor)"]
    InitWin --> InitApp["App::Init: Load Fonts, 17 PNG Textures, menu_bg.mp4, shooting_range_save.cfg"]
    InitApp --> InitAudio["AudioEngine::Init: Set 32768-Frame Buffer, Synthesize 19 Heap PCM SFX, Load Unity-Gain MP3s"]
    InitAudio --> StartMenuMusic["Start & Prefill menu_theme.mp3 -> Enter STATE_MAIN_MENU"]

    StartMenuMusic --> MainMenu{"MAIN MENU (Audio-First Loop + 1080p MP4 + Hero Portrait)"}

    MainMenu -->|"Click Settings Gear"| SettingsModal["Settings Modal (Master/Music/SFX Sliders, 2x2 Toggles, Reset)"]
    SettingsModal -->|"Esc / Save & Close / Outside Click"| SavePrefs["RunHistory::SaveToFile (ofstream)"] --> MainMenu

    MainMenu -->|"Press F / F11 / Alt+Enter"| ToggleFS["Toggle Borderless Fullscreen"] --> MainMenu
    MainMenu -->|"How to Play?"| HowToPlay["STATE_HOW_TO_PLAY (Rules, Silhouette & Bonus Guide)"]
    HowToPlay -->|"Back / Esc / Enter"| MainMenu

    MainMenu -->|"Start Evaluation"| TermsGate["STATE_TERMS_AND_NAME (5 Checkboxes + Select All + Trainee Name)"]
    TermsGate -->|"Esc"| MainMenu
    TermsGate -->|"AllTermsCheckedRecursive AND HasPlayerName + Proceed/Enter"| GunVault

    MainMenu -->|"Free Practice"| SetFree["Select DRILL_FREE_PRACTICE"] --> GunVault

    GunVault["STATE_GUN_VAULT (4 Drill Pills, 2x3 kVaultGrid Weapons, Infinite Ammo Toggle)"]
    GunVault -->|"Esc"| MainMenu
    GunVault -->|"Double-Click Card OR Press Enter"| StartSess["App::StartSession (Allocate Heap shots_[256], Reset VFX & Coach, Stop Menu Music)"]

    StartSess --> RangeLoop{"STATE_SHOOTING_RANGE Active Frame Loop"}

    RangeLoop -->|"Press P or Esc"| PauseMenu{"PAUSE OVERLAY"}
    PauseMenu -->|"Resume / P / Esc"| RangeLoop
    PauseMenu -->|"Restart Drill"| StartSess
    PauseMenu -->|"Toggle SFX"| PauseMenu
    PauseMenu -->|"Abort to Main Menu"| AbortSess["Session::Abort (delete[] shots_) + Vfx::Clear"] --> StartMenuMusic

    RangeLoop -->|"Free Practice: Keys 1-6"| LiveSwitch["Session::SwitchWeapon + Coach Callout"] --> RangeLoop
    RangeLoop -->|"Press R or Right-Click"| ManualReload["Session::StartReload + SND_RELOAD_START"] --> RangeLoop
    RangeLoop -->|"Free Practice: Press Enter"| FinishFree["Session::FinishPractice"] --> CheckFinished

    RangeLoop -->|"Normal Frame Tick"| UpdateSim["Session::Update(dt): Deadline Check, Pointer-Arithmetic Target Loop, Bonus Steering, Linear-Search Spawner"]
    UpdateSim --> CheckFinished{"Session::IsFinished?"}

    CheckFinished -->|"No"| CheckTrigger["Session::Trigger: Spread Pellets -> FindHitTargetRecursive -> AppendShot (Heap)"]
    CheckTrigger --> Feedback["Audio SFX + Fixed-Array VFX (Particles, Shells, Popups, Shake) + InstructorCoach::Update"]
    Feedback --> RenderRange["Render Firing Lane, Targets, Weapon, HUD & Crosshair"] --> RangeLoop

    CheckFinished -->|"Yes"| CompleteSess["App::CompleteSession: History.Append, SaveToFile, Start & Prefill gta6_theme.mp3"]
    CompleteSess --> Clipboard["STATE_END_CLIPBOARD (4.0s Reveal, 2x2 Matrix Paper, Space/Click Skip)"]

    Clipboard -->|"Retry (R)"| StartSess
    Clipboard -->|"Next Drill (N)"| StopRes1["Stop Results Music"] --> StartMenuMusic1["Start Menu Music"] --> GunVault
    Clipboard -->|"Menu (Esc)"| StopRes2["Stop Results Music"] --> EndingScreen["STATE_ENDING_SCREEN (Credits & Disclaimer)"]

    EndingScreen -->|"Return to Main Menu / Enter"| StartMenuMusic
    EndingScreen -->|"Quit Button"| Shutdown
    MainMenu -->|"Quit Button"| Shutdown

    Shutdown["App::Shutdown: SaveToFile, Free Heap Buffers/Textures/Fonts/Video/Audio, CloseWindow"] --> EndNode(["Exit Program (return 0)"])
```

---

### 3.2 Shot Trigger, Spread, Recursive Hit Detection & Heap Logging Pipeline

```mermaid
flowchart TD
    Entry(["Session::Trigger(gun, x, y, pressed, held)"]) --> ModeGate{"FIRE_AUTOMATIC: held? FIRE_SEMI_AUTO: pressed?"}
    ModeGate -->|"No"| NoOp(["Return empty TriggerOutcome"])
    ModeGate -->|"Yes"| GuardCheck{"!finished AND cooldown <= 0 AND IsInsideFiringArea(x, y)?"}
    GuardCheck -->|"No"| NoOp
    GuardCheck -->|"Yes"| ReloadCheck{"IsReloading?"}

    ReloadCheck -->|"Yes"| DryReload["If pressed: dryFired = true"] --> RetOut(["Return TriggerOutcome"])
    ReloadCheck -->|"No"| AmmoCheck{"!infiniteAmmo AND ammoInMag <= 0?"}

    AmmoCheck -->|"Yes"| EmptyClick["dryFired = true; reloadStarted = StartReload(gun)"] --> RetOut
    AmmoCheck -->|"No"| FireInit["fired = true; cooldown = 1/(fireRate*8); if !infiniteAmmo: ammo--"]

    FireInit --> CalcSpread["spread = (1 - accuracy)*45 + recoilBloom*22"]
    CalcSpread --> PelletLoop{"For pellet p = 0 .. pelletsPerShot - 1"}

    PelletLoop -->|"Next Pellet"| Jitter["impactX = x + Rand(-spread, +spread); impactY = y + Rand(-spread, +spread)"]
    Jitter --> RecScan["FindHitTargetRecursive(targets_, 31, impactX, impactY)"]

    RecScan --> HeadTest{"IsInsideHeadshotZone(target, impactX, impactY)?"}
    HeadTest -->|"Yes"| SetHead["isHeadshot = true; ringScore = 5"] --> ScoreHit
    HeadTest -->|"No"| TorsoTest{"hypot(dx, dy) <= target.radius?"}
    TorsoTest -->|"Yes"| SetRing["ringScore = CalculateRingScore(dist, radius)"] --> ScoreHit
    TorsoTest -->|"No"| BaseCase{"index > 0?"}
    BaseCase -->|"Yes"| RecNext["Recurse with index - 1"] --> RecScan
    BaseCase -->|"No"| RecordMiss["misses++; streak = 0; relX/relY to nearest active target"] --> HeapLog

    ScoreHit["points = floor(ringScore * bonusMult * headshotMult * gun.scoreMultiplier + 0.5)"]
    ScoreHit --> UpdateHitStats["Mark target hit (0.8s); hits++; bullseyes/headshots/bonusHits++; streak++; update bestShotIndex_"]
    UpdateHitStats --> StreakCheck{"currentStreak % 5 == 0?"}
    StreakCheck -->|"Yes"| AddStreak["totalPoints += 5; outcome.streakMilestone = true"] --> HeapLog
    StreakCheck -->|"No"| HeapLog["shotsFired++; AppendShot (if full: new[] 2x capacity, copy, delete[] old)"]

    HeapLog --> PelletLoop
    PelletLoop -->|"All Pellets Done"| ApplyRecoil["recoilBloom = min(1.0, recoilBloom + gun.recoilPerShot)"]
    ApplyRecoil --> AutoReload{"!infiniteAmmo AND ammoInMag == 0?"}
    AutoReload -->|"Yes"| TriggerReload["outcome.reloadStarted = StartReload(gun)"] --> RetOut
    AutoReload -->|"No"| RetOut
```

---

### 3.3 Application State Machine (`GameState`)

```mermaid
stateDiagram-v2
    [*] --> STATE_MAIN_MENU : App::Init()

    STATE_MAIN_MENU --> STATE_HOW_TO_PLAY : Click "How to Play?"
    STATE_HOW_TO_PLAY --> STATE_MAIN_MENU : Back / Esc / Enter

    STATE_MAIN_MENU --> STATE_TERMS_AND_NAME : Click "Start Evaluation"
    STATE_TERMS_AND_NAME --> STATE_MAIN_MENU : Esc
    STATE_TERMS_AND_NAME --> STATE_GUN_VAULT : AllTermsCheckedRecursive + Valid Name + Proceed/Enter

    STATE_MAIN_MENU --> STATE_GUN_VAULT : Click "Free Practice"
    STATE_GUN_VAULT --> STATE_MAIN_MENU : Esc
    STATE_GUN_VAULT --> STATE_SHOOTING_RANGE : Double-Click Card / Enter

    STATE_SHOOTING_RANGE --> STATE_MAIN_MENU : Pause -> Abort to Main Menu
    STATE_SHOOTING_RANGE --> STATE_SHOOTING_RANGE : Pause -> Restart Drill
    STATE_SHOOTING_RANGE --> STATE_END_CLIPBOARD : Timer == 0.0s / Free Practice Enter

    STATE_END_CLIPBOARD --> STATE_SHOOTING_RANGE : Retry (R)
    STATE_END_CLIPBOARD --> STATE_GUN_VAULT : Next Drill (N)
    STATE_END_CLIPBOARD --> STATE_ENDING_SCREEN : Menu (Esc)

    STATE_ENDING_SCREEN --> STATE_MAIN_MENU : Return to Main Menu / Enter
    STATE_ENDING_SCREEN --> [*] : Quit
    STATE_MAIN_MENU --> [*] : Quit
```

---

### 3.4 Evaluation Clipboard Staged Reveal Sequence

```mermaid
flowchart LR
    T0["0.0s - 0.5s: Wooden Clipboard slides up with EaseOutBack"] --> T1["0.5s - 3.2s: Normalized Shot Holes punch onto Silhouette Target"]
    T1 --> T2["2.0s - 3.2s: Scorecard Metrics typewrite with SND_TYPEWRITER_KEY"]
    T2 --> T3["2.8s+: RMS Dashed Group Circle & Mean Impact Vector drawn"]
    T3 --> T4["3.2s+: Best Shot Callout & Instructor Aneeq Debrief Note"]
    T4 --> T5["3.6s - 3.85s: PASSED / TRY AGAIN Stamp slams down + SND_STAMP_THUD + Shake"]
    T5 --> T6["4.0s+: Paper Action Tabs fade in (Retry / Next / Menu / Mute)"]
```
*(Pressing `Space` or clicking anywhere before `4.0s` immediately skips straight to `4.0s`.)*

---

## 4. Complete Project Pseudocode

### 4.1 Application Entrypoint & Main Game Loop

```text
FUNCTION ComputeViewport(winW, winH):
    safeH        <- winH IF winH > 1 ELSE 1.0
    targetAspect <- 1280.0 / 720.0
    winAspect    <- winW / safeH
    IF winAspect > targetAspect THEN
        h <- winH
        w <- h * targetAspect
        RETURN Rectangle((winW - w) / 2, 0, w, h)      // Pillarbox left/right
    ELSE
        w <- winW
        h <- w / targetAspect
        RETURN Rectangle(0, (winH - h) / 2, w, h)      // Letterbox top/bottom
    END IF
END FUNCTION

PROGRAM Main(argc, argv):
    noAudio   <- FALSE
    musicPath <- ""
    FOR i FROM 1 TO argc - 1:
        IF argv[i] == "--no-audio" THEN noAudio <- TRUE
        ELSE IF argv[i] == "--music" AND i + 1 < argc THEN musicPath <- argv[++i]
        ELSE IF argv[i] == "--help" OR argv[i] == "-h" THEN
            PRINT usage string
            RETURN 0
        END IF
    END FOR

    ConfigureWindowFlags(MSAA_4X | RESIZABLE | VSYNC | HIGHDPI_IF_MACOS)
    InitWindow(1280, 720, "Virtual Firearm Pre-Screening & Shooting Range Simulator (C++20)")
    IF NOT IsWindowReady() THEN RETURN 1

    SetExitKey(KEY_NULL)
    SetTargetFPS(60)
    HideCursor()

    app <- App()
    app.Init(noAudio, musicPath)

    WHILE NOT WindowShouldClose() AND NOT app.ShouldExit():
        viewport <- ComputeViewport(GetScreenWidth(), GetScreenHeight())
        input    <- app.PollInput(viewport)

        IF input.toggleFullscreen THEN app.ToggleFullscreenMode()
        app.Update(input, GetFrameTime())

        BeginDrawing()
            ClearBackground(BLACK)
            app.Draw(viewport)
        EndDrawing()
    END WHILE

    app.Shutdown()
    ShowCursor()
    CloseWindow()
    RETURN 0
END PROGRAM
```

---

### 4.2 Asset Discovery, Initialization & Borderless Fullscreen

```text
FUNCTION App.FindAsset(relativePath, OUT outPath) -> BOOLEAN:
    appDir <- GetApplicationDirectory()
    candidates[3] <- [
        appDir + "assets/" + relativePath,
        "assets/" + relativePath,
        appDir + "../assets/" + relativePath
    ]
    FOR i FROM 0 TO 2:
        IF FileExists(candidates[i]) THEN
            outPath <- candidates[i]
            RETURN TRUE
        END IF
    END FOR
    outPath <- ""
    RETURN FALSE
END FUNCTION

PROCEDURE App.Init(noAudio, musicOverride):
    Shutdown()
    state      <- STATE_MAIN_MENU
    playerName <- ""                 // Always blank on startup
    termsFocus <- kTermsFocusName
    nextSeed   <- CurrentUnixTimestamp()

    // 1. Load 96px trilinear-mipmapped Barlow Semi Condensed fonts (ASCII 32-126 + ©)
    font <- LoadUiFont("fonts/BarlowSemiCondensed-Regular.ttf")
    bold <- LoadUiFont("fonts/BarlowSemiCondensed-SemiBold.ttf")

    // 2. Load 17 PNG textures (portrait, avatar, logos, badges, stamps, gear, armory bg, target, 6 guns)
    LoadTrilinearTexture("instructor_aneeq.png", instructorTex)
    ...
    FOR i FROM 0 TO 5:
        LoadTrilinearTexture(kGunAssetPaths[i], gunTextures[i])
    END FOR

    // 3. Open Main Menu MP4 video background (Windows Media Foundation -> Heap RGBA buffer)
    IF FindAsset("menu_bg.mp4", videoPath) AND menuVideo.Open(videoPath) THEN
        menuVideoTex <- CreateBilinearTextureFromRgba(menuVideo.FrameRgba())
    END IF

    // 4. Load Persistent History & Preferences via ifstream (ignoring saved player_name)
    history.LoadFromFile("shooting_range_save.cfg", ignoredName,
                         savedMuted, savedSfx, &savedMasterVol, &savedMusicVol,
                         &savedSfxVol, &savedInfiniteAmmo)
    infiniteAmmoPref <- savedInfiniteAmmo

    // 5. Initialize AudioEngine (32768-frame streaming buffer + 19 Heap PCM SFX + Unity Gain MP3s)
    audio.Init(noAudio, musicPath, menuMusicPath, savedMuted, savedSfx)
    audio.SetMasterVolumeLevel(savedMasterVol)
    audio.SetMusicVolumeLevel(savedMusicVol)
    audio.SetSfxVolumeLevel(savedSfxVol)
    audio.StartMenuMusic()           // Starts & immediately prefills stream buffer
    initialized <- TRUE
END PROCEDURE
```

---

### 4.3 State Machine Routing, Audio-First Video Update, Settings, Terms & Armory

```text
PROCEDURE App.Update(input, dt):
    elapsed <- elapsed + MAX(0, dt)
    mouse   <- input.mouse
    typingName <- (state == STATE_TERMS_AND_NAME AND termsFocus == kTermsFocusName)
    IF input.toggleSfx AND NOT typingName THEN
        audio.ToggleSfx()
        SaveProgress()
    END IF

    SWITCH state:
        CASE STATE_MAIN_MENU:       UpdateMainMenu(input)
        CASE STATE_HOW_TO_PLAY:
            IF input.mute THEN audio.ToggleMusicMute(); SaveProgress()
            IF input.escape OR input.enter OR Clicked(BackBtn) THEN ChangeState(STATE_MAIN_MENU)
        CASE STATE_TERMS_AND_NAME:  UpdateTerms(input)
        CASE STATE_GUN_VAULT:       UpdateVault(input)
        CASE STATE_SHOOTING_RANGE:  UpdateRange(input, dt)
        CASE STATE_END_CLIPBOARD:   UpdateClipboard(input, dt)
        CASE STATE_ENDING_SCREEN:
            IF Clicked(ReturnBtn) OR input.enter THEN ChangeState(STATE_MAIN_MENU)
            ELSE IF Clicked(QuitBtn) THEN exitProgram <- TRUE
    END SWITCH

    // Audio-first pumping guarantees Main Menu 1080p MP4 decode never starves music playback
    IF UsesMenuMusic(state) OR state == STATE_END_CLIPBOARD THEN
        audio.UpdateMusic()
    END IF
    IF state == STATE_MAIN_MENU AND hasMenuVideoTex THEN
        IF menuVideo.Update(dt) AND menuVideo.FrameRgba() != NULL THEN
            UpdateTexture(menuVideoTex, menuVideo.FrameRgba())
            audio.UpdateMusic()
        END IF
    END IF
END PROCEDURE

PROCEDURE DrawGunVault(app):
    // 2D Array + Nested Loops (Lectures 13 & 31) mapping 2 rows x 3 columns of weapon cards
    kVaultGrid[2][3] <- { {0, 1, 2}, {3, 4, 5} }
    FOR row FROM 0 TO 1:
        FOR col FROM 0 TO 2:
            gunIndex <- kVaultGrid[row][col]
            Draw weapon card, stat bars, and UiGunSprite for kGuns[gunIndex]
        END FOR
    END FOR
    Draw InstructorCoach::ArmoryGuidance banner
END PROCEDURE
```

---

### 4.4 Core Range Simulation Tick & Pointer-Arithmetic Target Loop (`Session::Update`)

```text
FUNCTION FindFreeTargetSlot(targets[32]) -> INTEGER:
    // Linear Search (Lecture 27)
    FOR i FROM 0 TO 31:
        IF NOT targets[i].active THEN RETURN i
    END FOR
    RETURN -1
END FUNCTION

FUNCTION Session.Update(dt, gun) -> UpdateEvents:
    events <- { FALSE, FALSE, -1 }
    IF finished OR NOT IsFinite(dt) OR dt <= 0 THEN RETURN events

    // 1. Deadline-First Rule
    IF NOT isFreePractice AND dt >= timeLeft THEN
        elapsed  <- elapsed + timeLeft
        timeLeft <- 0.0
        finished <- TRUE
        events.sessionEnded <- TRUE
        RETURN events
    END IF

    // 2. Advance Clocks & Final-10s Countdown Tick Notification
    prevWholeSec <- CEIL(timeLeft)
    elapsed      <- elapsed + dt
    IF NOT isFreePractice THEN
        timeLeft     <- timeLeft - dt
        currWholeSec <- CEIL(timeLeft)
        IF currWholeSec < prevWholeSec AND currWholeSec IN [1..10] THEN
            events.countdownTickSecond <- currWholeSec
        END IF
    END IF

    // 3. Decay Fire Cooldown, Recoil Bloom & Reload Timer
    fireCooldown <- MAX(0.0, fireCooldown - dt)
    recoilBloom  <- MAX(0.0, recoilBloom - gun.recoilRecovery * dt)

    IF isReloading THEN
        reloadTimer <- reloadTimer - dt
        IF reloadTimer <= 0.0 THEN
            isReloading <- FALSE
            ammoInMag   <- magCapacity
            events.reloadCompleted <- TRUE
        END IF
    END IF

    // 4. Pointer-Arithmetic traversal over targets_[32] (Lectures 38 & 40)
    FOR Target* target <- targets_; target < targets_ + 32; ++target:
        IF NOT target->active THEN CONTINUE
        target->spawnProgress <- MIN(1.0, target->spawnProgress + dt / 0.16)

        IF target->isHit THEN
            target->hitDisplayTimer <- MAX(0.0, target->hitDisplayTimer - dt)
            IF target->hitDisplayTimer <= 1e-6 THEN target->active <- FALSE
            CONTINUE
        END IF

        target->timeRemaining <- target->timeRemaining - dt
        IF target->timeRemaining <= 0.0 THEN
            target->active <- FALSE
            expiredTargets <- expiredTargets + 1
            CONTINUE
        END IF

        IF target->isBonus THEN
            target->steeringTimer <- target->steeringTimer - dt
            IF target->steeringTimer <= 0.0 THEN SteerBonus(*target)

            target->x      <- target->x + target->vx * dt
            target->y      <- target->y + target->vy * dt
            target->radius <- MAX(22.0, target->radius - 4.0 * dt)

            pad <- target->radius + 12.0
            IF target->x < kLaneLeft + pad OR target->x > kLaneRight - pad THEN target->vx <- -target->vx
            IF target->y < kLaneTop + pad + 14 OR target->y > kLaneBottom - pad THEN target->vy <- -target->vy
            target->x <- ClampFloat(target->x, kLaneLeft + pad, kLaneRight - pad)
            target->y <- ClampFloat(target->y, kLaneTop + pad + 14, kLaneBottom - pad)
        END IF
    END FOR

    // 5. Target Spawner (nested loop with 24 non-overlapping retries)
    cfg <- GetDrillConfig(mode)
    spawnTimer <- spawnTimer - dt
    IF spawnTimer <= 0.0 THEN
        SpawnTarget()
        spawnTimer <- RandomBetween(cfg.spawnMin, cfg.spawnMax)
    END IF

    RETURN events
END FUNCTION
```

---

### 4.5 Trigger Execution, Recursive Hit Search & Dynamic Heap Shot Log

```text
// Recursion (Lectures 28-30): front-to-back target hit scan
FUNCTION FindHitTargetRecursive(targets[32], index, x, y, OUT isHeadshot, OUT ringScore) -> INTEGER:
    IF index < 0 THEN RETURN -1                                // Base case: no target hit
    t <- targets[index]
    IF t.active AND NOT t.isHit THEN
        IF IsInsideHeadshotZone(t, x, y) THEN
            isHeadshot <- TRUE; ringScore <- 5; RETURN index
        END IF
        dist <- HYPOT(x - t.x, y - t.y)
        IF dist <= t.radius THEN
            isHeadshot <- FALSE
            ringScore  <- CalculateRingScore(dist, t.radius)
            RETURN index
        END IF
    END IF
    RETURN FindHitTargetRecursive(targets, index - 1, x, y, isHeadshot, ringScore)
END FUNCTION

// Dynamic Heap Array Growth with new[] / delete[] (Lectures 39-40)
PROCEDURE Session.AppendShot(record):
    IF shotCount >= shotCapacity THEN
        newCapacity <- 256 IF shotCapacity == 0 ELSE shotCapacity * 2
        newBuffer   <- NEW ShotRecord[newCapacity]
        FOR i FROM 0 TO shotCount - 1:
            newBuffer[i] <- shots[i]
        END FOR
        DELETE[] shots
        shots        <- newBuffer
        shotCapacity <- newCapacity
    END IF
    shots[shotCount] <- record
    shotCount <- shotCount + 1
END PROCEDURE

FUNCTION Session.Trigger(gun, x, y, pressed, held) -> TriggerOutcome:
    outcome   <- TriggerOutcome()
    wantsFire <- held IF gun.IsAutomatic() ELSE pressed

    IF finished OR fireCooldown > 0 OR NOT wantsFire OR NOT IsInsideFiringArea(x, y) THEN RETURN outcome
    IF isReloading THEN
        IF pressed THEN outcome.dryFired <- TRUE
        RETURN outcome
    END IF
    IF NOT infiniteAmmo AND ammoInMag <= 0 THEN
        outcome.dryFired      <- TRUE
        outcome.reloadStarted <- StartReload(gun)
        RETURN outcome
    END IF

    outcome.fired <- TRUE
    fireCooldown  <- 1.0 / (gun.fireRate * 8.0)
    IF NOT infiniteAmmo THEN ammoInMag <- ammoInMag - 1

    spread <- (1.0 - gun.accuracy) * 45.0 + recoilBloom * 22.0
    FOR p FROM 0 TO ClampInt(gun.pelletsPerShot, 1, 8) - 1:
        impactX <- x + RandomBetween(-spread, spread)
        impactY <- y + RandomBetween(-spread, spread)
        outcome.pellets[outcome.pelletCount] <- ResolveImpact(gun, impactX, impactY, &outcome)
        outcome.pelletCount <- outcome.pelletCount + 1
    END FOR

    recoilBloom <- MIN(1.0, recoilBloom + gun.recoilPerShot)
    IF NOT infiniteAmmo AND ammoInMag == 0 THEN outcome.reloadStarted <- StartReload(gun)
    RETURN outcome
END FUNCTION
```

---

### 4.6 2×2 Rotation Matrix Algebra & Recursive Number Formatting

```text
// 2D Array & Matrix Algebra (Lectures 31-32)
PROCEDURE BuildRotationMatrix2D(angleDeg, OUT matrix[2][2]):
    rad <- angleDeg * (PI / 180.0)
    matrix[0][0] <-  COS(rad);    matrix[0][1] <- -SIN(rad)
    matrix[1][0] <-  SIN(rad);    matrix[1][1] <-  COS(rad)
END PROCEDURE

PROCEDURE MultiplyMatrix2x2Vec(matrix[2][2], x, y, OUT outX, OUT outY):
    outX <- matrix[0][0] * x + matrix[0][1] * y
    outY <- matrix[1][0] * x + matrix[1][1] * y
END PROCEDURE

// Recursion (Lectures 28-30): formats 1250 -> "1,250"
FUNCTION FormatPositiveGroupedRecursive(value) -> STRING:
    IF value < 1000 THEN RETURN ToString(value)                // Base case
    group <- ToString(value MOD 1000)
    WHILE Length(group) < 3: group <- "0" + group
    RETURN FormatPositiveGroupedRecursive(value / 1000) + "," + group
END FUNCTION

// Recursion (Lectures 28-30): verifies all 5 Terms & Conditions checkboxes
FUNCTION AllTermsCheckedRecursive(checked[5], index) -> BOOLEAN:
    IF index >= 5 THEN RETURN TRUE                             // Base case
    IF NOT checked[index] THEN RETURN FALSE
    RETURN AllTermsCheckedRecursive(checked, index + 1)
END FUNCTION
```

---

### 4.7 Procedural Heap PCM Audio Synthesizer & High-Buffer Streaming Mixer

```text
PROCEDURE AudioEngine.Init(noAudio, musicPath, menuMusicPath, startMuted, sfxEnabled):
    IF NOT noAudio THEN InitAudioDevice()
    IF audioReady THEN
        SetMasterVolume(masterVolume)
        SetAudioStreamBufferSizeDefault(32768)                 // ~682 ms/half at 48 kHz
        SynthesizeAll()                                        // 19 SFX via new[] / delete[]
    END IF
    Load menu_theme.mp3   with volume = musicVolume * 1.45     // Unity stereo gain
    Load gta6_theme.mp3   with volume = musicVolume * 1.45
END PROCEDURE

FUNCTION MakeGunshotPcm(duration, bodyFreq, decay, lpAlpha, punchMix, metalFreq, seed, OUT count) -> short*:
    count <- INT(duration * 44100)
    buf   <- NEW float[count]                                  // Heap waveform buffer
    lp    <- 0.0
    FOR i FROM 0 TO count - 1:
        t         <- i / 44100.0
        noise     <- NextNoiseSigned(seed)
        lp        <- lp + lpAlpha * (noise - lp)
        pitchDrop <- bodyFreq * EXP(-t * 18.0) + 38.0
        body      <- SIN(2*PI * pitchDrop * t) * EXP(-t * decay * 1.45)
        metal     <- SIN(2*PI * metalFreq * t) * EXP(-t * 42.0) * 0.16 IF metalFreq > 0 ELSE 0
        raw       <- noise*EXP(-t*95)*0.85 + lp*EXP(-t*decay)*0.85 + body*punchMix + metal
        buf[i]    <- TANH(raw * 1.75) * 0.92
    END FOR
    pcm <- FloatToPcmHeap(buf, count)                          // NEW short[count]
    DELETE[] buf
    RETURN pcm                                                 // Caller frees with DELETE[] pcm
END FUNCTION

PROCEDURE AudioEngine.StartMenuMusic():
    PlayMusicStream(menuMusic)
    IF musicMuted THEN PauseMusicStream(menuMusic)
    ELSE UpdateMusicStream(menuMusic)                          // Immediate prefill
END PROCEDURE
```

---

### 4.8 Instructor ANEEQ Reactive Coaching Engine

```text
PROCEDURE InstructorCoach.Say(message, mood, minHoldSeconds, force):
    IF NOT force AND holdTimer > 0.0 THEN RETURN
    this.message    <- message
    this.mood       <- mood
    holdTimer       <- minHoldSeconds
    typingProgress  <- 0.0
    speakGlowTimer  <- 2.2
    pendingCueSound <- TRUE
END PROCEDURE

PROCEDURE InstructorCoach.Update(dt, session, gun, traineeName):
    Decay holdTimer, speakGlowTimer, bonusCooldown, lowAmmoCooldown by dt
    Advance typingProgress toward 1.0 at 78 characters/second

    // Count live moving bonus targets in targets_[32]
    activeBonuses <- 0
    FOR i FROM 0 TO 31:
        IF targets[i].active AND NOT targets[i].isHit AND targets[i].isBonus THEN
            activeBonuses <- activeBonuses + 1
        END IF
    END FOR
    IF activeBonuses > prevActiveBonuses AND bonusCooldown <= 0 THEN
        Say("Heads up! Gold BONUS x3 target moving...", MOOD_ALERT, 2.8, FALSE)
        bonusCooldown <- 11.0
    END IF
    prevActiveBonuses <- activeBonuses

    // Timed drill milestones: qualification passed -> 5s -> 15s -> halfway accuracy
    // Low ammo reminder (9s cooldown) when ammo <= (1 if mag <= 8 else 2)
END PROCEDURE
```

---

### 4.9 Fixed-Array Visual Effects & Shell Ejection Physics (`VfxManager`)

```text
PROCEDURE VfxManager.Update(dt):
    Decay shakePixels, hitmarkerTimer, weaponKick, muzzleFlash by dt

    // In-place array compaction (Lectures 12, 26 — zero std::vector/lambdas)
    writeParticles <- 0
    FOR i FROM 0 TO particleCount - 1:
        particles[i].life <- particles[i].life - dt
        IF particles[i].life <= 0 THEN CONTINUE
        Integrate gravity, velocity, position, and rotation
        IF writeParticles != i THEN particles[writeParticles] <- particles[i]
        writeParticles <- writeParticles + 1
    END FOR
    particleCount <- writeParticles

    Compact popups[0..popupCount-1] with upward velocity damping
    Compact shells[0..shellCount-1] under 980 px/s^2 gravity + bench bounce at y = 656 (restitution 0.42)
END PROCEDURE
```

---

### 4.10 Windows Media Foundation MP4 Decoder with Pointer-Arithmetic Swizzling

```text
PROCEDURE VideoBgImpl.CopyRgb32ToRgba(scanline0, pitch):
    totalBytes <- width * 4 * height
    IF rgbaCapacity < totalBytes THEN
        DELETE[] rgba                                          // Heap buffer resize
        rgba         <- NEW unsigned char[totalBytes]
        rgbaCapacity <- totalBytes
    END IF

    // 32-bit word BGRA -> RGBA swizzle via Pointer Arithmetic (Lecture 38)
    FOR y FROM 0 TO height - 1:
        srcPtr <- scanline0 + y * pitch
        dstPtr <- rgba + y * (width * 4)
        FOR x FROM 0 TO width - 1:
            px  <- ReadUint32(srcPtr)
            out <- (px & 0x0000FF00) | ((px & 0x00FF0000) >> 16) | ((px & 0x000000FF) << 16) | 0xFF000000
            WriteUint32(dstPtr, out)
            srcPtr <- srcPtr + 4
            dstPtr <- dstPtr + 4
        END FOR
    END FOR
END PROCEDURE
```

---

### 4.11 Evaluation Clipboard Staged Reveal & Statistical Shot Grouping

```text
PROCEDURE DrawTargetSheetGrouping(shots, shownCount, useSilhouette):
    mean <- (0, 0)
    FOR i FROM 0 TO shownCount - 1:
        pt   <- ShotOnPaper(shots[i], useSilhouette)
        mean <- mean + pt / shownCount
    END FOR

    sqDistSum <- 0
    FOR i FROM 0 TO shownCount - 1:
        pt        <- ShotOnPaper(shots[i], useSilhouette)
        sqDistSum <- sqDistSum + (pt.x - mean.x)^2 + (pt.y - mean.y)^2
    END FOR
    rmsRadius <- ClampInsidePaper(MAX(12.0, SQRT(sqDistSum / shownCount) * 2.0))

    // All paper points transformed using BuildRotationMatrix2D + MultiplyMatrix2x2Vec
    DrawDashedCircle(PaperPoint(paper, mean), rmsRadius)
    DrawArrow(PaperPoint(paper, bullseyeCenter), PaperPoint(paper, mean))
    IF clipboardElapsed >= 3.2 AND bestShotIndex >= 0 THEN
        Highlight shots[bestShotIndex] with red pencil ring & callout
    END IF
END PROCEDURE
```

---

### 4.12 Run History Selection Sort & `<fstream>` File Handling

```text
// Selection Sort (Lecture 27: Searching & Sorting Arrays)
FUNCTION RunHistory.GetSortedScoresDescending(OUT outScores[5]) -> INTEGER:
    FOR i FROM 0 TO count - 1: outScores[i] <- scores[i]
    FOR i FROM 0 TO count - 2:
        maxIdx <- i
        FOR j FROM i + 1 TO count - 1:
            IF outScores[j] > outScores[maxIdx] THEN maxIdx <- j
        END FOR
        IF maxIdx != i THEN Swap(outScores[i], outScores[maxIdx])
    END FOR
    RETURN count
END FUNCTION

// File Handling (Lectures 43-45): ofstream / ifstream without exceptions
FUNCTION RunHistory.SaveToFile(path, ...) -> BOOLEAN:
    out <- OpenOfstream(path, truncate)
    IF NOT out.is_open() THEN RETURN FALSE
    Write personal_best, total_runs, count, comma-separated scores[0..count-1],
          player_name (empty), music_muted, sfx_enabled, master/music/sfx volumes, infinite_ammo
    RETURN out.good()
END FUNCTION

FUNCTION RunHistory.LoadFromFile(path, ...) -> BOOLEAN:
    in <- OpenIfstream(path)
    IF NOT in.is_open() THEN RETURN FALSE
    WHILE getline(in, line):
        Split at '=' into key and val
        Parse integers/floats safely via strtol / strtof (ParseIntSafe / ParseFloatSafe)
        Update personal_best, total_runs, scores[], audio & gameplay preferences
    END WHILE
    RETURN TRUE
END FUNCTION
```

---

## 5. Evolution & Development History of the Game

*(Reconstructed from Git commits `7686d8e..9adbc0f`, current Clean Hybrid working-tree upgrades, repository notices, and project session logs.)*

### 5.1 High-Level Evolution Roadmap

```mermaid
flowchart LR
    P0["Phase 0: C99 Prototype (Procedural Shapes)"] --> P1["Phase 1: C++20 Overhaul (7686d8e - 5,249 LOC, 19 SFX, 6 Guns, Coach, MP4)"]
    P1 --> P2["Phase 2: Media Polish (d6c7849..741eeec - Soundtracks & 8s MP4 Loop)"]
    P2 --> P3["Phase 3: IDE & Armory (f836445 - VS Build & Gun Vault Backdrop)"]
    P3 --> P4["Phase 4: Identity & Stamps (f8059d2..18617d8 - Branding, Avatar, 3D Coins)"]
    P4 --> P5["Phase 5: Silhouettes & UX (9adbc0f - target_sprite, 2x Headshots, Select All, F-Key)"]
    P5 --> P6["Phase 6: High-Fidelity Audio Fix (32768-Frame Buffer, Unity Gain, Audio-First Loop)"]
    P6 --> P7["Phase 7: Compact Clean Hybrid FOCP Edition (3,775 LOC, 48/48 Tests)"]
```

---

### 5.2 Chronological Development Log (Git + Session Progress)

| Phase | Date / Time (PKT) | Source / Commit | Key Additions & Architectural Progress |
| :-: | :--- | :--- | :--- |
| **Phase 0** | Pre-Dec 8, 2026 | Prototype Baseline | Original **C99 prototype** implementing the 5-ring abstract shooting range concept, supplied layout specification, procedural raylib shapes (zero external assets required), and project credit to **Muhammad Aneeq Khan**. |
| **Phase 1** | Dec 8–9, 2026 *(Dec 9, 00:10)* | Sessions *"Game Development Feature Companion"* & *"Code Line Count Calculation"* → Commit `7686d8e` | **Complete C++20 Enhanced Edition Rewrite** (`37 files`, `5,249` C++ LOC): Modular classes (`Session`, `RunHistory`, `AudioEngine`, `InstructorCoach`, `VfxManager`, `VideoBackground`, `App`), **19 procedural 16-bit PCM SFX**, **4 drill modes**, tactical reload & recoil bloom, **6 custom gun PNG models**, **Instructor ANEEQ** hero portrait & live coach, **Settings modal**, native Windows Media Foundation MP4 player, 96px trilinear Barlow fonts, `shooting_range_save.cfg`, and `range_tests`. |
| **Phase 2** | Dec 9, 2026 `00:18 – 01:19` | Commits `d6c7849`, `f976a20`, `b93372e`, `741eeec` | Bundled `gta6_theme.mp3` (`3.60 MB`), rewrote `README.md`, upgraded `menu_theme.mp3` (`401 KB → 1.84 MB`, `48 kHz` Stereo), and replaced `menu_bg.mp4` (`1.16 MB → 3.15 MB`) with a seamless **8-second ping-pong 1080p loop**. |
| **Phase 3** | Dec 9, 2026 `10:03 – 17:52` | Sessions *"Run Build From Visual Studio"* & *"Understanding C++ HPP Files"* → Commit `f836445` | Visual Studio native CMake integration and added tactical armory backdrop (`assets/gun_vault_bg.png`) to the Gun Vault screen with atmospheric scrims and translucent cards. |
| **Phase 4** | Dec 9, 2026 `20:41 – 00:36` | Session *"UI Text Updates and Changes"* → Commits `f8059d2` & `18617d8` | Updated Main Menu branding (`FOCP END SEMESTER PROJECT`, `SHOOTING RANGE SIMULATOR GAME`, `© Copyright Reserved By Respective Owner Muhammad Aneeq Khan.`, NUSTIAN credit in `README.md`), added dual top emblems (`club_logo.png` + `aneeq_logo.png`), circular `instructor_avatar.png`, textured `stamp_passed.png` & `stamp_try_again.png`, and **3D vertical-spinning metallic medallions** (`club_logo.png`, `unit_badge.png`, `force_badge.png`) on the Evaluation Clipboard. |
| **Phase 5** | Dec 10, 2026 `11:05 – 15:53` | Sessions *"Fixing Game Bugs And Persistence"*, *"Select All Terms Feature"*, *"Shooting Range Simulator Game Documentation"* → Commit `9adbc0f` | Added `F` fullscreen hotkey on Main Menu, fixed trainee username persistence bug (fresh blank name every launch), added one-click **`SELECT ALL` / `DESELECT ALL`** button on Terms screen, upgraded targets to **`assets/target_sprite.png`** tactical silhouettes with **elliptical `×2` Headshot scoring** & Instructor headshot callouts, added `.vs/` & `out/` to `.gitignore`, and authored `PROJECT_DOCUMENTATION.md`. |
| **Phase 6** | Dec 10, 2026 `16:01 – 16:09` | Audio Quality Diagnosis & Fix | Diagnosed Main Menu music crackling/quietness to raylib's default `33 ms` streaming sub-buffer (`sampleRate / 30`) colliding with synchronous 1080p MP4 decode plus `0.85 × 0.6875` attenuation. Fixed by setting `SetAudioStreamBufferSizeDefault(32768)` (~682 ms/half, **20× headroom**), restoring true unity stereo gain (`1.45×`), prefilling buffers on start/unmute, switching to an **audio-first frame update order**, and optimizing `CopyRgb32ToRgba` with fast 32-bit word swizzling. |
| **Phase 7** | Dec 10, 2026 `16:23 – Present` | **Compact Clean Hybrid FOCP Edition** *(Current Working Tree)* | Refactored all 18 C++ files to align **100% with FOCP Weeks 1–16** inside 7 clean OOP classes—eliminating all `std::vector`, `std::array`, `std::optional`, `std::unique_ptr`, `std::string_view`, `enum class`, lambdas, and `try/catch`—then performed a **Tier 2 compaction (-39.5%, 6,236 → 3,775 LOC)** by removing dead fallback art, introducing enum-indexed `textures_[17]`, table-driven audio/coach data, and shared `UiDrawTextureCover` helpers with **0 warnings** and **48/48 passing unit tests**. |

---

### 5.3 Quantitative Milestone Progression

| Metric | Phase 0 (C99) | Phase 1 (`7686d8e`) | Phase 5 (`9adbc0f`) | Phase 7 (Clean Hybrid FOCP) |
| :--- | :-: | :-: | :-: | :-: |
| **Architecture** | Procedural C99 | Modern C++20 STL | Modern C++20 STL | **Clean Hybrid (FOCP + Basic OOP)** |
| **C++ Source + Header + Test LOC** | Single-file prototype | `5,249` LOC | `5,722` LOC | **`3,775` LOC** *(0 warnings, -39.5% compact)* |
| **Cryptic STL / C++20 Constructs** | N/A | `180+` occurrences | `185+` occurrences | **`0` occurrences** |
| **Custom Visual Assets (`.png`/`.mp4`)** | `0` *(shapes only)* | `10` | `18` | **`18`** |
| **Audio Streaming Buffer Headroom** | Default `33 ms` | Default `33 ms` | Default `33 ms` | **`682 ms/half` (`32768` frames) + Unity Gain** |
| **Hitbox Zones** | 5 torso rings | 5 torso rings | 5 torso rings + Headshot (`×2`) | **5 torso rings + Elliptical Headshot (`×2`)** |
| **Unit Tests (`range_tests`)** | Basic checks | `79` LOC | `106` LOC | **`126` LOC — 48/48 assertions (100% pass on Windows)** |

---

### 5.4 Key Engineering Refinements & Bug Fixes

1. **Audio Underrun & Loudness Fix**: Eliminated Main Menu MP3 crackling and `-4.7 dB` volume drop by raising raylib's stream buffer 20× (`32,768` frames), compensating for center pan-law attenuation (`kStereoUnityGain = 1.45f`), prefilling buffers on playback start/unmute, pumping `UpdateMusic()` before and after video uploads, and accelerating BGRA→RGBA conversion with 32-bit word pointer arithmetic.
2. **Clean Hybrid FOCP Refactor with Zero Regression**: Replaced all STL container templates, lambdas, smart pointers, and exception handlers with textbook FOCP primitives (`new[]`/`delete[]` dynamic arrays, fixed arrays, pointer arithmetic, 2×2 rotation matrices, 2D Armory grid, Selection Sort, 3 recursive functions, and `<fstream>`), verified at MSVC `/W4 /permissive-` with **0 warnings** and **48/48 passing unit tests**.
3. **Zero-Dependency Native MP4 Playback**: Uses Windows Media Foundation (`IMFSourceReader`) behind a raw-pointer `VideoBackground` wrapper (`new`/`delete`) with automatic Linux/macOS slate-grid fallback.
4. **Trainee Name Privacy & `SELECT ALL` Usability**: Guaranteed fresh blank trainee names on every launch while preserving scores/audio settings, and added a keyboard-accessible `SELECT ALL` / `DESELECT ALL` toggle on the Terms screen.
5. **Sub-Pixel Silhouette & Headshot Calibration**: Synchronized anchor ratios (`0.503`, `0.649`, height scale `2.85`) across live range targets and clipboard shot replays so visual bullet holes, torso ring radii, and elliptical headshots align accurately.

---

*End of Technical Specification & Project Documentation — **SHOOTING RANGE SIMULATOR GAME (Clean Hybrid C++ Edition)** by Muhammad Aneeq Khan.*
