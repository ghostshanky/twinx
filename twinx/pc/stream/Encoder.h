#pragma once
#include <vector>
#include <mfapi.h>
#include <mfobjects.h>
#include <mftransform.h>

class Encoder {
public:
    Encoder();
    ~Encoder();

    bool init(int width, int height, int bitrate, int fps);
    std::vector<uint8_t> encode(const std::vector<uint8_t>& frame);
    void shutdown();

private:
    IMFTransform* transform_;
    IMFMediaType* inputType_;
    IMFMediaType* outputType_;
    IMFSample* sample_;
    DWORD inputStreamId_;
    DWORD outputStreamId_;
    bool initialized_;
};
