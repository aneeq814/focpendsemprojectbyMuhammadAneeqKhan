#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace sr {

class VideoBackground {
public:
    VideoBackground();
    ~VideoBackground();

    VideoBackground(const VideoBackground&) = delete;
    VideoBackground& operator=(const VideoBackground&) = delete;

    bool Open(const std::string& path);
    void Close();

    // Advances playback by dt seconds. Returns true when a new RGBA frame was decoded.
    bool Update(float dt);

    [[nodiscard]] bool IsOpen() const noexcept;
    [[nodiscard]] int Width() const noexcept;
    [[nodiscard]] int Height() const noexcept;
    [[nodiscard]] const std::uint8_t* FrameRgba() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace sr
