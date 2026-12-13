#pragma once

#include <string>

namespace sr {

struct VideoBgImpl;

class VideoBackground {
public:
    VideoBackground();
    ~VideoBackground();

    bool Open(const std::string& path);
    void Close();
    bool Update(float dt);

    bool IsOpen() const;
    int Width() const;
    int Height() const;
    const unsigned char* FrameRgba() const;

private:
    VideoBgImpl* impl_;
};

}  // namespace sr
