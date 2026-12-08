#include "Globals.h"
#include "ModuleSampler.h"
#include "Application.h"
#include "ModuleD3D12.h"


//Method to initialize the sampler descriptor heap and create sampler descriptors for each combination of filter and address mode.
bool ModuleSampler::init()
{
    ID3D12Device* device = app->getD3D12()->getDevice();

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = FILTER_COUNT * ADDRESS_COUNT;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap)))) {
		return false;
    }

    samplerHeap->SetName(L"Sampler Heap");
    samplerDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

    static const D3D12_FILTER filters[FILTER_COUNT] =
    {
        D3D12_FILTER_MIN_MAG_MIP_POINT,
        D3D12_FILTER_MIN_MAG_MIP_LINEAR,
        D3D12_FILTER_ANISOTROPIC
    };

    static const D3D12_TEXTURE_ADDRESS_MODE addressModes[ADDRESS_COUNT] =
    {
        D3D12_TEXTURE_ADDRESS_MODE_WRAP,
        D3D12_TEXTURE_ADDRESS_MODE_MIRROR,
        D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
        D3D12_TEXTURE_ADDRESS_MODE_BORDER
    };

    for (int f = 0; f < FILTER_COUNT; ++f){
        for (int a = 0; a < ADDRESS_COUNT; ++a){
            D3D12_SAMPLER_DESC desc = {};
            desc.Filter = filters[f];
            desc.AddressU = addressModes[a];
            desc.AddressV = addressModes[a];
            desc.AddressW = addressModes[a];
            desc.MipLODBias = 0.0f;
            desc.MaxAnisotropy = (f == FILTER_ANISOTROPIC) ? 16 : 1;
            desc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
            desc.BorderColor[0] = 1.0f;
            desc.BorderColor[1] = 0.0f;
            desc.BorderColor[2] = 1.0f;
            desc.BorderColor[3] = 1.0f;
            desc.MinLOD = 0.0f;
            desc.MaxLOD = D3D12_FLOAT32_MAX;

            device->CreateSampler(&desc, getCPUHandle(f * ADDRESS_COUNT + a));
        }
    }

    return true;
}


//Methods to get the CPU and GPU handles for a sampler descriptor in the heap, based on the index or filter/address combination.
D3D12_CPU_DESCRIPTOR_HANDLE ModuleSampler::getCPUHandle(int index) const
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(samplerHeap->GetCPUDescriptorHandleForHeapStart(), index, samplerDescriptorSize);
}


//Methods to get the CPU and GPU handles for a sampler descriptor in the heap, based on the index or filter/address combination.
D3D12_GPU_DESCRIPTOR_HANDLE ModuleSampler::getGPUHandle(int filter, int address) const
{
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplerHeap->GetGPUDescriptorHandleForHeapStart(), filter * ADDRESS_COUNT + address, samplerDescriptorSize);
}