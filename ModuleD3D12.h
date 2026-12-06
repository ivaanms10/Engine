#pragma once

#include "Module.h"
#include "ImGuiPass.h"

class ModuleD3D12 : public Module
{
public:
	static constexpr DXGI_FORMAT DEPTH_FORMAT = DXGI_FORMAT_D32_FLOAT;

	ModuleD3D12(HWND hWnd);
	~ModuleD3D12() override;

	virtual bool init() override;
	virtual bool cleanUp() override;

	virtual void preRender() override;
	virtual void postRender() override;
	void createCommandQueue();
	void createSwapChain();
	void createRTVs();
	void createCommandObjects();
	void createFence();
	void waitForFence(UINT64 value);
	void waitForGPU();
	void resize();
	void createDepthStencil();

	ID3D12Device5* getDevice() const { return device.Get(); }
	ID3D12CommandQueue* getCommandQueue() const { return commandQueue.Get(); }
	IDXGIAdapter4* getAdapter() const { return adapter.Get(); }

	ID3D12GraphicsCommandList* getCommandList() const { return commandList.Get(); }
	ID3D12CommandAllocator* getCommandAllocator() const { return allocators[currentIndex].Get(); }
	ID3D12Resource* getBackBuffer() const { return backBuffers[currentIndex].Get(); }
	ImGuiPass* getImGuiPass() const { return imguiPass.get(); }
	D3D12_CPU_DESCRIPTOR_HANDLE getRenderTargetDescriptor() const;
	D3D12_CPU_DESCRIPTOR_HANDLE getDepthStencilDescriptor() const;

private: 
	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter4> adapter;
	ComPtr<ID3D12Device5> device;

	std::unique_ptr<ImGuiPass> imguiPass;

	static const UINT FRAME_COUNT = 2;
	HWND hWnd = nullptr;
	ComPtr<ID3D12CommandQueue> commandQueue;
	ComPtr<IDXGISwapChain3> swapChain;
	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	ComPtr<ID3D12DescriptorHeap> dsvHeap;
	ComPtr<ID3D12Resource> depthStencilBuffer;
	ComPtr<ID3D12Resource> backBuffers[FRAME_COUNT];
	ComPtr<ID3D12CommandAllocator> allocators[FRAME_COUNT];
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12Fence> fence;

	HANDLE fenceEvent = nullptr;
	UINT64 fenceValue = 0;
	UINT64 fenceValues[FRAME_COUNT] = {};
	UINT rtvSize = 0;
	UINT currentIndex = 0;
};

