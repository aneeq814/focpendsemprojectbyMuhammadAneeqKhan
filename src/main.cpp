#include "app.hpp"

#include <algorithm>
#include <iostream>
#include <string>

namespace {
Rectangle ComputeViewport(int winW, int winH) {
    const float targetAspect = static_cast<float>(sr::kScreenWidth) / static_cast<float>(sr::kScreenHeight);
    const float winAspect = static_cast<float>(winW) / static_cast<float>(std::max(1, winH));
    if (winAspect > targetAspect) {
        const float h = static_cast<float>(winH);
        const float w = h * targetAspect;
        return {(static_cast<float>(winW) - w) * 0.5f, 0.0f, w, h};
    }
    const float w = static_cast<float>(winW);
    const float h = w / targetAspect;
    return {0.0f, (static_cast<float>(winH) - h) * 0.5f, w, h};
}
}  // namespace

int main(int argc, char** argv) {
    std::string musicPath;
    bool noAudio = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--no-audio") {
            noAudio = true;
        } else if (arg == "--music" && i + 1 < argc) {
            musicPath = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [--music path/to/theme.mp3] [--no-audio]\n";
            return 0;
        }
    }

    SetTraceLogLevel(LOG_WARNING);
    unsigned int windowFlags = FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT;
#if defined(__APPLE__)
    windowFlags |= FLAG_WINDOW_HIGHDPI;
#endif
    SetConfigFlags(windowFlags);
    InitWindow(sr::kScreenWidth, sr::kScreenHeight,
               "Virtual Firearm Pre-Screening & Shooting Range Simulator (C++20)");
    if (!IsWindowReady()) {
        std::cerr << "Could not open a graphics window.\n";
        return 1;
    }

    SetExitKey(KEY_NULL);
    SetTargetFPS(sr::kTargetFps);
    HideCursor();

    sr::App app;
    app.Init(noAudio, musicPath);

    while (!WindowShouldClose() && !app.ShouldExit()) {
        const Rectangle viewport = ComputeViewport(GetScreenWidth(), GetScreenHeight());
        const sr::Input input = app.PollInput(viewport);
        if (input.toggleFullscreen) app.ToggleFullscreenMode();
        app.Update(input, GetFrameTime());

        BeginDrawing();
        ClearBackground(BLACK);
        app.Draw(viewport);
        EndDrawing();
    }

    app.Shutdown();
    ShowCursor();
    CloseWindow();
    return 0;
}
