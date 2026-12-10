# Shooting Range Simulator (C++20 Enhanced Edition)

A desktop **C++20 / raylib 5.5 / CMake** tactical shooting range simulator and virtual firearm pre-screening game — evolved from an original C99 prototype into a modern C++20 edition.

**Developed by:** Muhammad Aneeq Khan (A proud NUSTIAN)(**Aneeq's Shooting Club**)

---

## Key Features

- **Instructor ANEEQ (Live Range Officer & Coach)**
  - Featured in a framed Main Menu hero portrait (`assets/instructor_aneeq.png`) alongside the rotating **Aneeq's Shooting Club** emblem (`assets/club_logo.png`).
  - Guides the trainee step-by-step across the **Terms & Name** acknowledgment screen, **Armory (Gun Vault)** weapon selection, live **Shooting Range** firing line (reactive callouts for bullseyes, moving gold **BONUS x3** targets, low ammo, reload prompts, recoil control, 5-hit streaks, qualification pass, and 15s/5s warnings), and signs the final **Evaluation Clipboard** with a personalized debrief note.
- **Native-Resolution Tactical Visuals & Animated Menu Background**
  - Direct native-resolution rendering with **4× MSAA**, **VSync**, crisp 96px trilinear-mipmapped **Barlow Semi Condensed** typography, and edge-to-edge borderless fullscreen (`F` on Main Menu, `F11`, or `Alt+Enter`).
  - Looping 1080p **MP4 video background** on the Main Menu (`assets/menu_bg.mp4`), decoded natively on Windows via **Windows Media Foundation** with zero external DLLs.
  - Overhead spotlight cones, pulley rails, bouncing brass shells, paper/bullseye burst particles, floating score popups, hitmarkers, screen shake, and an interactive **Range Officer's Clipboard** reveal (`Space` or Click to skip) with a rotating club emblem and target seal.
- **6 Custom Gun Models** (`assets/guns/`)
  - **P9 Sidearm** — Semi-automatic (`BALANCED`, 15 rds, 1.0× score)
  - **SMG-9** — Automatic (`HIGH ROF`, 32 rds, 1.0× score)
  - **AR-7 Carbine** — Automatic (`VERSATILE`, 30 rds, 1.1× score)
  - **SG-12 Scatter** — Semi-automatic (`SCATTER x5`, 8 rds, 5 pellets/shot, 1.1× score)
  - **MK-2 DMR** — Semi-automatic (`MARKSMAN 2x`, 10 rds, 2.0× score)
  - **JF-40 Revolver** — Semi-automatic (`MAGNUM 2.5x`, 6 rds, 2.5× score)
  - Each weapon features unique recoil bloom, magazine capacity, reload timing, acoustic profile, realistic recoil kick, and barrel-aligned muzzle flash.
- **4 Drill Modes**
  - **Standard Evaluation** — 60 seconds, 1,000 pts to pass
  - **Rapid Drill** — 60 seconds high-tempo sprint, 400 pts to pass
  - **Precision Gauntlet** — 90 seconds compact targets, 700 pts to pass
  - **Free Practice** — Untimed open bay with live `1–6` weapon switching
- **Interactive Game Settings Window & Persistent Save**
  - Click the spinning **Settings** gear icon (`assets/settings_icon.png`) in the top-right of the Main Menu to adjust **Master Volume**, **Music Volume**, and **Sound Effects (SFX) Volume** via sliders or `[-]`/`[+]` buttons, toggle **Music**, **SFX**, **Fullscreen/Windowed**, and **Infinite Ammo / Tactical Reload**, or reset defaults.
  - Automatically saves personal best, run history, and audio/gameplay settings to `shooting_range_save.cfg`.
- **Dual Music Tracks & Procedural Audio Engine**
  - Seamless background music (`assets/menu_theme.mp3`) across the Main Menu, How to Play, Acknowledgment, and Armory screens (with on-screen enable/disable toggles).
  - End-of-session results soundtrack (`assets/gta6_theme.mp3`) on the Evaluation Clipboard.
  - 19 synthesized 16-bit PCM sound effects (unique gunshots for all 6 weapons, bullseye bells, bonus chimes, dry-fire clicks, reloads, streak arpeggios, countdown ticks, typewriter keys, and stamp thud).

---

## Project Architecture

| Directory | Contents |
| --- | --- |
| `include/`, `src/` | Modern C++20 RAII architecture (`sr::Session`, `sr::RunHistory`, `sr::AudioEngine`, `sr::InstructorCoach`, `sr::VfxManager`, `sr::VideoBackground`, `sr::App`) |
| `assets/` | Bundled fonts, custom gun sprites (`assets/guns/`), Instructor ANEEQ portrait, club logo, settings gear icon, menu MP4 background, and audio tracks |
| `tests/` | Display-independent rule & scoring unit tests (`range_tests`) |

---

## Build & Run

### Windows (Visual Studio + CMake)
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
.\build\bin\shooting_range.exe
```

### Linux / macOS
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
./build/bin/shooting_range
```
*(Note: The MP4 Main Menu background uses Windows Media Foundation on Windows and automatically falls back to the tactical slate grid background on Linux/macOS.)*

---

## Controls

| Input | Action |
| --- | --- |
| **Left Click / Hold** | Fire (semi-auto / automatic) |
| **R / Right Click** | Tactical reload |
| **1–6** | Browse weapons in Armory / live-switch in Free Practice |
| **P / Esc** | Pause menu during range session / close Settings or go back |
| **Enter** | Finish Free Practice / activate focused menu button |
| **F (Main Menu) / F11 / Alt+Enter** | Toggle native-resolution borderless fullscreen |
| **M** | Mute / unmute music |
| **V** | Enable / disable synthesized sound effects |
| **Space / Click (Clipboard)** | Skip straight to the final scorecard reveal |
