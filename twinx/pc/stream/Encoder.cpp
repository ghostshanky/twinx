#include "Encoder.h"
#include <mfapi.h>
#include <mfidl.h>
#include <Mferror.h>
#include <comdef.h>
#include <wmcodecdsp.h>
#include "../core/util/Log.h"

Encoder::Encoder() : transform_(nullptr), inputType_(nullptr), outputType_(nullptr), sample_(nullptr), initialized_(false) {
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) {
        LOG_ERROR("CoInitializeEx failed with hr=" << std::hex << hr);
    } else {
        LOG_INFO("COM initialized for Encoder");
    }

    hr = MFStartup(MF_VERSION);
    if (FAILED(hr)) {
        LOG_ERROR("MFStartup failed with hr=" << std::hex << hr);
    } else {
        LOG_INFO("Media Foundation started");
    }
}

Encoder::~Encoder() {
    shutdown();
    MFShutdown();
    CoUninitialize();
    LOG_INFO("Encoder shutdown complete");
}

bool Encoder::init(int width, int height, int bitrate, int fps) {
    // Create H.264 encoder transform
    HRESULT hr = CoCreateInstance(CLSID_CMSH264EncoderMFT, NULL, CLSCTX_INPROC_SERVER, IID_IMFTransform, (void**)&transform_);
    if (FAILED(hr)) {
        LOG_ERROR("CoCreateInstance(CLSID_CMSH264EncoderMFT) failed hr=" << std::hex << hr);
        return false;
    }

    // Set input type
    MFCreateMediaType(&inputType_);
    inputType_->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    inputType_->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    inputType_->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    MFSetAttributeSize(inputType_, MF_MT_FRAME_SIZE, width, height);
    MFSetAttributeRatio(inputType_, MF_MT_FRAME_RATE, fps, 1);

    hr = transform_->SetInputType(0, inputType_, 0);
    if (FAILED(hr)) {
        LOG_ERROR("SetInputType failed hr=" << std::hex << hr);
        return false;
    }

    // Set output type
    MFCreateMediaType(&outputType_);
    outputType_->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    outputType_->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    outputType_->SetUINT32(MF_MT_AVG_BITRATE, bitrate);
    MFSetAttributeRatio(outputType_, MF_MT_FRAME_RATE, fps, 1);

    hr = transform_->SetOutputType(0, outputType_, 0);
    if (FAILED(hr)) {
        LOG_ERROR("SetOutputType failed hr=" << std::hex << hr);
        return false;
    }

    // Get stream IDs
    transform_->GetStreamIDs(1, &inputStreamId_, 1, &outputStreamId_);

    initialized_ = true;
    LOG_INFO("Encoder initialized: " << width << "x" << height << " @" << fps << "fps");
    return true;
}

std::vector<uint8_t> Encoder::encode(const std::vector<uint8_t>& frame) {
    if (!initialized_) return {};

    // Create sample from frame data
    IMFMediaBuffer* buffer;
    MFCreateMemoryBuffer(frame.size(), &buffer);
    BYTE* data;
    buffer->Lock(&data, NULL, NULL);
    memcpy(data, frame.data(), frame.size());
    buffer->Unlock();
    buffer->SetCurrentLength(frame.size());

    MFCreateSample(&sample_);
    sample_->AddBuffer(buffer);

    // Send sample to encoder
    transform_->ProcessInput(0, sample_, 0);

    // Get encoded data
    MFT_OUTPUT_DATA_BUFFER outputBuffer = {0};
    outputBuffer.pSample = nullptr;
    DWORD status;
    transform_->ProcessOutput(0, 1, &outputBuffer, &status);

    if (outputBuffer.pSample) {
        IMFMediaBuffer* outputBufferPtr;
        outputBuffer.pSample->GetBufferByIndex(0, &outputBufferPtr);
        BYTE* encodedData;
        DWORD encodedSize;
        outputBufferPtr->Lock(&encodedData, NULL, &encodedSize);
        std::vector<uint8_t> encoded(encodedData, encodedData + encodedSize);
        outputBufferPtr->Unlock();

        outputBufferPtr->Release();
        outputBuffer.pSample->Release();

        sample_->Release();
        buffer->Release();

        return encoded;
    }

    sample_->Release();
    buffer->Release();

    return {};
}

void Encoder::shutdown() {
    if (sample_) sample_->Release();
    if (outputType_) outputType_->Release();
    if (inputType_) inputType_->Release();
    if (transform_) transform_->Release();
    initialized_ = false;
}
