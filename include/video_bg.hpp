// ============================================================================
// video_bg.hpp — Looping MP4 Background Video Decoder
// ============================================================================
// This header declares VideoBackground, which plays the looping MP4 video
// behind the Main Menu. The Windows-specific decoding details are hidden
// inside VideoBgImpl (defined in src/video_bg.cpp) so the rest of the project
// doesn't need to include bulky Windows headers.
// ============================================================================

#pragma once

#include <string>

namespace sr {

// Forward declaration: the actual Windows Media Foundation fields live in video_bg.cpp
struct VideoBgImpl;

class VideoBackground {
public:
    VideoBackground();
    ~VideoBackground();

    bool Open(const std::string& path);
    void Close();
    bool Update(float deltaSeconds);

    bool IsOpen() const;
    int Width() const;
    int Height() const;
    const unsigned char* FrameRgba() const;

private:
    VideoBgImpl* impl_;
};

}  // namespace sr
