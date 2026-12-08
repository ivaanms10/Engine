#include "Globals.h"
#include "Exercise2.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "ModuleResources.h"
#include "ReadData.h"
#include "imgui.h"
#include "ModuleCamera.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleSampler.h"

bool Exercise2::init()
{
    if (!(createVertexBuffer() && createRootSignature() && createPSO())) {
        return false;
    }

    texture = app->getResources()->createTextureFromFile(L"../Game/Assets/Textures/dog.dds", "DogTexture");
    if (texture){
        D3D12_RESOURCE_DESC texDesc = texture->GetDesc();
        LOG("Texture loaded: %llux%u, %u mip levels", texDesc.Width, texDesc.Height, texDesc.MipLevels);

        textureSRV = app->getShaderDescriptors()->createSRV(texture.Get());      // <-- NUEVO
    }

    ModuleD3D12* d3d12 = app->getD3D12();
    debugDraw = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue());

    return true;
}

bool Exercise2::createVertexBuffer()
{
    struct Vertex{
        Vector3 position;
        Vector2 uv;
    };

    static Vertex vertices[6] =
    {
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(-1.0f,  1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },
        { Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f,  1.2f) }
    };

    vertexBuffer = app->getResources()->createDefaultBuffer(vertices, sizeof(vertices), "QuadVB");
    if (!vertexBuffer) {
		return false;
    }

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.StrideInBytes = sizeof(Vertex);
    vertexBufferView.SizeInBytes = sizeof(vertices);

    return true;
}

bool Exercise2::createRootSignature()
{
    CD3DX12_ROOT_PARAMETER rootParameters[3];
    rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);

    CD3DX12_DESCRIPTOR_RANGE srvRange;
    srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0);
    rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);

    CD3DX12_DESCRIPTOR_RANGE sampRange;
    sampRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0, 0);
    rootParameters[2].InitAsDescriptorTable(1, &sampRange, D3D12_SHADER_VISIBILITY_PIXEL);

    CD3DX12_ROOT_SIGNATURE_DESC desc = {};
    desc.Init(3, rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr))) {
        return false;
    }

    return SUCCEEDED(app->getD3D12()->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature)));
}

bool Exercise2::createPSO()
{
    D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };

    auto dataVS = DX::ReadData(L"Exercise2VS.cso");
    auto dataPS = DX::ReadData(L"Exercise2PS.cso");

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.InputLayout = { inputLayout, UINT(std::size(inputLayout)) };
    psoDesc.pRootSignature = rootSignature.Get();
    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.DSVFormat = ModuleD3D12::DEPTH_FORMAT;
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

    return SUCCEEDED(app->getD3D12()->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
}

void Exercise2::drawSamplerUI()
{
    static const char* filterNames[] = { "Point", "Linear", "Anisotropic (16x)" };
    static const char* addressNames[] = { "Wrap", "Mirror", "Clamp", "Border" };

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.75f, vp->WorkPos.y + vp->WorkSize.y * 0.83f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Texture Sampler")){
        ImGui::Combo("Filter", &filterMode, filterNames, IM_ARRAYSIZE(filterNames));
        ImGui::Combo("Address mode", &addressMode, addressNames, IM_ARRAYSIZE(addressNames));
    }
    ImGui::End();
}

void Exercise2::render()
{
    ModuleD3D12* d3d12 = app->getD3D12();
    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

    commandList->Reset(d3d12->getCommandAllocator(), pso.Get());
    drawSamplerUI();

    auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

    D3D12_RESOURCE_DESC target = d3d12->getBackBuffer()->GetDesc();
    D3D12_VIEWPORT viewport{ 0.0f, 0.0f, float(target.Width), float(target.Height), 0.0f, 1.0f };
    D3D12_RECT scissor{ 0, 0, LONG(target.Width), LONG(target.Height) };

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getRenderTargetDescriptor();
    D3D12_CPU_DESCRIPTOR_HANDLE dsv = d3d12->getDepthStencilDescriptor();      
    float clearColor[] = { 0.2f, 0.2f, 0.2f, 1.0f };

    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);
    commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);                      
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
    commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);   

    ModuleCamera* camera = app->getCamera();

    Matrix model = Matrix::Identity;
    Matrix view = camera->getView();

    float aspect = float(target.Width) / float(target.Height);
    Matrix proj = camera->getProjection(aspect);

    Matrix mvp = (model * view * proj).Transpose();

    commandList->SetGraphicsRootSignature(rootSignature.Get());
    commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

    if (texture){
        ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
        ModuleSampler* samplers = app->getSampler();

        ID3D12DescriptorHeap* heaps[] = { descriptors->getHeap(), samplers->getHeap() };
        commandList->SetDescriptorHeaps(2, heaps);
        commandList->SetGraphicsRootDescriptorTable(1, descriptors->getGPUHandle(textureSRV));
        commandList->SetGraphicsRootDescriptorTable(2, samplers->getGPUHandle(filterMode, addressMode));

        commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
        commandList->DrawInstanced(6, 1, 0, 0);
    }

    dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
    dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);

    debugDraw->record(commandList, UINT(target.Width), UINT(target.Height), view, proj);

    commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    d3d12->getImGuiPass()->record(commandList);

    barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    if (SUCCEEDED(commandList->Close())){
        ID3D12CommandList* lists[] = { commandList };
        d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);
    }
}