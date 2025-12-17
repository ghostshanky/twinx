#include "DxgiCapture.h"
#include <iostream>
#include <d3d11.h>
#include <dxgi1_2.h>
#include "../core/util/Log.h"

DxgiCapture::DxgiCapture() : device_(nullptr), context_(nullptr), duplication_(nullptr) {}

DxgiCapture::~DxgiCapture() {
    if (duplication_) duplication_->Release();
    if (context_) context_->Release();
    if (device_) device_->Release();
}

bool DxgiCapture::init() {
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &device_, nullptr, &context_
    );
    if (FAILED(hr)) return false;

    IDXGIDevice* dxgiDevice = nullptr;
    hr = device_->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDevice);
    if (FAILED(hr)) {
        LOG_ERROR("QueryInterface(IDXGIDevice) failed hr=" << std::hex << hr);
        return false;
    }

    IDXGIAdapter* adapter = nullptr;
    hr = dxgiDevice->GetAdapter(&adapter);
    if (FAILED(hr)) {
        LOG_ERROR("GetAdapter failed hr=" << std::hex << hr);
        dxgiDevice->Release();
        return false;
    }

    IDXGIOutput* output = nullptr;
    hr = adapter->EnumOutputs(0, &output);
    if (FAILED(hr)) {
        adapter->Release();
        dxgiDevice->Release();
        return false;
    }

    IDXGIOutput1* output1 = nullptr;
    hr = output->QueryInterface(__uuidof(IDXGIOutput1), (void**)&output1);
    if (FAILED(hr)) {
        LOG_ERROR("QueryInterface(IDXGIOutput1) failed hr=" << std::hex << hr);
        output->Release();
        adapter->Release();
        dxgiDevice->Release();
        return false;
    }

    hr = output1->DuplicateOutput(device_, &duplication_);
    output1->Release();
    output->Release();
    adapter->Release();
    dxgiDevice->Release();

    return SUCCEEDED(hr);
}

std::vector<uint8_t> DxgiCapture::captureFrame() {
    DXGI_OUTDUPL_FRAME_INFO frameInfo;
    IDXGIResource* resource = nullptr;
    HRESULT hr = duplication_->AcquireNextFrame(0, &frameInfo, &resource);
    if (FAILED(hr)) {
        LOG_ERROR("DuplicateOutput failed hr=" << std::hex << hr);
        return {};
    }

    ID3D11Texture2D* texture = nullptr;
    hr = resource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&texture);
    resource->Release();
    if (FAILED(hr)) {
        LOG_WARN("AcquireNextFrame failed hr=" << std::hex << hr);
        return {};
    }

    // Get texture description
    D3D11_TEXTURE2D_DESC desc;
    texture->GetDesc(&desc);

    // Create staging texture
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;

    ID3D11Texture2D* staging = nullptr;
    hr = device_->CreateTexture2D(&desc, nullptr, &staging);
    if (FAILED(hr)) {
        texture->Release();
        return {};
    }

    context_->CopyResource(staging, texture);
    texture->Release();

    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = context_->Map(staging, 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(hr)) {
        staging->Release();
        return {};
    }

    // Copy RGBA data
    size_t size = desc.Width * desc.Height * 4;
    std::vector<uint8_t> data(size);
    memcpy(data.data(), mapped.pData, size);

    context_->Unmap(staging, 0);
    staging->Release();

    duplication_->ReleaseFrame();

    return data;
}
