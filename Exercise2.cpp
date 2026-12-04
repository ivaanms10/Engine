#include "Globals.h"
#include "Exercise2.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "ModuleResources.h"
#include "ReadData.h"
#include "imgui.h"

bool Exercise2::init()
{
    return createVertexBuffer() && createRootSignature() && createPSO();
}

