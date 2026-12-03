#include "Globals.h"
#include "ModuleResources.h"
#include "Application.h"
#include "ModuleD3D12.h"

#include <string>

static void setName(ID3D12Resource* resource, const char* name)
{
    if (name)
        resource->SetName(std::wstring(name, name + strlen(name)).c_str());
}

bool ModuleResources::init()
{
    ID3D12Device5* device = app->getD3D12()->getDevice();

    return SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator)))
        && SUCCEEDED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList)));
}