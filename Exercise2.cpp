#include "Globals.h"
#include "Exercise2.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "ReadData.h"
#include "imgui.h"
#include "ModuleCamera.h"
#include "ModuleShaderDescriptors.h"
#include "ModuleSampler.h"

#include <filesystem>

namespace
{
    enum RootParameter
    {
        ROOT_MVP = 0,           
        ROOT_MATERIAL,          
        ROOT_TEXTURE,           
        ROOT_SAMPLER,           
        ROOT_COUNT
    };

    struct SamplerPreset
    {
        const char* name;
        int filter;
        int address;
    };

    constexpr SamplerPreset SAMPLER_PRESETS[] =
    {
        { "Linear / Wrap",  ModuleSampler::FILTER_LINEAR, ModuleSampler::ADDRESS_WRAP  },
        { "Linear / Clamp", ModuleSampler::FILTER_LINEAR, ModuleSampler::ADDRESS_CLAMP },
        { "Point / Wrap",   ModuleSampler::FILTER_POINT,  ModuleSampler::ADDRESS_WRAP  },
        { "Point / Clamp",  ModuleSampler::FILTER_POINT,  ModuleSampler::ADDRESS_CLAMP }
    };

    struct GizmoOperation
    {
        const char* name;
        ImGuizmo::OPERATION operation;
    };

    constexpr GizmoOperation GIZMO_OPERATIONS[] =
    {
        { "Translate", ImGuizmo::TRANSLATE },
        { "Rotate",    ImGuizmo::ROTATE    },
        { "Scale",     ImGuizmo::SCALE     }
    };

    const char* const FILTER_NAMES[] = { "Point", "Linear", "Anisotropic (16x)" };
    const char* const ADDRESS_NAMES[] = { "Wrap", "Mirror", "Clamp", "Border" };
}

// Initializes the exercise by creating the vertex buffer, root signature, and PSO
bool Exercise2::init()
{
    if (!(createRootSignature() && createPSO())) {
        return false;
    }

    const std::string modelPath = std::filesystem::path(getResourcePath(L"Assets/Models/Duck/Duck.gltf")).string();
    if (!model.load(modelPath)) {
        LOG("Error: the model could not be loaded, only the grid and the axis will be shown");
    }

    ModuleD3D12* d3d12 = app->getD3D12();
    debugDraw = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue());

    return true;
}

// Creates the root signature for the graphics pipeline
bool Exercise2::createRootSignature()
{
    CD3DX12_ROOT_PARAMETER rootParameters[ROOT_COUNT] = {};

    CD3DX12_DESCRIPTOR_RANGE srvRange;
    srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0);

    CD3DX12_DESCRIPTOR_RANGE sampRange;
    sampRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0, 0);

    rootParameters[ROOT_MVP].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
    rootParameters[ROOT_MATERIAL].InitAsConstantBufferView(1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rootParameters[ROOT_TEXTURE].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
    rootParameters[ROOT_SAMPLER].InitAsDescriptorTable(1, &sampRange, D3D12_SHADER_VISIBILITY_PIXEL);

    CD3DX12_ROOT_SIGNATURE_DESC desc = {};
    desc.Init(ROOT_COUNT, rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr))) {
        return false;
    }

    return SUCCEEDED(app->getD3D12()->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature)));
}

// Creates the graphics pipeline state object (PSO)
bool Exercise2::createPSO()
{
    D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };

    auto dataVS = DX::ReadData(getResourcePath(L"Exercise2VS.cso").c_str());
    auto dataPS = DX::ReadData(getResourcePath(L"Exercise2PS.cso").c_str());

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
    psoDesc.RasterizerState.FrontCounterClockwise = TRUE;       // glTF front faces are counter-clockwise
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

    return SUCCEEDED(app->getD3D12()->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
}

