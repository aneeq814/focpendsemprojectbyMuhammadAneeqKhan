// ============================================================================
// video_bg.cpp — Windows Media Foundation Looping MP4 Video Decoder
// ============================================================================
// HOW THIS FILE WORKS (in plain English):
//   raylib knows how to draw 2D textures made of RGBA pixels, but it does not
//   have a built-in MP4 video decoder. On Windows, we use the operating
//   system's built-in "Windows Media Foundation" (WMF) library to decode our
//   Main Menu background video one frame at a time:
//
//     1. Open():
//          - Initializes Windows COM and Media Foundation.
//          - Opens the .mp4 file using an `IMFSourceReader`.
//          - Asks Windows to decode only the video track (ignoring audio) and
//            convert each frame into uncompressed 32-bit pixels (RGB32 format).
//          - Reads the video's width, height, and frame rate, then decodes the
//            very first frame so the menu has something to display immediately.
//
//     2. Update(deltaSeconds):
//          - Adds elapsed game time to an accumulator.
//          - Whenever enough time has passed for one video frame (for example,
//            1/30th of a second for a 30 FPS video), decodes the next frame.
//          - If the video reaches its last frame, rewinds back to timestamp 0
//            so the background loops seamlessly forever.
//
//     3. CopyRgb32ToRgba():
//          - Allocates a heap buffer (`new unsigned char[...]`) large enough
//            to hold every pixel of the current frame.
//          - Windows gives us pixels in [Blue, Green, Red, Unused] order, while
//            raylib expects [Red, Green, Blue, Alpha]. We walk across each row
//            using pointer arithmetic (`srcPtr += 4; dstPtr += 4;`) to swap the
//            Blue and Red channels and set Alpha = 255 (fully opaque).
//
//     4. PIMPL design (`struct VideoBgImpl`):
//          - All Windows headers (`<windows.h>`, `<mfreadwrite.h>`, etc.) are
//            kept strictly inside this .cpp file so the rest of the project
//            stays clean and fast to compile.
// ============================================================================

#include "video_bg.hpp"
#include "range_model.hpp"

#include <cmath>
#include <cstddef>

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

// Hidden implementation struct holding all video state and Windows COM pointers.
struct VideoBgImpl {
    bool isOpen = false;
    int width = 0;
    int height = 0;
    int rgbaCapacityBytes = 0;
    float frameDurationSeconds = 1.0f / 30.0f;
    float elapsedAccumulatorSeconds = 0.0f;
    unsigned char* rgbaBuffer = nullptr;

#if defined(_WIN32)
    bool comOwned = false;
    bool mfStarted = false;
    IMFSourceReader* reader = nullptr;
    LONG defaultStrideBytes = 0;

