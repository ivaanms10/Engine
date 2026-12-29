#pragma once

#include "Module.h"
#include "DebugDrawPass.h" 
#include "ModuleSampler.h"
#include "Model.h"

class Exercise2 : public Module
{
public:
    bool init() override;
    void render() override;

private:
    bool createVertexBuffer();
    bool createRootSignature();
    bool createPSO();
    void drawOptionsUI();

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
    std::unique_ptr<DebugDrawPass> debugDraw;
    Model model;
    ComPtr<ID3D12Resource> texture;
    UINT textureSRV = 0;
    int filterMode = ModuleSampler::FILTER_LINEAR;
    int addressMode = ModuleSampler::ADDRESS_WRAP;
    bool showGrid = true;
    bool showAxis = true;
};