// Draws the options window using ImGui
void Exercise2::drawOptionsUI()
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 10.0f, viewport->WorkPos.y + ImGui::GetFrameHeight() + 10.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Geometry Viewer Options", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);

        ImGui::Checkbox("Show grid", &showGrid);
        ImGui::Checkbox("Show axis", &showAxis);
        ImGui::Checkbox("Show gizmo", &showGizmo);

        ImGui::Separator();
        ImGui::Text("Model: %s (%zu meshes, %zu materials)", model.getName().c_str(),
            model.getMeshes().size(), model.getMaterialCount());

        for (size_t i = 0; i < std::size(GIZMO_OPERATIONS); ++i)
        {
            if (i > 0) {
                ImGui::SameLine();
            }
            if (ImGui::RadioButton(GIZMO_OPERATIONS[i].name, gizmoOperation == GIZMO_OPERATIONS[i].operation)) {
                gizmoOperation = GIZMO_OPERATIONS[i].operation;
            }
        }

        Vector3 translation = model.getTranslation();
        Vector3 rotation = model.getRotation();
        Vector3 scale = model.getScale();

        bool changed = false;
        changed |= ImGui::DragFloat3("Translation", &translation.x, 0.01f);
        changed |= ImGui::DragFloat3("Rotation", &rotation.x, 0.5f);
        changed |= ImGui::DragFloat3("Scale", &scale.x, 0.001f, 0.001f, 100.0f, "%.3f");

        if (changed) {
            model.setTransform(translation, rotation, scale);
        }

        ImGui::Separator();

        const char* preview = "Custom";
        for (const SamplerPreset& preset : SAMPLER_PRESETS)
        {
            if (preset.filter == filterMode && preset.address == addressMode) {
                preview = preset.name;
            }
        }

        if (ImGui::BeginCombo("Sampler", preview)) {
            for (const SamplerPreset& preset : SAMPLER_PRESETS)
            {
                const bool selected = (preset.filter == filterMode && preset.address == addressMode);
                if (ImGui::Selectable(preset.name, selected)) {
                    filterMode = preset.filter;
                    addressMode = preset.address;
                }
            }
            ImGui::EndCombo();
        }

        if (ImGui::TreeNode("Extra sampler options")) {
            ImGui::Combo("Filter", &filterMode, FILTER_NAMES, IM_ARRAYSIZE(FILTER_NAMES));
            ImGui::Combo("Address mode", &addressMode, ADDRESS_NAMES, IM_ARRAYSIZE(ADDRESS_NAMES));
            ImGui::TreePop();
        }
    }
    ImGui::End();
}

// Draws the gizmo using ImGuizmo
void Exercise2::drawGizmo(const Matrix& view, const Matrix& proj)
{
    if (!showGizmo || model.getMeshes().empty()) {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGuizmo::SetOrthographic(false);
    ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, viewport->Size.x, viewport->Size.y);

    Matrix modelMatrix = model.getModelMatrix();
    if (ImGuizmo::Manipulate(&view._11, &proj._11, gizmoOperation, ImGuizmo::WORLD, &modelMatrix._11)) {
        model.setModelMatrix(modelMatrix);
    }
}

// Renders the scene
void Exercise2::render()
{
    ModuleD3D12* d3d12 = app->getD3D12();
    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

    commandList->Reset(d3d12->getCommandAllocator(), pso.Get());

    const D3D12_RESOURCE_DESC target = d3d12->getBackBuffer()->GetDesc();

    const ModuleCamera* camera = app->getCamera();
    const Matrix view = camera->getView();
    const float aspect = float(target.Width) / float(target.Height);
    const Matrix proj = camera->getProjection(aspect);

    drawOptionsUI();
    drawGizmo(view, proj);

    auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &barrier);

    const D3D12_VIEWPORT viewport{ 0.0f, 0.0f, float(target.Width), float(target.Height), 0.0f, 1.0f };
    const D3D12_RECT scissor{ 0, 0, LONG(target.Width), LONG(target.Height) };

    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getRenderTargetDescriptor();
    const D3D12_CPU_DESCRIPTOR_HANDLE dsv = d3d12->getDepthStencilDescriptor();
    const float clearColor[] = { 0.2f, 0.2f, 0.2f, 1.0f };

    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);
    commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
    commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    const Matrix mvp = (model.getModelMatrix() * view * proj).Transpose();

    commandList->SetGraphicsRootSignature(rootSignature.Get());
    commandList->SetGraphicsRoot32BitConstants(ROOT_MVP, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

    const ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
    const ModuleSampler* samplers = app->getSampler();

    ID3D12DescriptorHeap* heaps[] = { descriptors->getHeap(), samplers->getHeap() };
    commandList->SetDescriptorHeaps(2, heaps);
    commandList->SetGraphicsRootDescriptorTable(ROOT_SAMPLER, samplers->getGPUHandle(filterMode, addressMode));

    for (const Mesh& mesh : model.getMeshes())
    {
        const BasicMaterial& material = model.getMaterial(mesh.getMaterialIndex());

        commandList->SetGraphicsRootConstantBufferView(ROOT_MATERIAL, material.getConstantBufferAddress());
        commandList->SetGraphicsRootDescriptorTable(ROOT_TEXTURE, material.getTextureHandle());
        mesh.draw(commandList);
    }

    if (showGrid) {
        dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
    }

    if (showAxis) {
        dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);
    }
    debugDraw->record(commandList, UINT(target.Width), UINT(target.Height), view, proj);

    commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    d3d12->getImGuiPass()->record(commandList);

    barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &barrier);

    if (SUCCEEDED(commandList->Close())) {
        ID3D12CommandList* lists[] = { commandList };
        d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);
    }
}