    // ------------------------------------------------------------------------
    // DecodeNextFrame
    // ------------------------------------------------------------------------
    // Pulls the next decoded video frame from Windows Media Foundation and
    // copies its pixels into `rgbaBuffer`. If we hit the end of the file and
    // `allowLoop` is true, we seek back to time 0 and try again.
    // ------------------------------------------------------------------------
    bool DecodeNextFrame(bool allowLoop) {
        if (reader == nullptr) {
            return false;
        }

        // Media Foundation occasionally returns metadata events (such as a
        // format change or end-of-stream) instead of pixel data, so we allow
        // up to 8 read attempts to get an actual video frame.
        for (int attempt = 0; attempt < 8; ++attempt) {
            DWORD streamIndex = 0;
            DWORD streamFlags = 0;
            LONGLONG timestamp = 0;
            IMFSample* sample = nullptr;

            HRESULT readResult = reader->ReadSample(
                static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM),
                0,
                &streamIndex,
                &streamFlags,
                &timestamp,
                &sample);

            if (FAILED(readResult)) {
                if (sample != nullptr) {
                    sample->Release();
                }
                return false;
            }

            // If we reached the end of the video, rewind to the start once.
            bool reachedEndOfStream = (streamFlags & MF_SOURCE_READERF_ENDOFSTREAM) != 0;
            if (reachedEndOfStream) {
                if (sample != nullptr) {
                    sample->Release();
                }

                if (!allowLoop) {
                    return false;
                }

                PROPVARIANT startPosition;
                PropVariantInit(&startPosition);
                startPosition.vt = VT_I8;
                startPosition.hVal.QuadPart = 0;

                HRESULT seekResult = reader->SetCurrentPosition(GUID_NULL, startPosition);
                PropVariantClear(&startPosition);
                if (FAILED(seekResult)) {
                    return false;
                }

                // Prevent an infinite loop if the video file is completely empty.
                allowLoop = false;
                continue;
            }

            // If the decoder reports updated dimensions or frame rate, refresh them.
            bool mediaTypeChanged = (streamFlags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0;
            if (mediaTypeChanged) {
                UpdateMediaFormat();
            }

            if (sample == nullptr) {
                continue;
            }

            // Merge the frame into a single contiguous memory buffer we can read.
            IMFMediaBuffer* mediaBuffer = nullptr;
            HRESULT bufferResult = sample->ConvertToContiguousBuffer(&mediaBuffer);
            sample->Release();
            if (FAILED(bufferResult) || mediaBuffer == nullptr) {
                continue;
            }

            bool frameCopied = false;

            // Preferred path: lock the buffer as a 2D image so Windows tells us
            // the exact row pointer and row pitch (bytes between consecutive rows).
            IMF2DBuffer* buffer2D = nullptr;
            HRESULT queryResult = mediaBuffer->QueryInterface(IID_PPV_ARGS(&buffer2D));
            if (SUCCEEDED(queryResult) && buffer2D != nullptr) {
                BYTE* firstRowPointer = nullptr;
                LONG rowPitchBytes = 0;
                HRESULT lockResult = buffer2D->Lock2D(&firstRowPointer, &rowPitchBytes);
                if (SUCCEEDED(lockResult) && firstRowPointer != nullptr) {
                    CopyRgb32ToRgba(firstRowPointer, rowPitchBytes);
                    buffer2D->Unlock2D();
                    frameCopied = true;
                }
                buffer2D->Release();
            } else {
                // Fallback path: lock as a flat 1D byte buffer and use defaultStrideBytes.
                BYTE* rawDataPointer = nullptr;
                DWORD maxLength = 0;
                DWORD currentLength = 0;
                HRESULT lockResult = mediaBuffer->Lock(&rawDataPointer, &maxLength, &currentLength);
                if (SUCCEEDED(lockResult) && rawDataPointer != nullptr) {
                    LONG strideBytes = static_cast<LONG>(width) * 4;
                    if (defaultStrideBytes != 0) {
                        strideBytes = defaultStrideBytes;
                    }

                    // A negative stride means the image is stored bottom-up in memory,
                    // so the top row actually begins at the end of the buffer and we
                    // step backward by `strideBytes` for each subsequent row.
                    const BYTE* firstRowPointer = rawDataPointer;
                    if (strideBytes < 0) {
                        std::ptrdiff_t lastRowOffset = static_cast<std::ptrdiff_t>(height - 1) * (-strideBytes);
                        firstRowPointer = rawDataPointer + lastRowOffset;
                    }

                    CopyRgb32ToRgba(firstRowPointer, strideBytes);
                    mediaBuffer->Unlock();
                    frameCopied = true;
                }
            }

            mediaBuffer->Release();
            if (frameCopied) {
                return true;
            }
        }

        return false;
    }

