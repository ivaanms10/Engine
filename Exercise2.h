#pragma once

#include "Module.h"
#include "DebugDrawPass.h" 
#include "ModuleSampler.h"
#include "Model.h"
#include "ImGuizmo.h"

class Exercise2 : public Module
{
public:
    bool init() override;
    void render() override;

private:
    bool createRootSignature();
    bool createPSO();
    void drawOptionsUI();
    void drawGizmo(const Matrix& view, const Matrix& proj);

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
    std::unique_ptr<DebugDrawPass> debugDraw;
    Model model;
    int filterMode = ModuleSampler::FILTER_LINEAR;
    int addressMode = ModuleSampler::ADDRESS_WRAP;
    bool showGrid = true;
    bool showAxis = true;
    bool showGizmo = true;
    ImGuizmo::OPERATION gizmoOperation = ImGuizmo::TRANSLATE;
};