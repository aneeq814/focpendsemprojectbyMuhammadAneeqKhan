#include "video_bg.hpp"
#include "range_model.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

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

struct VideoBgImpl {
    bool open = false;
    int width = 0, height = 0, rgbaCapacity = 0;
    float frameDuration = 1.0f / 30.0f, accum = 0.0f;
    unsigned char* rgba = nullptr;

#if defined(_WIN32)
    bool comOwned = false, mfStarted = false;
    IMFSourceReader* reader = nullptr;
    LONG defaultStride = 0;

    bool DecodeNextFrame(bool allowLoop) {
        if (!reader) return false;
        for (int attempt = 0; attempt < 8; ++attempt) {
            DWORD idx = 0, flags = 0;
            LONGLONG ts = 0;
            IMFSample* sample = nullptr;
            if (FAILED(reader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), 0, &idx, &flags, &ts, &sample))) {
                if (sample) sample->Release();
                return false;
            }
            if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) {
                if (sample) sample->Release();
                if (!allowLoop) return false;
                PROPVARIANT pos; PropVariantInit(&pos); pos.vt = VT_I8; pos.hVal.QuadPart = 0;
                HRESULT hr = reader->SetCurrentPosition(GUID_NULL, pos);
                PropVariantClear(&pos);
                if (FAILED(hr)) return false;
                allowLoop = false;
                continue;
            }
            if ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0) UpdateMediaFormat();
            if (!sample) continue;

            IMFMediaBuffer* buf = nullptr;
            HRESULT bufHr = sample->ConvertToContiguousBuffer(&buf);
            sample->Release();
            if (FAILED(bufHr) || !buf) continue;

            bool copied = false;
            IMF2DBuffer* buf2d = nullptr;
            if (SUCCEEDED(buf->QueryInterface(IID_PPV_ARGS(&buf2d))) && buf2d) {
                BYTE* scan0 = nullptr; LONG pitch = 0;
                if (SUCCEEDED(buf2d->Lock2D(&scan0, &pitch)) && scan0) {
                    CopyRgb32ToRgba(scan0, pitch); buf2d->Unlock2D(); copied = true;
                }
                buf2d->Release();
            } else {
                BYTE* data = nullptr; DWORD maxL = 0, curL = 0;
                if (SUCCEEDED(buf->Lock(&data, &maxL, &curL)) && data) {
                    LONG stride = defaultStride ? defaultStride : width * 4;
                    const BYTE* start = (stride < 0) ? data + static_cast<std::ptrdiff_t>(height - 1) * (-stride) : data;
                    CopyRgb32ToRgba(start, stride); buf->Unlock(); copied = true;
                }
            }
            buf->Release();
            if (copied) return true;
        }
        return false;
    }

    // Dynamic Heap Buffer + Pointer Arithmetic BGRA -> RGBA conversion (Lectures 38-39)
    void CopyRgb32ToRgba(const BYTE* scanline0, LONG pitch) {
        if (width <= 0 || height <= 0) return;
        int rowBytes = width * 4, totalBytes = rowBytes * height;
        if (rgbaCapacity < totalBytes) {
            delete[] rgba;
            rgba = new unsigned char[totalBytes];
            rgbaCapacity = totalBytes;
        }
        for (int y = 0; y < height; ++y) {
            const BYTE* srcPtr = scanline0 + static_cast<std::ptrdiff_t>(y) * pitch;
            unsigned char* dstPtr = rgba + static_cast<std::ptrdiff_t>(y) * rowBytes;
            for (int x = 0; x < width; ++x) {
                std::uint32_t px = 0;
                std::memcpy(&px, srcPtr, sizeof(px));
                std::uint32_t out = (px & 0x0000FF00u) | ((px & 0x00FF0000u) >> 16) | ((px & 0x000000FFu) << 16) | 0xFF000000u;
                std::memcpy(dstPtr, &out, sizeof(out));
                srcPtr += 4; dstPtr += 4;
            }
        }
    }

    bool UpdateMediaFormat() {
        IMFMediaType* cur = nullptr;
        if (!reader || FAILED(reader->GetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), &cur)) || !cur) return false;
        UINT32 w = 0, h = 0, num = 30, den = 1, rawStride = 0;
        if (SUCCEEDED(MFGetAttributeSize(cur, MF_MT_FRAME_SIZE, &w, &h)) && w > 0 && h > 0) { width = static_cast<int>(w); height = static_cast<int>(h); }
        if (SUCCEEDED(MFGetAttributeRatio(cur, MF_MT_FRAME_RATE, &num, &den)) && num > 0 && den > 0)
            frameDuration = 1.0f / ClampFloat(static_cast<float>(num) / static_cast<float>(den), 10.0f, 120.0f);
        if (SUCCEEDED(cur->GetUINT32(MF_MT_DEFAULT_STRIDE, &rawStride))) defaultStride = static_cast<LONG>(rawStride);
        else if (width > 0) {
            LONG s = 0;
            defaultStride = SUCCEEDED(MFGetStrideForBitmapInfoHeader(MFVideoFormat_RGB32.Data1, static_cast<DWORD>(width), &s)) ? s : width * 4;
        }
        cur->Release();
        return width > 0 && height > 0;
    }