    // ------------------------------------------------------------------------
    // CopyRgb32ToRgba (Dynamic Heap Buffer + Pointer Arithmetic — Lectures 38-39)
    // ------------------------------------------------------------------------
    // Copies one decoded video frame into our heap-allocated `rgbaBuffer`,
    // converting every pixel from Windows BGRA order into raylib RGBA order.
    // ------------------------------------------------------------------------
    void CopyRgb32ToRgba(const BYTE* firstRowPointer, LONG rowPitchBytes) {
        if (width <= 0 || height <= 0) {
            return;
        }

        int rowBytes = width * 4;
        int totalBytes = rowBytes * height;

        // Grow our heap buffer if this is the first frame or the resolution changed.
        if (rgbaCapacityBytes < totalBytes) {
            delete[] rgbaBuffer;
            rgbaBuffer = new unsigned char[totalBytes];
            rgbaCapacityBytes = totalBytes;
        }

        for (int row = 0; row < height; ++row) {
            // Compute the starting memory address of this row in both buffers.
            const BYTE* srcPtr = firstRowPointer + static_cast<std::ptrdiff_t>(row) * rowPitchBytes;
            unsigned char* dstPtr = rgbaBuffer + static_cast<std::ptrdiff_t>(row) * rowBytes;

            for (int col = 0; col < width; ++col) {
                // Windows RGB32 stores each pixel as 4 bytes: [Blue, Green, Red, Unused].
                unsigned char blue = srcPtr[0];
                unsigned char green = srcPtr[1];
                unsigned char red = srcPtr[2];
                unsigned char alpha = 255;

                // raylib textures expect 4 bytes in [Red, Green, Blue, Alpha] order.
                dstPtr[0] = red;
                dstPtr[1] = green;
                dstPtr[2] = blue;
                dstPtr[3] = alpha;

                // Move both pointers forward by 4 bytes to reach the next pixel.
                srcPtr += 4;
                dstPtr += 4;
            }
        }
    }

    // ------------------------------------------------------------------------
    // UpdateMediaFormat
    // ------------------------------------------------------------------------
    // Queries Windows Media Foundation for the decoded video's pixel width,
    // pixel height, playback frame rate, and row stride in bytes.
    // ------------------------------------------------------------------------
    bool UpdateMediaFormat() {
        if (reader == nullptr) {
            return false;
        }

        IMFMediaType* currentType = nullptr;
        HRESULT typeResult = reader->GetCurrentMediaType(
            static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM),
            &currentType);
        if (FAILED(typeResult) || currentType == nullptr) {
            return false;
        }

        // Read pixel dimensions (width x height).
        UINT32 frameWidth = 0;
        UINT32 frameHeight = 0;
        HRESULT sizeResult = MFGetAttributeSize(currentType, MF_MT_FRAME_SIZE, &frameWidth, &frameHeight);
        if (SUCCEEDED(sizeResult) && frameWidth > 0 && frameHeight > 0) {
            width = static_cast<int>(frameWidth);
            height = static_cast<int>(frameHeight);
        }

        // Read playback frame rate (stored as a fraction, e.g. 30000 / 1001 FPS).
        UINT32 fpsNumerator = 30;
        UINT32 fpsDenominator = 1;
        HRESULT rateResult = MFGetAttributeRatio(currentType, MF_MT_FRAME_RATE, &fpsNumerator, &fpsDenominator);
        if (SUCCEEDED(rateResult) && fpsNumerator > 0 && fpsDenominator > 0) {
            float rawFps = static_cast<float>(fpsNumerator) / static_cast<float>(fpsDenominator);
            float clampedFps = ClampFloat(rawFps, 10.0f, 120.0f);
            frameDurationSeconds = 1.0f / clampedFps;
        }

        // Read the default row stride (number of bytes from one row to the next).
        UINT32 rawStride = 0;
        if (SUCCEEDED(currentType->GetUINT32(MF_MT_DEFAULT_STRIDE, &rawStride))) {
            defaultStrideBytes = static_cast<LONG>(rawStride);
        } else if (width > 0) {
            LONG computedStride = 0;
            HRESULT strideResult = MFGetStrideForBitmapInfoHeader(
                MFVideoFormat_RGB32.Data1,
                static_cast<DWORD>(width),
                &computedStride);
            if (SUCCEEDED(strideResult)) {
                defaultStrideBytes = computedStride;
            } else {
                defaultStrideBytes = static_cast<LONG>(width) * 4;
            }
        }

        currentType->Release();
        return (width > 0 && height > 0);
    }
#endif
};

// ============================================================================
// VideoBackground Public Interface
// ============================================================================

VideoBackground::VideoBackground()
    : impl_(new VideoBgImpl()) {
}

VideoBackground::~VideoBackground() {
    Close();
    delete impl_;
    impl_ = nullptr;
}

