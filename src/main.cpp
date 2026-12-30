// ============================================================================
// main.cpp — Program Entry Point and Main Game Loop
// ============================================================================
// This file is where the C++ program starts executing (`main()`).
// Its job is deliberately small and straightforward:
//   1. Read any optional command-line flags (--music, --no-audio, --help).
//   2. Create the resizable raylib graphics window (1280x720 default).
//   3. Initialize our App controller (`sr::App`).
//   4. Run the main frame loop (~60 times per second):
//        - Calculate the centered 16:9 viewport (letterboxed if resized)
//        - Poll mouse and keyboard input
//        - Update game logic and animations
//        - Draw the active screen
//   5. Cleanly shut down audio, textures, and the window when exiting.
// ============================================================================

#include "app.hpp"

#include <iostream>
#include <string>

namespace {

// ----------------------------------------------------------------------------
// ComputeViewport — Fit a 16:9 Virtual Canvas Inside Any Window Size
// ----------------------------------------------------------------------------
// Even if the player resizes the window to an ultrawide or square shape,
// the game always draws onto a crisp 16:9 rectangle (1280x720 logical units)
// centered inside the window with black letterbox/pillarbox bars around it.
Rectangle ComputeViewport(int windowWidth, int windowHeight) {
    float targetAspect = static_cast<float>(sr::kScreenWidth) / static_cast<float>(sr::kScreenHeight);

    // Guard against dividing by zero if the window is minimized to 0 pixels tall
    float safeWindowHeight = 1.0f;
    if (windowHeight > 1) {
        safeWindowHeight = static_cast<float>(windowHeight);
    }

    float windowAspect = static_cast<float>(windowWidth) / safeWindowHeight;

    // Case 1: Window is wider than 16:9 -> add black bars on the left and right
    if (windowAspect > targetAspect) {
        float viewportWidth = static_cast<float>(windowHeight) * targetAspect;
        float offsetX = (static_cast<float>(windowWidth) - viewportWidth) * 0.5f;
        return {offsetX, 0.0f, viewportWidth, static_cast<float>(windowHeight)};
    }

    // Case 2: Window is taller than 16:9 -> add black bars on the top and bottom
    float viewportHeight = static_cast<float>(windowWidth) / targetAspect;
    float offsetY = (static_cast<float>(windowHeight) - viewportHeight) * 0.5f;
    return {0.0f, offsetY, static_cast<float>(windowWidth), viewportHeight};
}

}  // namespace

// ============================================================================
// main — Application Entry Point
// ============================================================================
int main(int argc, char** argv) {
    // ------------------------------------------------------------------------
    // Step 1: Parse optional command-line arguments
    // ------------------------------------------------------------------------
    std::string musicPath;
    bool noAudio = false;

    for (int i = 1; i < argc; ++i) {
        std::string argument = argv[i];

        if (argument == "--no-audio") {
            noAudio = true;
        } else if (argument == "--music" && i + 1 < argc) {
            i = i + 1;
            musicPath = argv[i];
        } else if (argument == "--help" || argument == "-h") {
            std::cout << "Usage: " << argv[0] << " [--music path/to/theme.mp3] [--no-audio]\n";
            return 0;
        }
    }

    // ------------------------------------------------------------------------
    // Step 2: Configure and open the raylib window
    // ------------------------------------------------------------------------
    // Hide verbose raylib startup logs; only print warnings and errors
    SetTraceLogLevel(LOG_WARNING);

    unsigned int windowFlags = FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT;
#if defined(__APPLE__)
    windowFlags |= FLAG_WINDOW_HIGHDPI;
#endif
    SetConfigFlags(windowFlags);

    InitWindow(sr::kScreenWidth,
               sr::kScreenHeight,
               "Virtual Firearm Pre-Screening & Shooting Range Simulator (C++20)");

    if (!IsWindowReady()) {
        std::cerr << "Could not open a graphics window.\n";
        return 1;
    }

    // Disable raylib's built-in "Escape closes the whole window" behavior
    // so our game can use Escape to go back or open the Pause menu instead.
    SetExitKey(KEY_NULL);
    SetTargetFPS(sr::kTargetFps);

    // Hide the operating system cursor because the game draws its own crosshair
    HideCursor();

    // ------------------------------------------------------------------------
    // Step 3: Initialize the App controller (loads fonts, images, save data, audio)
    // ------------------------------------------------------------------------
    sr::App app;
    app.Init(noAudio, musicPath);

    // ------------------------------------------------------------------------
    // Step 4: Main Game Loop (runs once per frame until the player quits)
    // ------------------------------------------------------------------------
    while (!WindowShouldClose() && !app.ShouldExit()) {
        // Compute where our 1280x720 virtual screen sits inside the actual window
        Rectangle viewport = ComputeViewport(GetScreenWidth(), GetScreenHeight());

        // Read mouse and keyboard actions for this frame
        sr::Input input = app.PollInput(viewport);
        if (input.toggleFullscreen) {
            app.ToggleFullscreenMode();
        }

        // Advance timers, targets, physics, audio, and UI state
        float deltaSeconds = GetFrameTime();
        app.Update(input, deltaSeconds);

        // Render the current frame to the window
        BeginDrawing();
        ClearBackground(BLACK);
        app.Draw(viewport);
        EndDrawing();
    }

    // ------------------------------------------------------------------------
    // Step 5: Clean up resources and close the window
    // ------------------------------------------------------------------------
    app.Shutdown();
    ShowCursor();
    CloseWindow();
    return 0;
}