#endif
};

VideoBackground::VideoBackground() : impl_(new VideoBgImpl()) {}
VideoBackground::~VideoBackground() { Close(); delete impl_; impl_ = nullptr; }

bool VideoBackground::Open(const std::string& path) {
    Close();
#if defined(_WIN32)
    if (path.empty()) return false;
    HRESULT comHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(comHr)) impl_->comOwned = true;
    else if (comHr != RPC_E_CHANGED_MODE) return false;
    if (FAILED(MFStartup(MF_VERSION))) { Close(); return false; }
    impl_->mfStarted = true;

    int wlen = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (wlen <= 0) { Close(); return false; }
    wchar_t* wpath = new wchar_t[wlen];
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wpath, wlen);

    IMFAttributes* attrs = nullptr;
    if (SUCCEEDED(MFCreateAttributes(&attrs, 1)) && attrs) attrs->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
    HRESULT hr = MFCreateSourceReaderFromURL(wpath, attrs, &impl_->reader);
    delete[] wpath;
    if (attrs) attrs->Release();
    if (FAILED(hr) || !impl_->reader) { Close(); return false; }

    impl_->reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
    impl_->reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), TRUE);

    IMFMediaType* outType = nullptr;
    if (FAILED(MFCreateMediaType(&outType)) || !outType) { Close(); return false; }
    outType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    outType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    HRESULT setHr = impl_->reader->SetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), nullptr, outType);
    outType->Release();
    if (FAILED(setHr) || !impl_->UpdateMediaFormat() || !impl_->DecodeNextFrame(true)) { Close(); return false; }
    impl_->open = true; impl_->accum = 0.0f;
    return true;
#else
    (void)path; return false;
#endif
}

void VideoBackground::Close() {
    if (!impl_) return;
    impl_->open = false; impl_->width = impl_->height = impl_->rgbaCapacity = 0; impl_->accum = 0.0f;
    delete[] impl_->rgba; impl_->rgba = nullptr;
#if defined(_WIN32)
    if (impl_->reader) { impl_->reader->Release(); impl_->reader = nullptr; }
    if (impl_->mfStarted) { MFShutdown(); impl_->mfStarted = false; }
    if (impl_->comOwned) { CoUninitialize(); impl_->comOwned = false; }
#endif
}

bool VideoBackground::Update(float dt) {
    if (!impl_ || !impl_->open || !std::isfinite(dt) || dt <= 0.0f) return false;
#if defined(_WIN32)
    impl_->accum += (dt < 0.1f) ? dt : 0.1f;
    if (impl_->accum < impl_->frameDuration) return false;
    impl_->accum -= impl_->frameDuration;
    if (impl_->accum > impl_->frameDuration) impl_->accum = 0.0f;
    return impl_->DecodeNextFrame(true);
#else
    return false;
#endif
}

bool VideoBackground::IsOpen() const { return impl_ && impl_->open; }
int VideoBackground::Width() const { return impl_ ? impl_->width : 0; }
int VideoBackground::Height() const { return impl_ ? impl_->height : 0; }
const unsigned char* VideoBackground::FrameRgba() const { return impl_ ? impl_->rgba : nullptr; }

}  // namespace sr
