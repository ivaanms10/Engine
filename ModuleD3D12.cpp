#include "Globals.h"
#include "ModuleD3D12.h"
#include "imgui.h"
#include "Application.h"
#include "ModuleResources.h"
#include "ReadData.h"

//Constructor
ModuleD3D12::ModuleD3D12(HWND hWnd) : hWnd(hWnd)
{
}

//Destructor
ModuleD3D12::~ModuleD3D12()
{
}


bool ModuleD3D12::init()
{
	LOG("ModuleD3D12 init");
	OutputDebugStringA("ModuleD3D12 init\n");

	#if defined(_DEBUG)
		ComPtr<ID3D12Debug> debugInterface;
		D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface));
		debugInterface->EnableDebugLayer();
	#endif
		
	//We create the factory.
	#if defined(_DEBUG)
		CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&factory));
	#else
		CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
	#endif

	//We create the adapter.
	factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));

	//We create the device.
	D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device));

	#if defined(_DEBUG)
		ComPtr<ID3D12InfoQueue> infoQueue;
		device.As(&infoQueue);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
	#endif

	//We call the methods to create the command queue, swap chain, RTVs, command objects and fence.
	createCommandQueue();
	createSwapChain();
	createRTVs();
	createDepthStencil();
	createCommandObjects();
	createFence();

	//We create the ImGuiPass object.
	imguiPass = std::make_unique<ImGuiPass>(device.Get(), hWnd);

	return true;
}


bool ModuleD3D12::cleanUp()
{
	waitForGPU();
	imguiPass.reset();
	return true;
}

//Method to create the command queue.
void ModuleD3D12::createCommandQueue()
{
	D3D12_COMMAND_QUEUE_DESC desc = {};
	desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	device->CreateCommandQueue(&desc, IID_PPV_ARGS(&commandQueue));
}

//Method to create the swap chain.
void ModuleD3D12::createSwapChain()
{

	RECT rc;
	GetClientRect(hWnd, &rc);
	DXGI_SWAP_CHAIN_DESC1 desc = {};

	desc.Width = rc.right - rc.left;
	desc.Height = rc.bottom - rc.top;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.Stereo = FALSE;
	desc.SampleDesc.Count = 1;
	desc.SampleDesc.Quality = 0;
	desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	desc.BufferCount = FRAME_COUNT;
	desc.Scaling = DXGI_SCALING_STRETCH;
	desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	desc.Flags = 0;

	ComPtr<IDXGISwapChain1> swapChain1;
	factory->CreateSwapChainForHwnd(commandQueue.Get(), hWnd, &desc, nullptr, nullptr, &swapChain1);
	swapChain1.As(&swapChain);
}

//Method to create the RTVs.
void ModuleD3D12::createRTVs()
{
	D3D12_DESCRIPTOR_HEAP_DESC desc = {};
	desc.NumDescriptors = FRAME_COUNT;
	desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&rtvHeap));
	rtvSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	
	for (UINT i = 0; i < FRAME_COUNT; ++i){
		swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]));
		CD3DX12_CPU_DESCRIPTOR_HANDLE handle(rtvHeap->GetCPUDescriptorHandleForHeapStart(), i, rtvSize);
		device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, handle);
	}
}

//Method to create the depth stencil buffer and its view.
void ModuleD3D12::createDepthStencil()
{
	// El heap del DSV (no shader visible) solo se crea la primera vez
	if (!dsvHeap)
	{
		D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
		heapDesc.NumDescriptors = 1;
		heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&dsvHeap));
	}

	// Mismo tamaño que los back buffers
	D3D12_RESOURCE_DESC backDesc = backBuffers[0]->GetDesc();

	// Soltamos el buffer anterior (en resize) antes de crear el nuevo
	depthStencilBuffer.Reset();

	CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);
	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DEPTH_FORMAT, backDesc.Width, backDesc.Height,
		1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);

	// Valor de limpieza óptimo: 1.0 = plano lejano (con el test LESS por defecto)
	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DEPTH_FORMAT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;

	device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthStencilBuffer));
	depthStencilBuffer->SetName(L"Depth Buffer");

	// nullptr = descriptor por defecto
	device->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr, dsvHeap->GetCPUDescriptorHandleForHeapStart());

	LOG("Depth buffer created: %llux%u", backDesc.Width, backDesc.Height);
}

//Method to create the command objects.
void ModuleD3D12::createCommandObjects()
{
	for (UINT i = 0; i < FRAME_COUNT; ++i){
		device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocators[i]));
	}
	device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList));
}

//Method to create the fence.
void ModuleD3D12::createFence()
{
	device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
	fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
}

//Method to wait for a specific fence value.
void ModuleD3D12::waitForFence(UINT64 value)
{
	if (fence->GetCompletedValue() < value){
		fence->SetEventOnCompletion(value, fenceEvent);
		WaitForSingleObject(fenceEvent, INFINITE);
	}
}

//Method to wait for the GPU to finish its work.
void ModuleD3D12::waitForGPU()
{
	commandQueue->Signal(fence.Get(), ++fenceValue);
	waitForFence(fenceValue);
}

//Method to prepare the command list for rendering.
void ModuleD3D12::preRender()
{
	currentIndex = swapChain->GetCurrentBackBufferIndex();
	waitForFence(fenceValues[currentIndex]);
	allocators[currentIndex]->Reset();

	imguiPass->startFrame();
}

//Method to present the rendered frame and signal the fence.
void ModuleD3D12::postRender()
{
	swapChain->Present(1, 0);
	commandQueue->Signal(fence.Get(), ++fenceValue);
	fenceValues[currentIndex] = fenceValue;
}

// Method to handle window resizing.
void ModuleD3D12::resize()
{
	if (!swapChain) { return; }

	RECT rc;
	GetClientRect(hWnd, &rc);
	UINT width = rc.right - rc.left;
	UINT height = rc.bottom - rc.top;
	if (width == 0 || height == 0){ return; }

	waitForGPU();

	// Hay que soltar los back buffers antes de ResizeBuffers
	for (UINT i = 0; i < FRAME_COUNT; ++i) {
		backBuffers[i].Reset();
	}

	if (SUCCEEDED(swapChain->ResizeBuffers(FRAME_COUNT, width, height, DXGI_FORMAT_UNKNOWN, 0))) {
		createRTVs();
		createDepthStencil();
	}
}

//Method to get the render target descriptor for the current back buffer.
D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getRenderTargetDescriptor() const
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(rtvHeap->GetCPUDescriptorHandleForHeapStart(), currentIndex, rtvSize);
}

//Method to get the depth stencil descriptor.
D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getDepthStencilDescriptor() const
{
	return dsvHeap->GetCPUDescriptorHandleForHeapStart();
}