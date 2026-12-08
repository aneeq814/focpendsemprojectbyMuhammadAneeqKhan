#include "video_bg.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <propvarutil.h>
#endif

namespace sr {

struct VideoBackground::Impl {
    bool open = false;
    int width = 0;
    int height = 0;
    float frameDuration = 1.0f / 30.0f;
    float accum = 0.0f;
    std::vector<std::uint8_t> rgba;

#if defined(_WIN32)
    bool comOwned = false;
    bool mfStarted = false;
    IMFSourceReader* reader = nullptr;
    LONG defaultStride = 0;

    bool DecodeNextFrame(bool allowLoop) {
        if (reader == nullptr) return false;

        for (int attempt = 0; attempt < 8; ++attempt) {
            DWORD streamIndex = 0;
            DWORD flags = 0;
            LONGLONG timestamp = 0;
            IMFSample* sample = nullptr;
            const HRESULT hr = reader->ReadSample(
                static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM),
                0, &streamIndex, &flags, &timestamp, &sample);
            if (FAILED(hr)) {
                if (sample != nullptr) sample->Release();
                return false;
            }

            if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) {
                if (sample != nullptr) sample->Release();
                if (!allowLoop) return false;
                PROPVARIANT pos;
                PropVariantInit(&pos);
                pos.vt = VT_I8;
                pos.hVal.QuadPart = 0;
                const HRESULT seekHr = reader->SetCurrentPosition(GUID_NULL, pos);
                PropVariantClear(&pos);
                if (FAILED(seekHr)) return false;
                allowLoop = false;
                continue;
            }

            if ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0) {
                UpdateMediaFormat();
            }

            if (sample == nullptr) continue;

            IMFMediaBuffer* buffer = nullptr;
            const HRESULT bufHr = sample->ConvertToContiguousBuffer(&buffer);
            sample->Release();
            if (FAILED(bufHr) || buffer == nullptr) continue;

            bool copied = false;
            IMF2DBuffer* buf2d = nullptr;
            if (SUCCEEDED(buffer->QueryInterface(IID_PPV_ARGS(&buf2d))) && buf2d != nullptr) {
                BYTE* scanline0 = nullptr;
                LONG pitch = 0;
                if (SUCCEEDED(buf2d->Lock2D(&scanline0, &pitch)) && scanline0 != nullptr) {
                    CopyRgb32ToRgba(scanline0, pitch);
                    buf2d->Unlock2D();
                    copied = true;
                }
                buf2d->Release();
            } else {
                BYTE* data = nullptr;
                DWORD maxLen = 0;
                DWORD curLen = 0;
                if (SUCCEEDED(buffer->Lock(&data, &maxLen, &curLen)) && data != nullptr) {
                    const LONG stride = defaultStride != 0 ? defaultStride : width * 4;
                    const BYTE* start = stride < 0
                        ? data + static_cast<std::ptrdiff_t>(height - 1) * (-stride)
                        : data;
                    CopyRgb32ToRgba(start, stride);
                    buffer->Unlock();
                    copied = true;
                }
            }
            buffer->Release();
            if (copied) return true;
        }
        return false;
    }

    void CopyRgb32ToRgba(const BYTE* scanline0, LONG pitch) {
        if (width <= 0 || height <= 0) return;
        rgba.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u);
        for (int y = 0; y < height; ++y) {
            const BYTE* src = scanline0 + static_cast<std::ptrdiff_t>(y) * pitch;
            std::uint8_t* dst = rgba.data() +
                                static_cast<std::size_t>(y) * static_cast<std::size_t>(width) * 4u;
            for (int x = 0; x < width; ++x) {
                const std::size_t idx = static_cast<std::size_t>(x) * 4u;
                dst[idx + 0] = src[idx + 2];  // R
                dst[idx + 1] = src[idx + 1];  // G
                dst[idx + 2] = src[idx + 0];  // B
                dst[idx + 3] = 255u;          // A
            }
        }
    }

    bool UpdateMediaFormat() {
        if (reader == nullptr) return false;
        IMFMediaType* currentType = nullptr;
        if (FAILED(reader->GetCurrentMediaType(
                static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), &currentType)) ||
            currentType == nullptr) {
            return false;
        }

        UINT32 w = 0;
        UINT32 h = 0;
        if (SUCCEEDED(MFGetAttributeSize(currentType, MF_MT_FRAME_SIZE, &w, &h)) && w > 0 && h > 0) {
            width = static_cast<int>(w);
            height = static_cast<int>(h);
        }

        UINT32 fpsNum = 30;
        UINT32 fpsDen = 1;
        if (SUCCEEDED(MFGetAttributeRatio(currentType, MF_MT_FRAME_RATE, &fpsNum, &fpsDen)) &&
            fpsNum > 0 && fpsDen > 0) {
            const float fps = static_cast<float>(fpsNum) / static_cast<float>(fpsDen);
            frameDuration = 1.0f / std::clamp(fps, 10.0f, 120.0f);
        }

        UINT32 rawStride = 0;
        if (SUCCEEDED(currentType->GetUINT32(MF_MT_DEFAULT_STRIDE, &rawStride))) {
            defaultStride = static_cast<LONG>(rawStride);
        } else if (width > 0) {
            LONG computedStride = 0;
            if (SUCCEEDED(MFGetStrideForBitmapInfoHeader(MFVideoFormat_RGB32.Data1,
                                                         static_cast<DWORD>(width), &computedStride))) {
                defaultStride = computedStride;
            } else {
                defaultStride = width * 4;
            }
        }

        currentType->Release();
        return width > 0 && height > 0;
    }
