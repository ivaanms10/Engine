#pragma once

#include "Globals.h"

#include <array>
#include <vector>
#include <chrono>

class Module;
class ModuleD3D12;
class ModuleResources;
class ModuleCamera;
class ModuleShaderDescriptors;
class ModuleSampler;

class Application
{
public:

	Application(int argc, wchar_t** argv, void* hWnd);
	~Application();

	bool         init();
	void         update();
	bool         cleanUp();

    
    float                       getFPS() const { return 1000.0f * float(MAX_FPS_TICKS) / tickSum; }
    float                       getAvgElapsedMs() const { return tickSum / float(MAX_FPS_TICKS); }
    uint64_t                    getElapsedMilis() const { return elapsedMilis; }

    bool                        isPaused() const { return paused; }
    bool                        setPaused(bool p) { paused = p; return paused; }

	ModuleD3D12* getD3D12() const { return d3d12; } //Method to get the pointer to the D3D12 module.
	ModuleResources* getResources() const { return resources; } //Method to get the pointer to the Resources module.
    ModuleCamera* getCamera() const { return camera; } //Method to get the pointer to the Camera module.
	ModuleShaderDescriptors* getShaderDescriptors() const { return shaderDescriptors; } //Method to get the pointer to the ShaderDescriptors module.
	ModuleSampler* getSampler() const { return sampler; } //Method to get the pointer to the Sampler module.

private:
    enum { MAX_FPS_TICKS = 30 };
    typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

    std::vector<Module*> modules;

    uint64_t  lastMilis = 0;
    TickList  tickList = {};
    uint64_t  tickIndex = 0;
    uint64_t  tickSum = 0;
    uint64_t  elapsedMilis = 0;
    bool      paused = false;

    ModuleD3D12* d3d12 = nullptr; //Pointer to the D3D12 module.
	ModuleResources* resources = nullptr; //Pointer to the Resources module.
    ModuleCamera* camera = nullptr; //Pointer to the Camera module.
    ModuleShaderDescriptors* shaderDescriptors = nullptr; //Pointer to the Shader Descriptors module.
	ModuleSampler* sampler = nullptr; //Pointer to the Sampler module.
};

extern Application* app;