bool VideoBackground::Open(const std::string& path) {
    Close();

#if defined(_WIN32)
    if (path.empty()) {
        return false;
    }

    // Step 1: Initialize Windows COM (required before calling Media Foundation).
    HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(comResult)) {
        impl_->comOwned = true;
    } else if (comResult != RPC_E_CHANGED_MODE) {
        return false;
    }

    // Step 2: Start the Windows Media Foundation subsystem.
    if (FAILED(MFStartup(MF_VERSION))) {
        Close();
        return false;
    }
    impl_->mfStarted = true;

    // Step 3: Convert the UTF-8 file path to a wide UTF-16 string for Windows.
    int wideLength = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (wideLength <= 0) {
        Close();
        return false;
    }

    wchar_t* widePath = new wchar_t[wideLength];
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, widePath, wideLength);

    // Step 4: Enable video processing so Windows can automatically convert
    // compressed YUV video frames into uncompressed RGB32 pixels for us.
    IMFAttributes* attributes = nullptr;
    if (SUCCEEDED(MFCreateAttributes(&attributes, 1)) && attributes != nullptr) {
        attributes->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
    }

    HRESULT readerResult = MFCreateSourceReaderFromURL(widePath, attributes, &impl_->reader);
    delete[] widePath;
    if (attributes != nullptr) {
        attributes->Release();
    }

    if (FAILED(readerResult) || impl_->reader == nullptr) {
        Close();
        return false;
    }

    // Step 5: Disable all streams, then enable only the first video stream.
    impl_->reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
    impl_->reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), TRUE);

    // Step 6: Request uncompressed 32-bit RGB32 frames from the decoder.
    IMFMediaType* outputType = nullptr;
    if (FAILED(MFCreateMediaType(&outputType)) || outputType == nullptr) {
        Close();
        return false;
    }

    outputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    outputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);

    HRESULT setTypeResult = impl_->reader->SetCurrentMediaType(
        static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM),
        nullptr,
        outputType);
    outputType->Release();

    if (FAILED(setTypeResult)) {
        Close();
        return false;
    }

    // Step 7: Read the video dimensions/FPS and decode the very first frame.
    if (!impl_->UpdateMediaFormat()) {
        Close();
        return false;
    }

    if (!impl_->DecodeNextFrame(true)) {
        Close();
        return false;
    }

    impl_->isOpen = true;
    impl_->elapsedAccumulatorSeconds = 0.0f;
    return true;
#else
    (void)path;
    return false;
#endif
}

void VideoBackground::Close() {
    if (impl_ == nullptr) {
        return;
    }

    impl_->isOpen = false;
    impl_->width = 0;
    impl_->height = 0;
    impl_->rgbaCapacityBytes = 0;
    impl_->elapsedAccumulatorSeconds = 0.0f;

    delete[] impl_->rgbaBuffer;
    impl_->rgbaBuffer = nullptr;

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

bool VideoBackground::Update(float deltaSeconds) {
    if (impl_ == nullptr || !impl_->isOpen) {
        return false;
    }

    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f) {
        return false;
    }

#if defined(_WIN32)
    // Cap large frame-time spikes (for example, if the window was dragged)
    // to 0.1 seconds so the video doesn't try to skip wildly ahead.
    float clampedDeltaSeconds = deltaSeconds;
    if (clampedDeltaSeconds > 0.1f) {
        clampedDeltaSeconds = 0.1f;
    }

    impl_->elapsedAccumulatorSeconds += clampedDeltaSeconds;
    if (impl_->elapsedAccumulatorSeconds < impl_->frameDurationSeconds) {
        return false;
    }

    impl_->elapsedAccumulatorSeconds -= impl_->frameDurationSeconds;
    if (impl_->elapsedAccumulatorSeconds > impl_->frameDurationSeconds) {
        impl_->elapsedAccumulatorSeconds = 0.0f;
    }

    return impl_->DecodeNextFrame(true);
#else
    return false;
#endif
}

bool VideoBackground::IsOpen() const {
    if (impl_ == nullptr) {
        return false;
    }
    return impl_->isOpen;
}

int VideoBackground::Width() const {
    if (impl_ == nullptr) {
        return 0;
    }
    return impl_->width;
}

int VideoBackground::Height() const {
    if (impl_ == nullptr) {
        return 0;
    }
    return impl_->height;
}

const unsigned char* VideoBackground::FrameRgba() const {
    if (impl_ == nullptr) {
        return nullptr;
    }
    return impl_->rgbaBuffer;
}

}  // namespace sr
