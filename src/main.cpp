#include "app.hpp"

#include <iostream>
#include <string>

namespace {
Rectangle ComputeViewport(int winW, int winH) {
    float targetAspect = static_cast<float>(sr::kScreenWidth) / static_cast<float>(sr::kScreenHeight);
    float winAspect = static_cast<float>(winW) / ((winH > 1) ? static_cast<float>(winH) : 1.0f);
    if (winAspect > targetAspect) {
        float w = static_cast<float>(winH) * targetAspect;
        return {(static_cast<float>(winW) - w) * 0.5f, 0.0f, w, static_cast<float>(winH)};
    }
    float h = static_cast<float>(winW) / targetAspect;
    return {0.0f, (static_cast<float>(winH) - h) * 0.5f, static_cast<float>(winW), h};
}
}  // namespace

int main(int argc, char** argv) {
    std::string musicPath;
    bool noAudio = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-audio") noAudio = true;
        else if (arg == "--music" && i + 1 < argc) musicPath = argv[++i];
        else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [--music path/to/theme.mp3] [--no-audio]\n";
            return 0;
        }
    }

    SetTraceLogLevel(LOG_WARNING);
    unsigned int flags = FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT;
#if defined(__APPLE__)
    flags |= FLAG_WINDOW_HIGHDPI;
#endif
    SetConfigFlags(flags);
    InitWindow(sr::kScreenWidth, sr::kScreenHeight, "Virtual Firearm Pre-Screening & Shooting Range Simulator (C++20)");
    if (!IsWindowReady()) { std::cerr << "Could not open a graphics window.\n"; return 1; }

    SetExitKey(KEY_NULL);
    SetTargetFPS(sr::kTargetFps);
    HideCursor();

    sr::App app;
    app.Init(noAudio, musicPath);
    while (!WindowShouldClose() && !app.ShouldExit()) {
        Rectangle viewport = ComputeViewport(GetScreenWidth(), GetScreenHeight());
        sr::Input input = app.PollInput(viewport);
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
