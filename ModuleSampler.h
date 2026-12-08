#pragma once

#include "Module.h"

class ModuleSampler : public Module
{
public:
    enum Filter { FILTER_POINT, FILTER_LINEAR, FILTER_ANISOTROPIC, FILTER_COUNT };
    enum Address { ADDRESS_WRAP, ADDRESS_MIRROR, ADDRESS_CLAMP, ADDRESS_BORDER, ADDRESS_COUNT };

    bool init() override;

    ID3D12DescriptorHeap* getHeap() const { return samplerHeap.Get(); }
    D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(int filter, int address) const;

private:
    D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(int index) const;

    ComPtr<ID3D12DescriptorHeap> samplerHeap;
    UINT samplerDescriptorSize = 0;
};