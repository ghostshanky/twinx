#include "FrameCapturer.h"

FrameCapturer::FrameCapturer() {}
FrameCapturer::~FrameCapturer() {}

bool FrameCapturer::init(int width, int height) {
    // DxgiCapture will detect available outputs; width/height are hints for later use.
    return capture_.init();
}

std::vector<uint8_t> FrameCapturer::captureRGBA() {
    return capture_.captureFrame();
}
