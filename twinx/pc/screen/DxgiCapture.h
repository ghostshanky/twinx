#pragma once
#include <d3d11.h>
#include <dxgi1_2.h>
#include <vector>

class DxgiCapture {
public:
    DxgiCapture();
    ~DxgiCapture();

    bool init();
    std::vector<uint8_t> captureFrame();

private:
    IDXGIOutputDuplication* duplication_ = nullptr;
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
};
