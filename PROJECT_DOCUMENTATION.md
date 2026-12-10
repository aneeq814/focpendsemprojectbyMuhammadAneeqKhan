# SHOOTING RANGE SIMULATOR GAME
### Technical Specification, Architectural Layout, Pseudocode, Complete Flow Sheet & Development Evolution

---

> **Project Identity & Academic Credit**
>
> | Field | Details |
> | :--- | :--- |
> | **Official Title** | Virtual Firearm Pre-Screening & Shooting Range Simulator Game *(C++20 Enhanced Edition)* |
> | **Author / Owner** | **Muhammad Aneeq Khan** (*Aneeq's Shooting Club*) |
> | **Academic Context** | **FOCP End Semester Project** *(Fundamentals of Computer Programming)* |
> | **Software Version** | `2.0.0` (Evolved from C99 Prototype → Modern ISO C++20 Architecture) |
> | **Core Stack** | ISO C++20, raylib `5.5`, CMake `3.16+`, CTest, Windows Media Foundation (`mfplat`, `mfreadwrite`) |
> | **Codebase Metrics** | **5,722 lines of C++** across 18 source/header/test files (`906` header, `4,710` source, `106` test) + `95` lines CMake |
> | **Document Date** | December 10, 2026 |

---

## Table of Contents

1. [Complete Project Specifications](#1-complete-project-specifications)
   - [1.1 System, Build & Rendering Specifications](#11-system-build--rendering-specifications)
   - [1.2 Arsenal Specifications (6 Weapons)](#12-arsenal-specifications-6-weapons)
   - [1.3 Drill Mode Specifications (4 Modes)](#13-drill-mode-specifications-4-modes)
   - [1.4 Scoring, Hitbox Geometry, Streak & Rank Rules](#14-scoring-hitbox-geometry-streak--rank-rules)
   - [1.5 Instructor ANEEQ Live Range Officer AI](#15-instructor-aneeq-live-range-officer-ai)
   - [1.6 Procedural Audio Engine, VFX & Persistence Specifications](#16-procedural-audio-engine-vfx--persistence-specifications)
   - [1.7 Input Controls & Accessibility Matrix](#17-input-controls--accessibility-matrix)
   - [1.8 Display-Independent Unit Test Specifications](#18-display-independent-unit-test-specifications)
2. [Project Layout & Architectural Design](#2-project-layout--architectural-design)
   - [2.1 Repository Directory Layout](#21-repository-directory-layout)
   - [2.2 Subsystem Dependency Architecture](#22-subsystem-dependency-architecture)
   - [2.3 Source Module Responsibility Matrix](#23-source-module-responsibility-matrix)
   - [2.4 Visual Screen Layouts & UI Palette (1280×720 Canvas)](#24-visual-screen-layouts--ui-palette-1280x720-canvas)
3. [Complete Flow Sheet Diagrams](#3-complete-flow-sheet-diagrams)
   - [3.1 Master End-to-End Game Flow Sheet](#31-master-end-to-end-game-flow-sheet)
   - [3.2 Shot Trigger, Spread & Impact Resolution Pipeline](#32-shot-trigger-spread--impact-resolution-pipeline)
   - [3.3 Application State Machine (`GameState`)](#33-application-state-machine-gamestate)
   - [3.4 Evaluation Clipboard Staged Reveal Sequence](#34-evaluation-clipboard-staged-reveal-sequence)
4. [Complete Project Pseudocode](#4-complete-project-pseudocode)
   - [4.1 Application Entrypoint & Main Game Loop](#41-application-entrypoint--main-game-loop)
   - [4.2 Asset Discovery, Initialization & Borderless Fullscreen](#42-asset-discovery-initialization--borderless-fullscreen)
   - [4.3 State Machine Routing, Main Menu, Settings, Terms & Armory](#43-state-machine-routing-main-menu-settings-terms--armory)
   - [4.4 Core Range Simulation Tick (`Session::Update`)](#44-core-range-simulation-tick-sessionupdate)
   - [4.5 Trigger Execution, Ballistic Spread & Hitbox Resolution](#45-trigger-execution-ballistic-spread--hitbox-resolution)
   - [4.6 Procedural PCM Audio Synthesizer & Polyphonic Mixer](#46-procedural-pcm-audio-synthesizer--polyphonic-mixer)
   - [4.7 Instructor ANEEQ Reactive Coaching Engine](#47-instructor-aneeq-reactive-coaching-engine)
   - [4.8 Visual Effects & Shell Ejection Physics (`VfxManager`)](#48-visual-effects--shell-ejection-physics-vfxmanager)
   - [4.9 Windows Media Foundation MP4 Video Background Decoder](#49-windows-media-foundation-mp4-video-background-decoder)
   - [4.10 Evaluation Clipboard Animation & Statistical Shot Grouping](#410-evaluation-clipboard-animation--statistical-shot-grouping)
   - [4.11 Persistent Run History & Configuration Serialization](#411-persistent-run-history--configuration-serialization)
5. [Evolution & Development History of the Game](#5-evolution--development-history-of-the-game)
   - [5.1 High-Level Evolution Roadmap](#51-high-level-evolution-roadmap)
   - [5.2 Chronological Development Log (Git + Session Progress)](#52-chronological-development-log-git--session-progress)
   - [5.3 Quantitative Milestone Progression](#53-quantitative-milestone-progression)
   - [5.4 Key Engineering Refinements & Bug Fixes](#54-key-engineering-refinements--bug-fixes)

---

## 1. Complete Project Specifications

### 1.1 System, Build & Rendering Specifications

The **Shooting Range Simulator Game** is a real-time 2D desktop tactical pre-screening and target-interaction simulator engineered with strict separation between display-independent simulation rules (`range_core`) and the hardware-accelerated presentation layer (`shooting_range`).

| Specification Category | Implementation Detail |
| :--- | :--- |
| **Programming Standard** | ISO **C++20** (`CMAKE_CXX_STANDARD 20`, `CMAKE_CXX_EXTENSIONS OFF`) |
| **Compiler Hygiene** | MSVC: `/W4 /permissive-` (`NOMINMAX`, `_CRT_SECURE_NO_WARNINGS`); GCC/Clang: `-Wall -Wextra -Wpedantic`, optional ASan/UBSan (`SR_ENABLE_SANITIZERS`) |
| **Graphics & Windowing** | **raylib 5.5** (auto-fetched via CMake `FetchContent` with SHA-256 verification if not pre-installed, `SUPPORT_FILEFORMAT_MP3=ON`) |
| **Logical Coordinate Space** | `1280 × 720` (16:9) native-resolution vector/texture rendering scaled dynamically via `Camera2D` with aspect-preserving letterboxing and logical scissor clipping |
| **Rendering Quality** | `FLAG_MSAA_4X_HINT`, `FLAG_VSYNC_HINT`, `FLAG_WINDOW_RESIZABLE`, `FLAG_WINDOW_HIGHDPI` (macOS), **60 FPS** target frame rate |
| **Fullscreen Mode** | Native borderless fullscreen (`FLAG_WINDOW_UNDECORATED` matched to current monitor bounds) with prior window position/size/maximized restoration (`F` on Main Menu, `F11`, or `Alt+Enter`) |
| **Typography** | Bundled **Barlow Semi Condensed** (Regular & SemiBold, SIL OFL 1.1) rasterized at `96px` base size with 96 glyphs (ASCII `32–126` + `©` `U+00A9`), GPU mipmaps, and `TEXTURE_FILTER_TRILINEAR` |
| **Menu Video Playback** | Hardware/OS-native 1080p MP4 background decoding via **Windows Media Foundation** (`IMFSourceReader`, RGB32 → RGBA upload, seamless looping, zero third-party DLLs); automatic fallback to animated tactical slate grid on Linux/macOS |
| **Asset Discovery Order** | Relative resolution with zero hardcoded build paths: 1) `<exe_dir>/assets/<path>`, 2) `./assets/<path>`, 3) `<exe_dir>/../assets/<path>` |
| **Command-Line Interface** | `shooting_range [--music <path/to/track.mp3>] [--no-audio] [--help \| -h]` |
| **CMake Targets** | `range_core` (static rule library), `shooting_range` (desktop app), `range_assets` (automatic asset copy to `build/bin/assets`), `range_tests` (CTest suite) |
| **Graceful Degradation** | Fully playable even if external textures, fonts, video, or audio devices are missing (falls back to raylib shapes, procedural gun silhouettes, procedural 5-ring targets, procedural instructor avatar, and silent mode) |

---

### 1.2 Arsenal Specifications (6 Weapons)

All 6 weapons are statically defined in `sr::kGuns` (`src/range_model.cpp`) with distinct ballistic handling, scoring risk/reward profiles, custom artwork (`assets/guns/*.png`), barrel-aligned muzzle coordinates (`kMuzzleRelY`), and bespoke synthesized acoustic profiles (`src/audio.cpp`).

| # | Weapon Name | Role Tag | Fire Mode | Score Mult | Range | Mag Cap | Accuracy | Fire Rate | Pellets | Reload (s) | Recoil / Shot | Recoil Recov (/s) | Shake (px) | Fire Interval (s) |
| :-: | :--- | :--- | :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: |
| **1** | **P9 Sidearm** | `BALANCED` | Semi-auto | `1.0×` | 55% | 15 | 85% | 65% | 1 | `1.15s` | `0.14` | `0.95` | `2.2` | `0.192s` |
| **2** | **SMG-9** | `HIGH ROF` | Automatic | `1.0×` | 40% | 32 | 72% | 90% | 1 | `1.40s` | `0.16` | `0.85` | `2.6` | `0.139s` |
| **3** | **AR-7 Carbine** | `VERSATILE` | Automatic | `1.1×` | 80% | 30 | 78% | 85% | 1 | `1.55s` | `0.22` | `0.80` | `3.4` | `0.147s` |
| **4** | **SG-12 Scatter** | `SCATTER x5` | Semi-auto | `1.1×` | 35% | 8 | 25% | 25% | **5** | `1.70s` | `0.34` | `0.75` | `6.2` | `0.500s` |
| **5** | **MK-2 DMR** | `MARKSMAN 2x` | Semi-auto | `2.0×` | 95% | 10 | 92% | 35% | 1 | `1.50s` | `0.20` | `0.90` | `4.4` | `0.357s` |
| **6** | **JF-40 Revolver** | `MAGNUM 2.5x` | Semi-auto | `2.5×` | 75% | 6 | 88% | 28% | 1 | `1.65s` | `0.30` | `0.82` | `6.8` | `0.446s` |

*Notes:*
- **Fire Cooldown Formula**: $\text{fireCooldown} = \frac{1}{\text{fireRate} \times 8.0}$ seconds.
- **Dynamic Spread Formula**: $\text{Spread}_{\text{px}} = (1 - \text{accuracy}) \times 45.0 + \text{recoilBloom} \times 22.0$, where `recoilBloom` accumulates by `+recoilPerShot` (clamped to `[0, 1]`) and decays linearly at `recoilRecovery` per second.
- **SG-12 Scatter** projects 5 independent pellets per trigger pull within `[-spread, +spread]` on both axes, each resolved individually for hits/misses and points.

---

### 1.3 Drill Mode Specifications (4 Modes)

Configured via `sr::GetDrillConfig(DrillMode)` (`src/range_model.cpp`):

| Drill Mode | UI Short Label | Duration | Pass Score | Target Radius | Target Lifetime | Spawn Interval | Bonus Chance | Bonus Speed Scale | Special Mechanics |
| :--- | :--- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :--- |
| **Standard Evaluation** | `EVALUATION (60s)` | `60.0s` | **1,000 pts** | `46 – 62 px` | `4.5s` | `0.70 – 1.30s` | `20%` | `1.00×` | Official qualification baseline; requires Terms & Name sign-in |
| **Rapid Drill** | `RAPID (60s)` | `60.0s` | **400 pts** | `44 – 58 px` | `4.5s` | `0.45 – 0.85s` | `25%` | `1.15×` | High-tempo target cycling with faster bonus targets |
| **Precision Gauntlet** | `PRECISION (90s)` | `90.0s` | **700 pts** | `34 – 48 px` | `3.9s` | `0.58 – 1.05s` | `30%` | `1.28×` | Compact targets (34px bonus radius) and shorter dwell window |
| **Free Practice** | `FREE PRACTICE` | Untimed | `1,000 pts` *(ref)* | `46 – 62 px` | `4.5s` | `0.65 – 1.20s` | `22%` | `1.00×` | Direct Armory access; live `1–6` weapon switching; `Enter` finishes drill |

---

### 1.4 Scoring, Hitbox Geometry, Streak & Rank Rules

#### Active Firing Lane & Boundary Discipline
- **Firing Area**: `0 ≤ x < 1280` and `58 < y < 680` (clicks on the 58px Top HUD Bar or 40px Bottom Footer Bar are strictly ignored).
- **Target Spawn Lane**: `x ∈ [36 + pad, 1244 - pad]`, `y ∈ [110 + pad, 574 - pad]`, with up to `32` concurrent target slots (`kMaxTargets`) and 24 anti-overlap placement retries (`separation = r1 + r2 + 24px`).

#### Dual-Zone Hitbox & Ring Scoring
Targets are scanned in **reverse slot order** (`kMaxTargets - 1` down to `0`) so the top-rendered target absorbs overlapping shots first:
1. **Elliptical Headshot Zone** (evaluated first):
   - Center: $(x_h, y_h) = (x_t,\; y_t - 1.52 \cdot R)$
   - Semi-axes: $r_x = 0.27 \cdot R$, $r_y = 0.35 \cdot R$
   - Hit condition: $\left(\frac{x - x_h}{r_x}\right)^2 + \left(\frac{y - y_h}{r_y}\right)^2 \le 1.0$
   - Awards **Ring Score = `5`** (counts as both Bullseye and Headshot) and activates **`×2` Headshot Multiplier**.
2. **Concentric 5-Ring Torso Zone**:
   - Distance from target center: $d = \sqrt{(x - x_t)^2 + (y - y_t)^2}$
   - Ring Score $r \in \{5, 4, 3, 2, 1\}$ where $d \le R \cdot \frac{6 - r}{5}$:
     - `5` pts (Bullseye, Red Center): $0 \le d \le 0.20R$
     - `4` pts: $0.20R < d \le 0.40R$
     - `3` pts: $0.40R < d \le 0.60R$
     - `2` pts: $0.60R < d \le 0.80R$
     - `1` pt: $0.80R < d \le 1.00R$
     - `0` pts (Miss): $d > 1.00R$

#### Point Calculation Formula
$$\text{Points} = \left\lfloor \text{RingScore} \times M_{\text{bonus}} \times M_{\text{headshot}} \times M_{\text{weapon}} + 0.5 \right\rfloor$$
where $M_{\text{bonus}} \in \{1, 3\}$, $M_{\text{headshot}} \in \{1, 2\}$, and $M_{\text{weapon}} \in [1.0, 2.5]$.
- *Example maxima*: Standard P9 bullseye = `5 pts`; P9 headshot = `10 pts`; JF-40 Bonus bullseye = `38 pts`; **JF-40 Bonus Headshot = `75 pts`**.

#### Moving Gold Bonus Target Physics
- Spawn radius: `40 px` (`34 px` in Precision Gauntlet), shrinking continuously at `-4.0 px/s` down to a floor of `22.0 px`.
- Steering: Random velocity vector of speed `170–285 px/s × bonusSpeedScale`, randomly re-steered every `0.18–0.42s`, reflecting elastically off the firing lane bounds.

#### Streaks, Timers & Fair-Play Edge Rules
- **Hit Display**: Hit targets flash green (or gold brackets on headshot) for `0.8s` (`kHitDisplaySeconds`) showing the bullet hole before despawning.
- **Streak Bonus**: Every `5` consecutive hits (`currentStreak % 5 == 0`) immediately awards **`+5` bonus points** (`kStreakMilestoneBonus`), triggers the `StreakUp` arpeggio, and spawns a gold banner popup. Any miss resets `currentStreak = 0`.
- **Deadline-First Rule**: When `dt >= timeLeft_` on a timed drill, the session terminates immediately (`timeLeft = 0.0`, `finished = true`) before processing remaining target expirations. Remaining live targets at `0.0s` are **not** penalized as expired, and expired targets are **not** counted as missed shots.
- **Best Shot Tracking**: Tracks the shot with the highest `points`, breaking ties by lowest `reactionTime = maxLifetime - timeRemaining`.

#### Scaled Rank Classification
Ranks scale proportionally to each drill's `passScore` relative to the `1,000`-point standard:

| Rank | Scaling Factor | Standard Eval (`1,000`) | Rapid Drill (`400`) | Precision Gauntlet (`700`) |
| :--- | :-: | :-: | :-: | :-: |
| **Expert** | `1.60×` | `≥ 1,600 pts` | `≥ 640 pts` | `≥ 1,120 pts` |
| **Sharpshooter** | `1.10×` | `≥ 1,100 pts` | `≥ 440 pts` | `≥ 770 pts` |
| **Marksman** | `0.60×` | `≥ 600 pts` | `≥ 240 pts` | `≥ 420 pts` |
| **Recruit** | `< 0.60×` | `< 600 pts` | `< 240 pts` | `< 420 pts` |

---

### 1.5 Instructor ANEEQ Live Range Officer AI

`sr::InstructorCoach` (`include/instructor.hpp`, `src/instructor.cpp`) acts as an interactive, state-aware tactical coach across the entire user journey:

- **Visual Presence**: Framed Main Menu hero portrait (`assets/instructor_aneeq.png`) with animated green "INSTRUCTOR ON DUTY" pulse LED; circular live avatar (`assets/instructor_avatar.png` with procedural vector fallback `UiInstructorAvatar`) + mood-colored accent border + animated 3-bar radio equalizer on all briefing/coaching banners.
- **5 Mood States**: `Neutral` (blue), `Encouraging` (gold), `Excited` (green), `Alert` (orange), `Proud` (green).
- **Typewriter & Priority Engine**: Reveals live dialogue at `78 chars/s` with subtle radio cue clicks; respects a `holdTimer_` unless overridden by a high-priority `force = true` event (e.g., 5-hit streak, pass threshold cleared, 15s/5s alerts, dry-fire warning, 3/6 consecutive misses).
- **Stage-Specific Intelligence**:
  - **Terms & Name**: Dynamically reports exact count of remaining unchecked acknowledgments and prompts for trainee name.
  - **Gun Vault (Armory)**: Updates live on hover/selection for each of the 6 weapons, combining weapon-specific handling advice with current drill parameters and ammo mode.
  - **Live Shooting Range**: Reacts to drill start, first contact, rotating bullseye lines (4 variants), rotating headshot lines (3 variants), moving bonus target spawns (11s cooldown) & bonus hits, 5-hit streaks, low ammo (`≤ 1` for ≤8-rd mags, `≤ 2` otherwise; 9s cooldown), reloads, dry-fires, Free Practice weapon switches, 3-miss recoil coaching, 6-miss reticle discipline alerts, halfway accuracy checks, qualification pass celebration, and 15s/5s countdown pressure callouts.
  - **Evaluation Clipboard Debrief**: Generates a personalized signed note based on `ShotsFired`, `IsPassed`, `DetermineRank`, `Accuracy`, and `BestStreak`.

---

### 1.6 Procedural Audio Engine, VFX & Persistence Specifications

#### Audio Architecture (`sr::AudioEngine`)
- **Dual Streaming MP3 Soundtracks**:
  - `assets/menu_theme.mp3`: Seamless looping soundtrack across `MainMenu`, `HowToPlay`, `TermsAndName`, and `GunVault` (scaled to `musicVolume × 0.85`).
  - `assets/gta6_theme.mp3` (or `--music <path>`): Looping results soundtrack on `EndClipboard` (scaled to `musicVolume`).
- **19 Procedural 16-bit 44.1 kHz Mono PCM Sound Effects** synthesized at startup with **4-voice round-robin polyphony** (`LoadSoundAlias`) and Xorshift32 micro pitch jitter:

| Group | Sound IDs (`sr::SoundId`) | Synthesis Method |
| :--- | :--- | :--- |
| **6 Weapons** | `GunP9`, `GunSmg`, `GunAr`, `GunShotgun`, `GunDmr`, `GunRevolver` | Layered white-noise crack (`e^-95t`) + 1-pole lowpass boom tail + pitch-dropping sine body + metallic resonance + `tanh()` soft saturation |
| **Target Hits** | `HitPaper`, `HitBullseye`, `HitBonus`, `MissThud` | Filtered paper snap + low thump; Bullseye adds D6/A6 bell partials (`1174.66 Hz`, `1760 Hz`); Bonus adds staggered A5→E6+A6 triad chime |
| **Weapon Handling** | `DryFire`, `ReloadStart`, `ReloadFinish` | Dual-stage metallic impulse clicks (`920/640 Hz` eject; `1450/2150 Hz` bolt lock) |
| **UI & Session** | `UiHover`, `UiClick`, `CountdownTick`, `StreakUp` | Dual-harmonic damped tones; Streak plays ascending D5→A5→D6 arpeggio |
| **Clipboard Foley** | `TypewriterKey`, `StampThud` | Crisp mechanical key impulse (`1650/2900 Hz` + noise); heavy pitch-dropping bass stamp (`110→32 Hz` + muffled thump) |

#### Visual Effects (`sr::VfxManager`)
- **Particle Pool** (cap `240`): Gravity-driven square/circular paper bursts (9 normal, 16 bullseye, 22 bonus/headshot), miss impact dust (6 orange/grey puffs), and upward-drifting muzzle smoke (4 translucent puffs).
- **Shell Ejection Physics** (cap `32`): Rotating brass casings (red hull for SG-12 shotgun) ejected from `{1042, 616}` under `980 px/s²` gravity with a damped tabletop bounce at `y = 656` (`restitution = 0.42`).
- **Floating Score Popups** (cap `28`): Upward-decelerating score numbers (`+10`, `+75`) with tag subtext (`BULLSEYE!`, `BONUS x3`, `HEADSHOT! x2`, `HEADSHOT x3!`, `N HIT STREAK!`).
- **Camera & Reticle Feedback**: Decaying sinusoidal screen shake (clamped to `10 px`), weapon recoil kick & tilt, 3-layer barrel-aligned muzzle flash, dynamic spread crosshair (turns green when over an active target hitbox, displays radial reload progress ring and dashed spread indicator when spread > `14 px`), and gold/green `X` hitmarkers.

#### Persistent Save File (`shooting_range_save.cfg`)
Plain-text `key=value` file saved automatically on settings changes, session completion, and application exit:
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
*(Privacy/multi-user design: `player_name` is intentionally saved blank and ignored on load so each new trainee enters their own name fresh.)*

---

### 1.7 Input Controls & Accessibility Matrix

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

### 1.8 Display-Independent Unit Test Specifications

The CTest executable `range_tests` (`tests/test_range.cpp`, 106 lines) links strictly against `range_core` (zero GPU/window/audio dependency) and validates **5 test groups**:
1. **Ring Scoring & Multiplier Rounding**: Boundary checks at `0.0`, `10.0`, `10.01`, `50.0`, `50.01` for `R=50`; verifies `CalculatePoints(5, true, 2.5f) == 38`, `CalculatePoints(5, false, 1.0f, true) == 10`, and `CalculatePoints(5, true, 2.5f, true) == 75`.
2. **Headshot Zone Geometry & Impact Recording** (`1b`): Verifies elliptical headshot inclusion at the head marker (`y - 1.578 × R`), lateral rejection (`+25px`), torso exclusion, `Headshots() == 1`, `TotalPoints() == 10`, and `ShotRecord::isHeadshot`.
3. **Magazine, Auto-Reload & Cooldown Lifecycle**: Fires all 6 rounds of `JF-40 Revolver`, verifies auto-reload trigger at `0` rounds, advances simulation by `2.0s`, and verifies full `6`-round refill.
4. **Deadline-First Termination Rule**: Advances `RapidDrill` past `0.01s` remaining with `dt = 0.02s`, asserting `sessionEnded == true`, `IsFinished() == true`, and exact `TimeLeft() == 0.0f`.
5. **RunHistory, Rank Scaling & Save/Load Persistence Roundtrip**: Appends scores, verifies `PersonalBestScore()`, `IsNewBest()`, `DetermineRank(1600) == "Expert"`, and full file serialization/deserialization roundtrip.

---

## 2. Project Layout & Architectural Design

### 2.1 Repository Directory Layout

```text
c:\ArmsSim\shooting-range-cpp\
├── CMakeLists.txt                       # CMake 3.16+ build config (range_core, shooting_range, range_tests)
├── README.md                            # Quickstart guide, features, build & controls overview
├── PROJECT_DOCUMENTATION.md             # Complete technical specification, layout, flow sheet & evolution
├── THIRD_PARTY_NOTICES.md               # raylib 5.5 (zlib/libpng), Barlow (SIL OFL), audio & project credits
├── .gitignore                           # Build, IDE, and runtime config exclusions
│
├── include/                             # Public & internal C++20 headers (906 LOC total)
│   ├── range_model.hpp                  # Core constants, enums, Gun/Target/Session/RunHistory (326 LOC)
│   ├── app.hpp                          # Input struct, App controller, layout geometry, draw hooks (240 LOC)
│   ├── audio.hpp                        # SoundId enum (19 SFX), AudioEngine class (106 LOC)
│   ├── vfx.hpp                          # Particle, FloatingPopup, ShellCasing, VfxManager (85 LOC)
│   ├── instructor.hpp                   # InstructorMood enum, InstructorCoach AI class (64 LOC)
│   ├── ui.hpp                           # Color palette (sr::colors) & reusable UI primitives (52 LOC)
│   └── video_bg.hpp                     # PIMPL VideoBackground interface for MP4 playback (33 LOC)
│
├── src/                                 # C++20 implementation units (4,710 LOC total)
│   ├── main.cpp                         # CLI parser, raylib window init, viewport & 60 FPS loop (73 LOC)
│   ├── app.cpp                          # Asset loading, input polling, fullscreen, state updates (984 LOC)
│   ├── screens.cpp                      # Renderers for Menu, Settings, HowToPlay, Terms, Vault, Range, End (795 LOC)
│   ├── range_model.cpp                  # kGuns, kTerms, DrillConfig, Session physics/scoring, Save/Load (730 LOC)
│   ├── ui.cpp                           # Typography, panels, crosshair, vector/sprite guns, coach banner (480 LOC)
│   ├── clipboard.cpp                    # Evaluation Clipboard desk, shot replay, grouping, stamps, 3D coins (462 LOC)
│   ├── audio.cpp                        # 16-bit PCM synthesizer & dual MP3 streaming engine (367 LOC)
│   ├── instructor.cpp                   # Context-aware coaching dialogue, triggers & debrief logic (338 LOC)
│   ├── video_bg.cpp                     # Windows Media Foundation IMFSourceReader RGBA decoder (300 LOC)
│   └── vfx.cpp                          # Particles, bouncing shell casings, popups, screen shake (181 LOC)
│
├── tests/                               # Automated display-independent unit tests (106 LOC)
│   └── test_range.cpp                   # 5-section rule, headshot, reload, deadline & save/load test suite
│
└── assets/                              # Runtime visual, typographic, video & audio media
    ├── README.md                        # Asset discovery & optional music instructions
    ├── menu_bg.mp4                      # Seamless 8-second ping-pong 1080p Main Menu background loop (3.15 MB)
    ├── menu_theme.mp3                   # Main Menu & Armory background soundtrack (1.84 MB)
    ├── gta6_theme.mp3                   # Evaluation Clipboard results soundtrack (3.60 MB)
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
    App["sr::App (src/app.cpp - State Machine, Assets, Input, Fullscreen)"]

    subgraph CoreLib["range_core (Display-Independent Static Library)"]
        Model["sr::Session & sr::RunHistory (range_model.hpp / .cpp)"]
    end

    subgraph Presentation["Presentation, Media & Feedback Layer"]
        Screens["Screen Renderers (src/screens.cpp)"]
        Clipboard["Evaluation Clipboard (src/clipboard.cpp)"]
        UI["UI Kit & Crosshair (src/ui.cpp)"]
        Audio["sr::AudioEngine (src/audio.cpp - 19 PCM SFX + 2 MP3)"]
        Coach["sr::InstructorCoach (src/instructor.cpp)"]
        VFX["sr::VfxManager (src/vfx.cpp)"]
        Video["sr::VideoBackground (src/video_bg.cpp - Win32 MF)"]
    end

    subgraph External["External & OS Dependencies"]
        Raylib["raylib 5.5 (OpenGL / Audio / Input)"]
        WinMF["Windows Media Foundation (mfplat, mfreadwrite)"]
        SaveFile["shooting_range_save.cfg"]
    end

    Tests["range_tests (tests/test_range.cpp - CTest)"]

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
| `include/range_model.hpp` / `src/range_model.cpp` | 326 / 730 | `Session`, `RunHistory`, `Gun`, `Target`, `ShotRecord`, `TriggerOutcome`, `DrillConfig` | Pure deterministic simulation logic: Xorshift32 RNG, target spawning & bonus zigzag physics, recoil/spread, elliptical headshot & 5-ring scoring, streak bonuses, rank scaling, and `.cfg` persistence |
| `include/app.hpp` / `src/app.cpp` | 240 / 984 | `App`, `Input` | Top-level RAII orchestrator: font/texture/video loading, viewport-mapped input polling, borderless fullscreen state preservation, Settings modal controls, 7-state finite state machine, and subsystem wiring |
| `src/screens.cpp` | 795 | `DrawMainMenu`, `DrawHowToPlay`, `DrawTermsAndName`, `DrawGunVault`, `DrawShootingRange`, `DrawEndingScreen` | Renders 6 of the 7 game screens, the Settings modal overlay, the Pause menu overlay, spotlight-lit firing bay, tactical silhouette targets, first-person weapon kick/muzzle flash, and HUD |
| `include/ui.hpp` / `src/ui.cpp` | 52 / 480 | `sr::colors`, `UiPanel`, `UiButton`, `UiPillButton`, `UiCrosshair`, `UiGunSprite`, `UiWeaponIcon`, `UiInstructorBanner`, `UiFiveRings` | Reusable tactical UI toolkit: word-wrapped typography, elevated buttons, dynamic spread/reload crosshair, barrel-tip sprite positioning, procedural fallback weapon/avatar art, and easing helpers |
| `src/clipboard.cpp` | 462 | `DrawEndClipboard`, `DrawTargetSheet`, `DrawScorecard`, `DrawVerticalSpinningMedallion` | Renders the wooden range desk, spring-animated wooden clipboard, normalized shot-hole replay, mean-impact vector & RMS dashed grouping circle, typewriter scorecard, 5-run sparkline note, rubber stamps, and 3D spinning medallions |
| `include/audio.hpp` / `src/audio.cpp` | 106 / 367 | `AudioEngine`, `SoundId` | Synthesizes 19 distinct 16-bit 44.1 kHz PCM sound effects at boot, manages 4-voice polyphonic playback with pitch jitter, and streams/mixes both MP3 soundtracks |
| `include/instructor.hpp` / `src/instructor.cpp` | 64 / 338 | `InstructorCoach`, `InstructorMood` | Stateful range officer coaching engine: event triggers, priority hold timers, typewriter dialogue reveal, and dynamic context tips across Terms, Armory, Firing Line, and Clipboard debrief |
| `include/video_bg.hpp` / `src/video_bg.cpp` | 33 / 300 | `VideoBackground` | PIMPL-encapsulated MP4 video frame decoder using Windows Media Foundation (`IMFSourceReader`), RGB32→RGBA conversion, FPS pacing, and automatic end-of-stream seek looping |
| `include/vfx.hpp` / `src/vfx.cpp` | 85 / 181 | `VfxManager`, `Particle`, `FloatingPopup`, `ShellCasing` | Particle bursts, miss dust, muzzle smoke, bouncing shell casings, floating score popups, hitmarker decay, weapon recoil kick, and camera shake |
| `src/main.cpp` | 73 | `main`, `ComputeViewport` | Parses CLI flags, configures 4× MSAA/VSync resizable raylib window, hides OS cursor, runs 60 FPS `PollInput → Update → Draw` loop, and ensures clean shutdown |
| `tests/test_range.cpp` | 106 | `main`, `CHECK` | Automated headless unit tests verifying ring/headshot scoring, magazine reload, deadline-first termination, rank calculation, and save/load integrity |

---

### 2.4 Visual Screen Layouts & UI Palette (1280×720 Canvas)

#### Tactical Color System (`sr::colors` in `include/ui.hpp`)

| Constant | RGB / Hex | Role |
| :--- | :--- | :--- |
| `kBg` | `#0C1015` `(12, 16, 21)` | Deep tactical slate backdrop |
| `kPanel` / `kPanelHi` | `#222931` / `#2D3640` | Card surfaces and hover/selected elevations |
| `kInset` | `#14191F` `(20, 25, 31)` | Top HUD bar, footer bar, stat troughs, disabled states |
| `kGold` | `#F4C238` `(244, 194, 56)` | Primary accent, highlights, titles, BONUS x3, headshots, streaks |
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

#### Screen 3 — Gun Vault / Armory (`1280×720`, over `gun_vault_bg.png`)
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
    InitApp --> InitAudio["AudioEngine::Init: Synthesize 19 PCM SFX + Load Menu & Results MP3"]
    InitAudio --> StartMenuMusic["Start menu_theme.mp3 & Enter MainMenu"]

    StartMenuMusic --> MainMenu{"MAIN MENU (Looping MP4 + Hero Portrait)"}

    MainMenu -->|"Click Settings Gear"| SettingsModal["Settings Modal (Master/Music/SFX Sliders, Toggles, Reset)"]
    SettingsModal -->|"Esc / Save & Close / Outside Click"| SavePrefs["SaveProgress to shooting_range_save.cfg"] --> MainMenu

    MainMenu -->|"Press F / F11 / Alt+Enter"| ToggleFS["Toggle Borderless Fullscreen"] --> MainMenu
    MainMenu -->|"How to Play?"| HowToPlay["HOW TO PLAY Screen (Rules, Silhouette & Bonus Guide)"]
    HowToPlay -->|"Back / Esc / Enter"| MainMenu

    MainMenu -->|"Start Evaluation"| TermsGate["TERMS & NAME Screen (5 Acknowledgments + Select All + Name)"]
    TermsGate -->|"Esc"| MainMenu
    TermsGate -->|"All 5 Checked AND Name Non-Empty + Proceed/Enter"| GunVault

    MainMenu -->|"Free Practice"| SetFree["Select FreePractice Mode"] --> GunVault

    GunVault["GUN VAULT / ARMORY (4 Drill Pills, 6 Weapons, Infinite Ammo Toggle)"]
    GunVault -->|"Esc"| MainMenu
    GunVault -->|"Double-Click Card OR Press Enter"| StartSess["App::StartSession (Seed RNG, Reset Session/VFX/Coach, Stop Menu Music)"]

    StartSess --> RangeLoop{"SHOOTING RANGE Active Frame Loop"}

    RangeLoop -->|"Press P or Esc"| PauseMenu{"PAUSE OVERLAY"}
    PauseMenu -->|"Resume / P / Esc"| RangeLoop
    PauseMenu -->|"Restart Drill"| StartSess
    PauseMenu -->|"Toggle SFX"| PauseMenu
    PauseMenu -->|"Abort to Main Menu"| AbortSess["Session::Abort + Vfx::Clear"] --> StartMenuMusic

    RangeLoop -->|"Free Practice: Keys 1-6"| LiveSwitch["Session::SwitchWeapon + Coach Callout"] --> RangeLoop
    RangeLoop -->|"Press R or Right-Click"| ManualReload["Session::StartReload + ReloadStart SFX"] --> RangeLoop
    RangeLoop -->|"Free Practice: Press Enter"| FinishFree["Session::FinishPractice"] --> CheckFinished

    RangeLoop -->|"Normal Frame Tick"| UpdateSim["Session::Update(dt): Deadline Check, Cooldowns, Recoil, Reload, Target Life & Bonus Physics, Spawner"]
    UpdateSim --> CheckFinished{"Session::IsFinished?"}

    CheckFinished -->|"No"| CheckTrigger["Check Trigger: Session::Trigger (Pellets, Hitbox, Headshot, Rings, Streak)"]
    CheckTrigger --> Feedback["Audio SFX + VFX (Shake, Kick, Flash, Shells, Particles, Popups) + InstructorCoach::Update"]
    Feedback --> RenderRange["Render Firing Lane, Targets, Weapon, HUD & Crosshair"] --> RangeLoop

    CheckFinished -->|"Yes"| CompleteSess["App::CompleteSession: History.Append, SaveProgress, Start gta6_theme.mp3"]
    CompleteSess --> Clipboard["EVALUATION CLIPBOARD (4.0s Staged Reveal; Space/Click to Skip)"]

    Clipboard -->|"Retry (R)"| StartSess
    Clipboard -->|"Next Drill (N)"| StopRes1["Stop Results Music"] --> StartMenuMusic1["Start Menu Music"] --> GunVault
    Clipboard -->|"Menu (Esc)"| StopRes2["Stop Results Music"] --> EndingScreen["ENDING SCREEN (Credits & Disclaimer)"]

    EndingScreen -->|"Return to Main Menu / Enter"| StartMenuMusic
    EndingScreen -->|"Quit Button"| Shutdown
    MainMenu -->|"Quit Button"| Shutdown

    Shutdown["App::Shutdown: SaveProgress, Unload Textures/Fonts/Video/Audio, CloseWindow"] --> EndNode(["Exit Program (return 0)"])
```

---

### 3.2 Shot Trigger, Spread & Impact Resolution Pipeline

```mermaid
flowchart TD
    Entry(["Session::Trigger(gun, x, y, pressed, held)"]) --> ModeGate{"Automatic: held? Semi-Auto: pressed?"}
    ModeGate -->|"No"| NoOp(["Return empty TriggerOutcome"])
    ModeGate -->|"Yes"| GuardCheck{"!finished AND cooldown <= 0 AND IsInsideFiringArea(x, y)?"}
    GuardCheck -->|"No"| NoOp
    GuardCheck -->|"Yes"| ReloadCheck{"IsReloading?"}

    ReloadCheck -->|"Yes"| DryReload["If pressed: dryFired = true"] --> RetOut(["Return TriggerOutcome"])
    ReloadCheck -->|"No"| AmmoCheck{"!infiniteAmmo AND ammoInMag <= 0?"}

    AmmoCheck -->|"Yes"| EmptyClick["dryFired = true; reloadStarted = StartReload(gun)"] --> RetOut
    AmmoCheck -->|"No"| FireInit["fired = true; cooldown = 1/(fireRate*8); if !infiniteAmmo: ammo--"]

    FireInit --> CalcSpread["spread = (1 - accuracy)*45 + recoilBloom*22"]
    CalcSpread --> PelletLoop{"For each pellet p = 0 .. pelletsPerShot - 1"}

    PelletLoop -->|"Next Pellet"| Jitter["impactX = x + Rand(-spread, +spread); impactY = y + Rand(-spread, +spread)"]
    Jitter --> ScanTargets["Scan active unhit targets from index 31 down to 0"]

    ScanTargets --> HeadTest{"IsInsideHeadshotZone(target, impactX, impactY)?"}
    HeadTest -->|"Yes"| SetHead["isHeadshot = true; ringScore = 5"] --> ScoreHit
    HeadTest -->|"No"| TorsoTest{"hypot(dx, dy) <= target.radius?"}
    TorsoTest -->|"Yes"| SetRing["ringScore = CalculateRingScore(dist, radius)"] --> ScoreHit
    TorsoTest -->|"No"| NextTarget{"More targets?"}
    NextTarget -->|"Yes"| ScanTargets
    NextTarget -->|"No"| RecordMiss["misses++; currentStreak = 0; record relX/relY to nearest target"] --> PushShot

    ScoreHit["points = floor(ringScore * bonusMult * headshotMult * gun.scoreMultiplier + 0.5)"]
    ScoreHit --> UpdateHitStats["Mark target hit (0.8s timer); hits++; bullseyes/headshots/bonusHits++; streak++; track fastest & bestShot"]
    UpdateHitStats --> StreakCheck{"currentStreak % 5 == 0?"}
    StreakCheck -->|"Yes"| AddStreak["totalPoints += 5; outcome.streakMilestone = true"] --> PushShot
    StreakCheck -->|"No"| PushShot["shotsFired++; shots_.push_back(record)"]

    PushShot --> PelletLoop
    PelletLoop -->|"All Pellets Done"| ApplyRecoil["recoilBloom = min(1.0, recoilBloom + gun.recoilPerShot)"]
    ApplyRecoil --> AutoReload{"!infiniteAmmo AND ammoInMag == 0?"}
    AutoReload -->|"Yes"| TriggerReload["outcome.reloadStarted = StartReload(gun)"] --> RetOut
    AutoReload -->|"No"| RetOut
```

---

### 3.3 Application State Machine (`GameState`)

```mermaid
stateDiagram-v2
    [*] --> MainMenu : App::Init()

    MainMenu --> HowToPlay : Click "How to Play?"
    HowToPlay --> MainMenu : Back / Esc / Enter

    MainMenu --> TermsAndName : Click "Start Evaluation"
    TermsAndName --> MainMenu : Esc
    TermsAndName --> GunVault : All 5 Checked + Valid Name + Proceed/Enter

    MainMenu --> GunVault : Click "Free Practice"
    GunVault --> MainMenu : Esc
    GunVault --> ShootingRange : Double-Click Card / Enter

    ShootingRange --> MainMenu : Pause -> Abort to Main Menu
    ShootingRange --> ShootingRange : Pause -> Restart Drill
    ShootingRange --> EndClipboard : Timer == 0.0s / Free Practice Enter

    EndClipboard --> ShootingRange : Retry (R)
    EndClipboard --> GunVault : Next Drill (N)
    EndClipboard --> EndingScreen : Menu (Esc)

    EndingScreen --> MainMenu : Return to Main Menu / Enter
    EndingScreen --> [*] : Quit
    MainMenu --> [*] : Quit
```

---

### 3.4 Evaluation Clipboard Staged Reveal Sequence

```mermaid
flowchart LR
    T0["0.0s - 0.5s: Wooden Clipboard slides up with EaseOutBack"] --> T1["0.5s - 3.2s: Normalized Shot Holes punch onto Silhouette Target"]
    T1 --> T2["2.0s - 3.2s: Scorecard Metrics typewrite with TypewriterKey SFX"]
    T2 --> T3["2.8s+: RMS Dashed Group Circle & Mean Impact Vector drawn"]
    T3 --> T4["3.2s+: Best Shot Circle/Arrow & Instructor Aneeq Debrief Note"]
    T4 --> T5["3.6s - 3.85s: PASSED / TRY AGAIN Stamp slams down + StampThud + Shake"]
    T5 --> T6["4.0s+: Paper Action Tabs fade in (Retry / Next / Menu / Mute)"]
```
*(Pressing `Space` or clicking anywhere prior to `4.0s` immediately fast-forwards `clipboardElapsed_` to `4.0s`.)*

---

## 4. Complete Project Pseudocode

### 4.1 Application Entrypoint & Main Game Loop

```text
FUNCTION ComputeViewport(winW, winH):
    targetAspect <- 1280.0 / 720.0
    winAspect    <- winW / MAX(1, winH)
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

    SetExitKey(KEY_NULL)     // Prevent Esc from closing window directly
    SetTargetFPS(60)
    HideCursor()             // Replaced with tactical crosshair

    app <- NEW App()
    app.Init(noAudio, musicPath)

    WHILE NOT WindowShouldClose() AND NOT app.ShouldExit():
        viewport <- ComputeViewport(GetScreenWidth(), GetScreenHeight())
        input    <- app.PollInput(viewport)

        IF input.toggleFullscreen THEN
            app.ToggleFullscreenMode()
        END IF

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
    candidates <- [
        appDir + "assets/" + relativePath,
        "assets/" + relativePath,
        appDir + "../assets/" + relativePath
    ]
    FOR EACH path IN candidates:
        IF FileExists(path) THEN
            outPath <- path
            RETURN TRUE
        END IF
    END FOR
    outPath <- ""
    RETURN FALSE
END FUNCTION

PROCEDURE App.Init(noAudio, musicOverride):
    Shutdown()
    state      <- MainMenu
    playerName <- ""                 // Always blank on startup
    termsFocus <- kTermsFocusName
    nextSeed   <- CurrentUnixTimestamp()

    // 1. Load 96px trilinear-mipmapped Barlow Semi Condensed fonts (95 ASCII + ©)
    font <- LoadUiFont("fonts/BarlowSemiCondensed-Regular.ttf")
    bold <- LoadUiFont("fonts/BarlowSemiCondensed-SemiBold.ttf")

    // 2. Load UI, Branding, Badge, Stamp, Background, Target & 6 Weapon Textures (with mipmaps)
    LoadTrilinearTexture("instructor_aneeq.png", instructorTex)
    LoadTrilinearTexture("instructor_avatar.png", instructorAvatarTex)
    LoadTrilinearTexture("club_logo.png", clubLogoTex)
    LoadTrilinearTexture("aneeq_logo.png", aneeqLogoTex)
    LoadTrilinearTexture("unit_badge.png", unitBadgeTex)
    LoadTrilinearTexture("force_badge.png", forceBadgeTex)
    LoadTrilinearTexture("stamp_passed.png", stampPassedTex)
    LoadTrilinearTexture("stamp_try_again.png", stampTryAgainTex)
    LoadTrilinearTexture("settings_icon.png", settingsIconTex)
    LoadTrilinearTexture("gun_vault_bg.png", gunVaultBgTex)
    LoadTrilinearTexture("target_sprite.png", targetTex)
    FOR i FROM 0 TO 5:
        LoadTrilinearTexture(kGunAssetPaths[i], gunTextures[i])
    END FOR

    // 3. Open Main Menu MP4 Video Background (Windows Media Foundation)
    IF FindAsset("menu_bg.mp4", videoPath) AND menuVideo.Open(videoPath) THEN
        menuVideoTex <- CreateBilinearTextureFromRgba(menuVideo.FrameRgba())
    END IF

    // 4. Load Persistent History & Preferences (ignoring saved player_name)
    history.LoadFromFile("shooting_range_save.cfg", ignoredName,
                         savedMuted, savedSfx, savedMasterVol, savedMusicVol,
                         savedSfxVol, savedInfiniteAmmo)
    infiniteAmmoPref <- savedInfiniteAmmo

    // 5. Initialize Audio Engine & Start Menu Theme
    musicPath     <- musicOverride IF non-empty ELSE FindAsset("gta6_theme.mp3")
    menuMusicPath <- FindAsset("menu_theme.mp3")
    audio.Init(noAudio, musicPath, menuMusicPath, savedMuted, savedSfx)
    audio.SetMasterVolumeLevel(savedMasterVol)
    audio.SetMusicVolumeLevel(savedMusicVol)
    audio.SetSfxVolumeLevel(savedSfxVol)
    audio.StartMenuMusic()
    initialized <- TRUE
END PROCEDURE

PROCEDURE App.ToggleFullscreenMode():
    IF NOT isFullscreen THEN
        wasMaximizedBeforeFs <- IsWindowMaximized()
        IF wasMaximizedBeforeFs THEN RestoreWindow()
        savedWindowPos <- GetWindowPosition()
        savedWindowW   <- MAX(640, GetScreenWidth())
        savedWindowH   <- MAX(360, GetScreenHeight())

        monitor <- GetCurrentMonitor()
        SetWindowState(FLAG_WINDOW_UNDECORATED)
        SetWindowPosition(GetMonitorPosition(monitor))
        SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor))
        isFullscreen <- TRUE
    ELSE
        ClearWindowState(FLAG_WINDOW_UNDECORATED)
        SetWindowSize(savedWindowW, savedWindowH)
        SetWindowPosition(savedWindowPos)
        IF wasMaximizedBeforeFs THEN MaximizeWindow()
        isFullscreen <- FALSE
    END IF
END PROCEDURE
```

---

### 4.3 State Machine Routing, Main Menu, Settings, Terms & Armory

```text
PROCEDURE App.Update(input, dt):
    elapsed <- elapsed + MAX(0, dt)
    mouse   <- input.mouse
    typingName <- (state == TermsAndName AND termsFocus == kTermsFocusName)
    IF input.toggleSfx AND NOT typingName THEN
        audio.ToggleSfx()
        SaveProgress()
    END IF

    SWITCH state:
        CASE MainMenu:      UpdateMainMenu(input)
        CASE HowToPlay:
            IF input.mute THEN audio.ToggleMusicMute(); SaveProgress()
            IF input.escape OR input.enter OR Clicked(BackBtn) THEN ChangeState(MainMenu)
        CASE TermsAndName:  UpdateTerms(input)
        CASE GunVault:      UpdateVault(input)
        CASE ShootingRange: UpdateRange(input, dt)
        CASE EndClipboard:  UpdateClipboard(input, dt)
        CASE EndingScreen:
            IF Clicked(ReturnBtn) OR input.enter THEN ChangeState(MainMenu)
            ELSE IF Clicked(QuitBtn) THEN exitProgram <- TRUE
    END SWITCH

    IF state == MainMenu AND hasMenuVideoTex THEN
        IF menuVideo.Update(dt) THEN UpdateTexture(menuVideoTex, menuVideo.FrameRgba())
    END IF
    IF UsesMenuMusic(state) OR state == EndClipboard THEN
        audio.UpdateMusic()
    END IF
END PROCEDURE

PROCEDURE App.UpdateMainMenu(input):
    IF input.fullscreenKey THEN ToggleFullscreenMode(); RETURN

    IF settingsOpen THEN
        Handle volume slider drags & [-]/[+] buttons (Master, Music, SFX)
        Handle 4 quick toggle pills (Music, SFX, Fullscreen/Windowed, Infinite/Tactical Ammo)
        IF Clicked(ResetDefaults) THEN Restore default volumes/toggles & SaveProgress()
        IF input.escape OR Clicked(CloseX) OR Clicked(SaveAndClose) OR ClickedOutside(Modal) THEN
            settingsOpen <- FALSE; SaveProgress()
        END IF
        RETURN
    END IF

    IF Clicked(MainSettingsIconRect) THEN settingsOpen <- TRUE; RETURN
    IF input.mute THEN audio.ToggleMusicMute(); SaveProgress(); RETURN

    Update menuFocus via Up/Down/Tab; activate on Enter or button click:
        0 -> Reset termsChecked[] & playerName; selectedDrill <- Evaluation; ChangeState(TermsAndName)
        1 -> ChangeState(HowToPlay)
        2 -> selectedDrill <- FreePractice; ChangeState(GunVault)
        3 -> exitProgram <- TRUE
END PROCEDURE

PROCEDURE App.UpdateTerms(input):
    IF input.escape THEN ChangeState(MainMenu); RETURN
    Handle Music/SFX pill clicks, Tab focus cycle (0..kTermsFocusCount-1)
    FOR i FROM 0 TO 4:
        IF Clicked(TermsRowRect(i)) THEN termsChecked[i] <- NOT termsChecked[i]
    END FOR
    IF Clicked(TermsSelectAllRect) OR (termsFocus == kTermsFocusSelectAll AND Space/Enter) THEN
        selectAll <- NOT AllTermsChecked(termsChecked)
        FillAll(termsChecked, selectAll)
        IF selectAll AND NOT HasPlayerName(playerName) THEN termsFocus <- kTermsFocusName
    END IF
    IF termsFocus == kTermsFocusName THEN
        Append printable ASCII characters (32..125) up to length 24; handle Backspace
    END IF
    IF AllTermsChecked(termsChecked) AND HasPlayerName(playerName)
       AND (Clicked(ProceedButton) OR input.enter) THEN
        playerName <- TrimWhitespace(playerName)
        ChangeState(GunVault)
    END IF
END PROCEDURE

PROCEDURE App.UpdateVault(input):
    IF input.escape THEN ChangeState(MainMenu); RETURN
    Handle DrillMode pill selection (Evaluation / Rapid / Precision / FreePractice)
    Handle Music, SFX, and Infinite Ammo toggle pills
    Handle Left/Right/Up/Down/1-6 weapon selection
    IF Clicked(VaultCardRect(i)) THEN
        IF selectedGunIndex == i THEN StartSession()
        ELSE selectedGunIndex <- i
    END IF
    IF input.enter THEN StartSession()
END PROCEDURE
```

---

### 4.4 Core Range Simulation Tick (`Session::Update`)

```text
FUNCTION Session.Update(dt, gun) -> UpdateEvents:
    events <- UpdateEvents()
    IF finished OR NOT IsFinite(dt) OR dt <= 0 THEN RETURN events

    // 1. Deadline-First Rule (expires session cleanly before target timeout penalties)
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

    // 4. Update Active Targets (Pop-In, Hit Freeze, Expiry, Moving Bonus Zigzag)
    FOR EACH target IN targets[0..31]:
        IF NOT target.active THEN CONTINUE
        target.spawnProgress <- MIN(1.0, target.spawnProgress + dt / 0.16)

        IF target.isHit THEN
            target.hitDisplayTimer <- MAX(0.0, target.hitDisplayTimer - dt)
            IF target.hitDisplayTimer <= 1e-6 THEN target.active <- FALSE
            CONTINUE
        END IF

        target.timeRemaining <- target.timeRemaining - dt
        IF target.timeRemaining <= 0.0 THEN
            target.active <- FALSE
            expiredTargets <- expiredTargets + 1
            CONTINUE
        END IF

        IF target.isBonus THEN
            target.steeringTimer <- target.steeringTimer - dt
            IF target.steeringTimer <= 0.0 THEN SteerBonus(target)

            target.x      <- target.x + target.vx * dt
            target.y      <- target.y + target.vy * dt
            target.radius <- MAX(22.0, target.radius - 4.0 * dt)

            pad <- target.radius + 12.0
            IF target.x < kLaneLeft + pad OR target.x > kLaneRight - pad THEN target.vx <- -target.vx
            IF target.y < kLaneTop + pad + 14 OR target.y > kLaneBottom - pad THEN target.vy <- -target.vy
            target.x <- CLAMP(target.x, kLaneLeft + pad, kLaneRight - pad)
            target.y <- CLAMP(target.y, kLaneTop + pad + 14, kLaneBottom - pad)
        END IF
    END FOR

    // 5. Target Spawner (up to 24 non-overlapping placement attempts)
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

### 4.5 Trigger Execution, Ballistic Spread & Hitbox Resolution

```text
FUNCTION IsInsideHeadshotZone(target, x, y) -> BOOLEAN:
    headCenterY <- target.y + target.radius * (-1.52)
    rx <- target.radius * 0.27
    ry <- target.radius * 0.35
    nx <- (x - target.x) / rx
    ny <- (y - headCenterY) / ry
    RETURN (nx * nx + ny * ny) <= 1.0
END FUNCTION

FUNCTION CalculateRingScore(distance, radius) -> INTEGER:
    IF radius <= 0 OR distance < 0 OR distance > radius THEN RETURN 0
    FOR score FROM 5 DOWN TO 1:
        IF distance <= radius * (6 - score) / 5.0 THEN RETURN score
    END FOR
    RETURN 1
END FUNCTION

FUNCTION CalculatePoints(ringScore, isBonus, weaponMultiplier, isHeadshot) -> INTEGER:
    bonusMult    <- 3.0 IF isBonus ELSE 1.0
    headshotMult <- 2.0 IF isHeadshot ELSE 1.0
    RETURN FLOOR(ringScore * bonusMult * headshotMult * weaponMultiplier + 0.5)
END FUNCTION

FUNCTION Session.Trigger(gun, x, y, pressed, held) -> TriggerOutcome:
    outcome   <- TriggerOutcome()
    wantsFire <- held IF gun.IsAutomatic() ELSE pressed

    IF finished OR fireCooldown > 0 OR NOT wantsFire OR NOT IsInsideFiringArea(x, y) THEN
        RETURN outcome
    END IF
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
    FOR p FROM 1 TO gun.pelletsPerShot:
        impactX <- x + RandomBetween(-spread, spread)
        impactY <- y + RandomBetween(-spread, spread)
        record  <- ResolveImpact(gun, impactX, impactY, outcome)
        outcome.pellets.Append(record)
    END FOR

    recoilBloom <- MIN(1.0, recoilBloom + gun.recoilPerShot)
    IF NOT infiniteAmmo AND ammoInMag == 0 THEN
        outcome.reloadStarted <- StartReload(gun)
    END IF
    RETURN outcome
END FUNCTION

FUNCTION Session.ResolveImpact(gun, x, y, outcome) -> ShotRecord:
    record <- ShotRecord(x, y, reactionTime = -1)
    hit <- NULL; nearest <- NULL; nearestDist <- +INFINITY

    // Reverse scan ensures topmost rendered target takes priority
    FOR i FROM 31 DOWN TO 0:
        t <- targets[i]
        IF NOT t.active THEN CONTINUE
        dist      <- HYPOT(x - t.x, y - t.y)
        headDist  <- HYPOT(x - t.x, y - (t.y - 1.52 * t.radius))
        effDist   <- MIN(dist, headDist)
        IF effDist < nearestDist THEN nearest <- t; nearestDist <- effDist

        IF NOT t.isHit THEN
            IF IsInsideHeadshotZone(t, x, y) THEN
                hit <- t; record.isHeadshot <- TRUE; record.ringScore <- 5; BREAK
            END IF
            IF dist <= t.radius THEN
                hit <- t; record.ringScore <- CalculateRingScore(dist, t.radius); BREAK
            END IF
        END IF
    END FOR

    IF hit != NULL THEN
        record.isHit           <- TRUE
        record.isBonus         <- hit.isBonus
        record.points          <- CalculatePoints(record.ringScore, hit.isBonus, gun.scoreMultiplier, record.isHeadshot)
        record.reactionTime    <- MAX(0.0, hit.maxLifetime - hit.timeRemaining)
        record.relX            <- x - hit.x
        record.relY            <- y - hit.y
        record.referenceRadius <- hit.radius

        hit.isHit <- TRUE; hit.isHeadshot <- record.isHeadshot
        hit.hitDisplayTimer <- 0.8; hit.hitX <- x; hit.hitY <- y

        hits <- hits + 1
        IF record.ringScore == 5 THEN bullseyes <- bullseyes + 1
        IF record.isHeadshot THEN headshots <- headshots + 1
        IF record.isBonus THEN bonusHits <- bonusHits + 1

        currentStreak <- currentStreak + 1
        bestStreak    <- MAX(bestStreak, currentStreak)
        fastestHit    <- record.reactionTime IF (fastestHit < 0 OR record.reactionTime < fastestHit) ELSE fastestHit
        totalPoints   <- totalPoints + record.points

        IF currentStreak > 0 AND (currentStreak MOD 5) == 0 THEN
            totalPoints <- totalPoints + 5
            outcome.streakMilestone    <- TRUE
            outcome.streakBonusAwarded <- outcome.streakBonusAwarded + 5
            outcome.pointsEarned       <- outcome.pointsEarned + 5
        END IF

        UpdateBestShotIndexIfHigherPointsOrFasterTie(shots.size(), record)
        Accumulate outcome fields (hitsInShot, pointsEarned, hitBonus, hitBullseye, hitHeadshot, hitCenter)
    ELSE
        misses        <- misses + 1
        currentStreak <- 0
        Record relative coordinates against nearest active target (or screen center if none)
        outcome.missesInShot <- outcome.missesInShot + 1
    END IF

    shotsFired <- shotsFired + 1
    shots.Append(record)
    RETURN record
END FUNCTION
```

---

### 4.6 Procedural PCM Audio Synthesizer & Polyphonic Mixer

```text
FUNCTION MakeGunshot(duration, bodyFreq, decay, lpAlpha, punchMix, metalFreq, seed) -> PCM16[]:
    N <- duration * 44100
    lp <- 0.0
    FOR i FROM 0 TO N - 1:
        t         <- i / 44100.0
        noise     <- XorshiftSigned(seed)                      // White noise in [-1, 1]
        lp        <- lp + lpAlpha * (noise - lp)               // 1-pole lowpass boom tail
        crackEnv  <- EXP(-t * 95.0)
        tailEnv   <- EXP(-t * decay)
        bodyEnv   <- EXP(-t * decay * 1.45)
        pitchDrop <- bodyFreq * EXP(-t * 18.0) + 38.0
        body      <- SIN(2*PI * pitchDrop * t) * bodyEnv
        metal     <- SIN(2*PI * metalFreq * t) * EXP(-t * 42.0) * 0.16 IF metalFreq > 0 ELSE 0
        raw       <- noise*crackEnv*0.85 + lp*tailEnv*0.85 + body*punchMix + metal
        pcm[i]    <- INT16(CLAMP(TANH(raw * 1.75) * 0.92, -1.0, 1.0) * 32000)
    END FOR
    RETURN pcm
END FUNCTION

PROCEDURE AudioEngine.Play(soundId, pitchJitter, volumeScale):
    IF NOT audioReady OR NOT sfxEnabled THEN RETURN
    slot <- slots[soundId]
    IF NOT slot.loaded THEN RETURN

    voice       <- slot.aliases[slot.cursor]                   // 4-voice polyphony ring buffer
    slot.cursor <- (slot.cursor + 1) MOD 4

    jitter <- XorshiftSigned(jitterRng) * pitchJitter
    SetSoundPitch(voice, 1.0 + jitter)
    SetSoundVolume(voice, CLAMP(slot.baseVolume * volumeScale * sfxVolume, 0.0, 1.0))
    PlaySound(voice)
END PROCEDURE
```

---

### 4.7 Instructor ANEEQ Reactive Coaching Engine

```text
PROCEDURE InstructorCoach.Say(message, mood, minHoldSeconds, force):
    IF NOT force AND holdTimer > 0.0 THEN RETURN
    this.message   <- message
    this.mood      <- mood
    holdTimer      <- minHoldSeconds
    typingProgress <- 0.0
    speakGlowTimer <- 2.2
    pendingCueSound <- TRUE
END PROCEDURE

PROCEDURE InstructorCoach.Update(dt, session, gun, traineeName):
    Decay holdTimer, speakGlowTimer, bonusCooldown, lowAmmoCooldown by dt
    Advance typingProgress toward 1.0 at 78 characters/second

    // Detect newly spawned moving bonus target (11s cooldown)
    activeBonuses <- CountActiveUnhitBonusTargets(session.Targets)
    IF activeBonuses > prevActiveBonuses AND bonusCooldown <= 0 THEN
        Say("Heads up! Gold BONUS x3 target moving...", Alert, 2.8, force=FALSE)
        bonusCooldown <- 11.0
    END IF
    prevActiveBonuses <- activeBonuses

    // Timed drill milestones (highest priority first)
    IF NOT session.IsFreePractice() THEN
        IF NOT announcedPass AND session.IsPassed() THEN
            announcedPass <- TRUE; Say("Qualification score cleared!", Proud, 3.4, force=TRUE)
        ELSE IF NOT announcedFiveSec AND session.TimeLeft() <= 5.0 THEN
            announcedFiveSec <- TRUE; Say("5 seconds left!", Alert, 3.0, force=TRUE)
        ELSE IF NOT announcedFifteenSec AND session.TimeLeft() <= 15.0 THEN
            announcedFifteenSec <- TRUE; Say remaining points needed or encourage score push (force=TRUE)
        ELSE IF NOT announcedHalfway AND session.Elapsed() >= duration * 0.5 THEN
            announcedHalfway <- TRUE; Say halfway accuracy feedback (force=FALSE)
        END IF
    END IF

    // Low magazine reminder (9s cooldown)
    IF NOT session.InfiniteAmmo() AND NOT session.IsReloading() AND lowAmmoCooldown <= 0 THEN
        threshold <- 1 IF gun.ammoCapacity <= 8 ELSE 2
        IF session.AmmoInMag() IN [1..threshold] THEN
            Say("Magazine's almost dry - press R or Right-Click to reload.", Alert, 2.4, force=FALSE)
            lowAmmoCooldown <- 9.0
        END IF
    END IF
END PROCEDURE

PROCEDURE InstructorCoach.OnShotFired(outcome, session, gun, traineeName):
    IF outcome.hitsInShot > 0 THEN
        consecutiveMisses <- 0
        IF outcome.streakMilestone THEN Say streak praise (Excited, force=TRUE)
        ELSE IF outcome.hitHeadshot THEN Say rotating headshot praise (Excited, force=FALSE)
        ELSE IF outcome.hitBonus THEN Say bonus tracking praise (Excited, force=FALSE)
        ELSE IF NOT announcedFirstHit THEN announcedFirstHit <- TRUE; Say first contact tip
        ELSE IF outcome.hitBullseye THEN Say rotating bullseye praise (Proud, force=FALSE)
    ELSE IF outcome.missesInShot > 0 THEN
        consecutiveMisses <- consecutiveMisses + 1
        IF consecutiveMisses == 3 THEN Say recoil/burst coaching (Encouraging, force=TRUE)
        ELSE IF consecutiveMisses == 6 THEN
            Say reticle discipline reminder (Alert, force=TRUE)
            consecutiveMisses <- 0
        END IF
    END IF
END PROCEDURE
```

---

### 4.8 Visual Effects & Shell Ejection Physics (`VfxManager`)

```text
PROCEDURE VfxManager.Update(dt):
    shakePixels    <- MAX(0, shakePixels - dt * 28.0)
    hitmarkerTimer <- MAX(0, hitmarkerTimer - dt)
    weaponKick     <- MAX(0, weaponKick - dt * 6.5)
    muzzleFlash    <- MAX(0, muzzleFlash - dt)

    FOR EACH p IN particles:
        p.life     <- p.life - dt
        p.vel.y    <- p.vel.y + p.gravity * dt
        p.pos      <- p.pos + p.vel * dt
        p.rotation <- p.rotation + p.spin * dt
    END FOR
    RemoveDead(particles)

    FOR EACH f IN popups:
        f.life  <- f.life - dt
        f.pos   <- f.pos + f.vel * dt
        f.vel.y <- f.vel.y * MAX(0.0, 1.0 - dt * 2.2)   // Smooth upward damping
    END FOR
    RemoveDead(popups)

    FOR EACH s IN shells:
        s.life  <- s.life - dt
        s.vel.y <- s.vel.y + 980.0 * dt                 // Gravity
        s.pos   <- s.pos + s.vel * dt
        s.angle <- s.angle + s.spin * dt
        IF NOT s.bounced AND s.pos.y >= 656.0 THEN      // Range bench bounce
            s.pos.y  <- 656.0
            s.vel.y  <- -s.vel.y * 0.42
            s.vel.x  <- s.vel.x * 0.72
            s.spin   <- s.spin * 0.65
            s.bounced <- TRUE
        END IF
    END FOR
    RemoveDead(shells)
END PROCEDURE
```

---

### 4.9 Windows Media Foundation MP4 Video Background Decoder

```text
FUNCTION VideoBackground.Open(path) -> BOOLEAN:
    IF NOT WINDOWS THEN RETURN FALSE
    Initialize COM (COINIT_MULTITHREADED) and Media Foundation (MFStartup)
    Create IMFSourceReader from UTF-16 path with MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING
    Select FIRST_VIDEO_STREAM only and set output subtype to MFVideoFormat_RGB32
    Read video width, height, FPS (frameDuration = 1 / CLAMP(fps, 10, 120)), and stride
    RETURN DecodeNextFrame(allowLoop = TRUE)
END FUNCTION

FUNCTION VideoBackground.Update(dt) -> BOOLEAN:
    IF NOT open OR dt <= 0 THEN RETURN FALSE
    accum <- accum + MIN(dt, 0.1)
    IF accum < frameDuration THEN RETURN FALSE
    accum <- accum - frameDuration
    IF accum > frameDuration THEN accum <- 0.0
    RETURN DecodeNextFrame(allowLoop = TRUE)
END FUNCTION

FUNCTION VideoBackground.DecodeNextFrame(allowLoop) -> BOOLEAN:
    ReadSample from FIRST_VIDEO_STREAM
    IF flag MF_SOURCE_READERF_ENDOFSTREAM AND allowLoop THEN
        Seek reader position back to timestamp 0
        Retry ReadSample once
    END IF
    Lock 2D or contiguous buffer -> swizzle BGRA (RGB32) scanlines to RGBA buffer (A = 255)
    RETURN TRUE on success
END FUNCTION
```

---

### 4.10 Evaluation Clipboard Animation & Statistical Shot Grouping

```text
PROCEDURE App.UpdateClipboard(input, dt):
    clipboardElapsed <- clipboardElapsed + dt
    IF clipboardElapsed < 4.0 AND (input.space OR input.clicked) THEN
        clipboardElapsed <- 4.0                           // Instant skip
    END IF

    IF clipboardElapsed IN [2.0 .. 3.3] THEN
        typed <- INT(180 * CLAMP((clipboardElapsed - 2.0) / 1.2, 0, 1))
        IF typed / 5 > lastTypedChars / 5 THEN audio.Play(TypewriterKey)
        lastTypedChars <- typed
    END IF

    IF NOT stampSoundPlayed AND clipboardElapsed >= 3.6 THEN
        stampSoundPlayed <- TRUE
        audio.Play(StampThud)
    END IF

    IF input.mute OR (clipboardElapsed >= 4.0 AND Clicked(Tab3)) THEN ToggleMusicMute(); SaveProgress()
    IF clipboardElapsed >= 4.0 THEN
        IF input.retry  OR Clicked(Tab0) THEN StartSession()
        ELSE IF input.next   OR Clicked(Tab1) THEN ChangeState(GunVault)
        ELSE IF input.escape OR Clicked(Tab2) THEN ChangeState(EndingScreen)
    END IF
END PROCEDURE

PROCEDURE DrawTargetSheetGrouping(shots, shownCount, useSilhouette):
    // Normalize every shot onto the clipboard target sheet coordinate frame
    mean <- (0, 0)
    FOR i FROM 0 TO shownCount - 1:
        pt   <- ShotOnPaper(shots[i], useSilhouette)
        mean <- mean + pt / shownCount
    END FOR

    // Compute 2-sigma RMS grouping radius around mean point of impact
    sqDistSum <- 0
    FOR i FROM 0 TO shownCount - 1:
        pt        <- ShotOnPaper(shots[i], useSilhouette)
        sqDistSum <- sqDistSum + (pt.x - mean.x)^2 + (pt.y - mean.y)^2
    END FOR
    rmsRadius <- MAX(12.0, SQRT(sqDistSum / shownCount) * 2.0)
    Clamp rmsRadius inside paper sheet bounds

    DrawDashedCircle(mean, rmsRadius)                     // Shot group spread
    DrawArrow(bullseyeCenter, mean)                       // Aiming bias vector
    IF clipboardElapsed >= 3.2 AND bestShotIndex EXISTS THEN
        Highlight best shot with red pencil ring & callout (+pts / HEADSHOT or ring / reactionTime)
    END IF
END PROCEDURE
```

---

### 4.11 Persistent Run History & Configuration Serialization

```text
PROCEDURE RunHistory.Append(score):
    isNewBest <- (score > personalBestScore)
    IF isNewBest THEN personalBestScore <- score
    IF count < 5 THEN
        scores[count++] <- score
    ELSE
        Shift scores[1..4] left into scores[0..3]
        scores[4] <- score
    END IF
    totalRunsCompleted <- totalRunsCompleted + 1
END PROCEDURE

FUNCTION RunHistory.SaveToFile(path, lastPlayerName, musicMuted, sfxEnabled,
                               masterVol, musicVol, sfxVol, infiniteAmmo) -> BOOLEAN:
    Open file at path with truncate mode
    Write key=value lines for personal_best, total_runs, count, comma-separated scores,
          player_name (empty string for fresh sessions), music_muted, sfx_enabled,
          clamped master_volume, music_volume, sfx_volume, infinite_ammo
    RETURN file stream good()
END FUNCTION
```

---

## 5. Evolution & Development History of the Game

*(Reconstructed from Git commit history `7686d8e..f8059d2`, uncommitted working-tree changes, repository notices, and project session logs.)*

### 5.1 High-Level Evolution Roadmap

```mermaid
flowchart LR
    P0["Phase 0: C99 Prototype Baseline (Procedural Shapes & Core Rules)"] --> P1["Phase 1: C++20 RAII Overhaul (7686d8e - 5,565 LOC, 19 SFX, 6 Guns, Coach, Video)"]
    P1 --> P2["Phase 2: Audio-Visual Atmosphere (d6c7849..741eeec - Soundtracks & 8s MP4 Loop)"]
    P2 --> P3["Phase 3: IDE & Tactical Armory (f836445 - VS Build & Gun Vault Backdrop)"]
    P3 --> P4["Phase 4: Identity, Badges & Stamps (f8059d2 - Brand, Avatar, 3D Medallions)"]
    P4 --> P5["Phase 5: Silhouette Headshots & UX Polish (Working Tree - target_sprite, Select All, F-key, Privacy Fix)"]
```

---

### 5.2 Chronological Development Log (Git + Session Progress)

| Phase | Date / Time (PKT) | Source / Commit | Key Additions & Architectural Progress |
| :-: | :--- | :--- | :--- |
| **Phase 0** | Pre-Dec 8, 2026 | Prototype Baseline *(documented in `README.md`, `THIRD_PARTY_NOTICES.md`, `assets/README.md`)* | Original **C99 prototype** implementing the 5-ring abstract shooting range concept, supplied layout specification, procedural raylib shapes (no external artwork/audio required), basic evaluation flow, and project credit to **Muhammad Aneeq Khan**. |
| **Phase 1** | Dec 8–9, 2026 *(Dec 9, 00:10)* | Session *"Game Development Feature Companion"* & *"Code Line Count Calculation"* → Commit `7686d8e` | **Complete C++20 Enhanced Edition Rewrite** (`37 files`, `+5,565` lines): Introduced RAII architecture (`sr::Session`, `sr::RunHistory`, `sr::AudioEngine`, `sr::InstructorCoach`, `sr::VfxManager`, `sr::VideoBackground`, `sr::App`), **19 procedural 16-bit PCM SFX**, **4 drill modes**, tactical reload & recoil bloom, **6 custom gun PNG models** (`assets/guns/`), **Instructor ANEEQ** hero portrait & reactive live coach, **Settings gear & interactive modal**, native Windows Media Foundation MP4 background player, 96px trilinear Barlow fonts, persistent `shooting_range_save.cfg`, and `range_tests` CTest suite. |
| **Phase 2a** | Dec 9, 2026 `00:18` | Commit `d6c7849` | Bundled `assets/gta6_theme.mp3` (`3.60 MB`) directly into the repository and updated `.gitignore` so the Evaluation Clipboard results soundtrack ships out-of-the-box. |
| **Phase 2b** | Dec 9, 2026 `00:23` | Commit `f976a20` | Rewrote `README.md` (`+62/-18` lines) to document Instructor ANEEQ, all 6 custom gun models, 4 drill modes, the Settings window, dual music tracks, and updated keyboard controls. |
| **Phase 2c** | Dec 9, 2026 `00:50` | Commit `b93372e` | Upgraded the Main Menu & Armory soundtrack (`assets/menu_theme.mp3`, `401 KB → 1.84 MB`) for richer, higher-fidelity menu ambiance. |
| **Phase 2d** | Dec 9, 2026 `01:19` | Commit `741eeec` | Replaced `assets/menu_bg.mp4` (`1.16 MB → 3.15 MB`) with a seamless **8-second ping-pong 1080p loop** to eliminate visual jump cuts when the menu video wraps around. |
| **Phase 3** | Dec 9, 2026 `10:03 – 17:52` | Sessions *"Run Build From Visual Studio"* & *"Understanding C++ HPP Files"* → Commit `f836445` | Configured Visual Studio native CMake workflow (`.vs/`), reviewed header/source modularization, and added a dedicated **tactical armory backdrop** (`assets/gun_vault_bg.png`) to the Gun Vault screen with aspect-preserving cropping, atmospheric edge scrims, and translucent weapon cards (`+46/-2` LOC). |
| **Phase 4** | Dec 9, 2026 `20:41 – 21:22` | Session *"UI Text Updates and Changes"* → Commit `f8059d2` | **Branding & Visual Polish Pass** (`11 files`, `+229/-45` LOC): Updated Main Menu header to **`FOCP END SEMESTER PROJECT`**, title to **`SHOOTING RANGE SIMULATOR GAME`**, and copyright footer to `© Copyright Reserved By Respective Owner Muhammad Aneeq Khan.`; added dual top emblems (`club_logo.png` + `aneeq_logo.png`), custom circular `instructor_avatar.png` inside all coach banners, textured `stamp_passed.png` & `stamp_try_again.png` rubber stamps, and three **3D vertical-spinning metallic medallions** (`club_logo.png`, `unit_badge.png`, `force_badge.png`) along the left edge of the Evaluation Clipboard. |
| **Phase 5** | Dec 10, 2026 `11:05 – Present` | Sessions *"Fixing Game Bugs And Persistence"* & *"Select All Terms Feature"* → **Current Working Tree** *(10 modified files, `+315/-70` LOC + `assets/target_sprite.png`)* | **Precision Combat Upgrade & UX Fixes**: <br>1. Added **`F`** hotkey on Main Menu for instant borderless fullscreen toggle.<br>2. Fixed trainee username persistence bug — `playerName_` now clears cleanly on startup and is never saved/re-populated across sessions.<br>3. Added one-click **`SELECT ALL` / `DESELECT ALL`** button (mouse + Tab/Space/Enter accessible) to the Terms & Conditions checklist.<br>4. Upgraded targets to **`assets/target_sprite.png`** tactical silhouettes across the Range, How to Play, and Clipboard shot replay, engineered **elliptical Headshot Zone (`×2`) scoring** stacking with `×3` bonus and weapon multipliers, added `HEADSHOT! x2` / `HEADSHOT x3!` popups & Instructor ANEEQ headshot callouts, and expanded `tests/test_range.cpp` with headshot unit tests (`+27` lines). |

---

### 5.3 Quantitative Milestone Progression

| Metric | Phase 0 (C99 Prototype) | Phase 1 (`7686d8e`) | Phase 4 (`f8059d2`) | Phase 5 (Current Working Tree) |
| :--- | :-: | :-: | :-: | :-: |
| **Language & Paradigm** | Procedural C99 | Modular C++20 (RAII) | Modular C++20 (RAII) | Modular C++20 (RAII) |
| **C++ Source + Header + Test LOC** | Single-file prototype | `5,249` LOC | `5,477` LOC | **`5,722` LOC** |
| **Custom Visual Assets (`.png`/`.mp4`)** | `0` *(procedural shapes)* | `10` | `17` | **`18`** *(+ `target_sprite.png`)* |
| **Audio Assets & Procedural SFX** | Optional 1 MP3, silent SFX | 1 MP3 + 19 PCM SFX | 2 MP3 + 19 PCM SFX | **2 MP3 + 19 PCM SFX** |
| **Hitbox Zones** | 5 concentric torso rings | 5 concentric torso rings | 5 concentric torso rings | **5 Torso Rings + Elliptical Headshot (`×2`)** |
| **Drill Modes** | Evaluation / Free Practice | 4 Drills | 4 Drills | **4 Drills** |
| **Unit Test Suite (`test_range.cpp`)** | Basic checks | `79` LOC | `79` LOC | **`106` LOC** *(includes Headshot geometry tests)* |

---

### 5.4 Key Engineering Refinements & Bug Fixes

1. **Zero-Dependency Native MP4 Playback**: Instead of bundling heavy FFmpeg DLLs, `src/video_bg.cpp` directly leverages Windows Media Foundation (`IMFSourceReader`) behind a clean PIMPL header (`include/video_bg.hpp`), keeping the Windows executable self-contained while compiling cleanly on Linux/macOS with an automatic slate-grid fallback.
2. **True Native-Resolution Crispness**: Switched from low-resolution offscreen render textures to direct native-resolution rendering through `Camera2D`, pairing `4× MSAA` with `96px` trilinear-mipmapped font atlases and mipmapped sprites so text and emblems remain razor-sharp in borderless fullscreen on 1080p/1440p/4K displays.
3. **Trainee Name Privacy & Multi-User Cleanliness**: Resolved a persistence issue where the previous player's name was reloaded from `shooting_range_save.cfg` on subsequent launches; `App::Init()` and `App::SaveProgress()` now preserve audio/gameplay preferences and run history while leaving trainee names fresh for each session.
4. **Terms Checklist Usability (`SELECT ALL`)**: Reduced onboarding friction by adding a single-click and keyboard-focusable `SELECT ALL` / `DESELECT ALL` toggle (`kTermsFocusSelectAll`) that automatically shifts keyboard focus straight into the `Trainee Name` input box once all 5 acknowledgments are accepted.
5. **Tactical Silhouette Calibration & Headshot Math**: Calibrated sprite anchor ratios (`kTargetAnchorX = 0.503`, `kTargetAnchorY = 0.649`, `kTargetHeightScale = 2.85`) consistently across both live range rendering (`src/screens.cpp`) and clipboard shot replay (`src/clipboard.cpp`), ensuring visual bullet holes, torso ring radii, and elliptical headshot coordinates align to sub-pixel accuracy.

---

*End of Technical Specification & Project Documentation — **SHOOTING RANGE SIMULATOR GAME** by Muhammad Aneeq Khan.*