#endif
};

VideoBackground::VideoBackground() : impl_(std::make_unique<Impl>()) {}

VideoBackground::~VideoBackground() {
    Close();
}

bool VideoBackground::Open(const std::string& path) {
    Close();
#if defined(_WIN32)
    if (path.empty()) return false;

    const HRESULT comHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(comHr)) {
        impl_->comOwned = true;
    } else if (comHr != RPC_E_CHANGED_MODE) {
        return false;
    }

    if (FAILED(MFStartup(MF_VERSION))) {
        Close();
        return false;
    }
    impl_->mfStarted = true;

    const int wideLen = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (wideLen <= 0) {
        Close();
        return false;
    }
    std::wstring widePath(static_cast<std::size_t>(wideLen), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, widePath.data(), wideLen);

    IMFAttributes* attrs = nullptr;
    if (SUCCEEDED(MFCreateAttributes(&attrs, 1)) && attrs != nullptr) {
        attrs->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
    }

    const HRESULT readerHr = MFCreateSourceReaderFromURL(widePath.c_str(), attrs, &impl_->reader);
    if (attrs != nullptr) attrs->Release();
    if (FAILED(readerHr) || impl_->reader == nullptr) {
        Close();
        return false;
    }

    impl_->reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
    impl_->reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), TRUE);

    IMFMediaType* outType = nullptr;
    if (FAILED(MFCreateMediaType(&outType)) || outType == nullptr) {
        Close();
        return false;
    }
    outType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    outType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    const HRESULT setHr = impl_->reader->SetCurrentMediaType(
        static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), nullptr, outType);
    outType->Release();
    if (FAILED(setHr)) {
        Close();
        return false;
    }

    if (!impl_->UpdateMediaFormat()) {
        Close();
        return false;
    }

    if (!impl_->DecodeNextFrame(true)) {
        Close();
        return false;
    }

    impl_->open = true;
    impl_->accum = 0.0f;
    return true;
#else
    (void)path;
    return false;
#endif
}

void VideoBackground::Close() {
    if (!impl_) return;
    impl_->open = false;
    impl_->width = 0;
    impl_->height = 0;
    impl_->accum = 0.0f;
    impl_->rgba.clear();
    impl_->rgba.shrink_to_fit();
#if defined(_WIN32)
    if (impl_->reader != nullptr) {
        impl_->reader->Release();
        impl_->reader = nullptr;
    }
    if (impl_->mfStarted) {
        MFShutdown();
        impl_->mfStarted = false;
    }
    if (impl_->comOwned) {
        CoUninitialize();
        impl_->comOwned = false;
    }
#endif
}

bool VideoBackground::Update(float dt) {
    if (!impl_ || !impl_->open || !std::isfinite(dt) || dt <= 0.0f) return false;
#if defined(_WIN32)
    impl_->accum += std::min(dt, 0.1f);
    if (impl_->accum < impl_->frameDuration) return false;
    impl_->accum -= impl_->frameDuration;
    if (impl_->accum > impl_->frameDuration) impl_->accum = 0.0f;
    return impl_->DecodeNextFrame(true);
#else
    return false;
#endif
}

bool VideoBackground::IsOpen() const noexcept {
    return impl_ && impl_->open;
}

int VideoBackground::Width() const noexcept {
    return impl_ ? impl_->width : 0;
}

int VideoBackground::Height() const noexcept {
    return impl_ ? impl_->height : 0;
}

const std::uint8_t* VideoBackground::FrameRgba() const noexcept {
    return (impl_ && !impl_->rgba.empty()) ? impl_->rgba.data() : nullptr;
}

}  // namespace sr
