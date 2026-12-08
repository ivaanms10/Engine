#pragma once

#include "Module.h"
#include "DebugDrawPass.h" 

class Exercise2 : public Module
{
public:
    bool init() override;
    void render() override;

private:
    bool createVertexBuffer();
    bool createRootSignature();
    bool createPSO();

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
    std::unique_ptr<DebugDrawPass> debugDraw;
    ComPtr<ID3D12Resource> texture;
    UINT textureSRV = 0;
};