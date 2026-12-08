# Shooting Range Simulator (C++20 Enhanced Edition)

A complete **C++20 / raylib 5.5 / CMake** desktop game converted and enhanced from the original C99 prototype.
Project credit: **Muhammad Aneeq Khan**.

## Highlights
- **Modern C++20 Architecture**: RAII classes (`sr::Session`, `sr::RunHistory`, `sr::AudioEngine`, `sr::VfxManager`, `sr::App`), `std::vector`, `std::array`, `std::optional`, `std::string_view`, and scoped `enum class` types.
- **Procedural Audio Engine**: 19 synthesized 16-bit PCM sound effects (unique acoustics for all 6 weapons, bullseye bells, bonus chimes, dry-fire clicks, reloads, streak arpeggios, countdown ticks, typewriter keys, and rubber stamp thud) plus optional `assets/gta6_theme.mp3` results music.
- **Enhanced Gameplay**: Real magazine capacities & tactical reload (`R` or Right-Click, plus optional Infinite Ammo toggle), dynamic recoil bloom & crosshair feedback, 4 drill modes (Standard Evaluation 60s, Rapid Drill 60s, Precision Gauntlet 90s, Free Practice with `1-6` weapon switching), 5-hit streak bonuses, Pause menu (`P`/`Esc`), and persistent personal-best / settings saving (`shooting_range_save.cfg`).
- **Upgraded Tactical GUI**: Resizable & Fullscreen (`F11`) letterboxed 1280x720 scaling, overhead spotlight cones & pulley rails, bouncing brass shells, paper/bullseye burst particles, floating score popups, hitmarkers, screen shake, detailed vector weapon art, and interactive clipboard reveal (`Space` or Click to skip).

## Build & Run

### Windows (Visual Studio 2022)
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\bin\shooting_range.exe
```

### Linux / macOS
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
./build/bin/shooting_range
```

## Controls
- **Left Click / Hold**: Fire (semi-auto / automatic)
- **R / Right Click**: Reload
- **1-6**: Browse weapons in Vault / live-switch in Free Practice
- **P / Esc**: Pause menu during active range session
- **Enter**: Finish Free Practice / activate focused menu button
- **F11**: Toggle Fullscreen
- **V**: Toggle synthesized sound effects
- **M**: Mute/unmute optional results music (`assets/gta6_theme.mp3`)
- **Space / Click (Clipboard)**: Skip straight to the final scorecard
