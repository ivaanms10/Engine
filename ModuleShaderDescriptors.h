#pragma once

#include "Module.h"

class ModuleShaderDescriptors : public Module
{
public:
    bool init() override;
    void reset() { nextFreeSlot = nullTexture2DSRV + 1; }

    UINT allocateDescriptor();                       
    UINT createSRV(ID3D12Resource* texture);
    D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(UINT index) const;
    D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(UINT index) const;
    ID3D12DescriptorHeap* getHeap() const { return heap.Get(); }
    UINT createNullTexture2DSRV();
    UINT getNullTexture2DSRV() const { return nullTexture2DSRV; }

private:
    static const UINT MAX_DESCRIPTORS = 256;

    ComPtr<ID3D12DescriptorHeap> heap;
    UINT descriptorSize = 0;
    UINT nextFreeSlot = 0;
    UINT nullTexture2DSRV = 0;
};