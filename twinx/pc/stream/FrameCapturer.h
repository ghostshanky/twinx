#pragma once
#include <vector>
#include "../screen/DxgiCapture.h"

class FrameCapturer {
public:
    FrameCapturer();
    ~FrameCapturer();

    bool init(int width, int height);
    std::vector<uint8_t> captureRGBA();

private:
    DxgiCapture capture_;
};
