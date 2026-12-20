#include "hooks.hpp"
#include "renderer.hpp"
#include <MinHook.h>
#include <cstdio>

ID3D11Device*        g_pDevice    = nullptr;
ID3D11DeviceContext* g_pContext   = nullptr;
IDXGISwapChain*      g_pSwapChain = nullptr;
HWND                 g_GameWindow = nullptr;

using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
static PresentFn oPresent = nullptr;

using ResizeBuffersFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
static ResizeBuffersFn oResizeBuffers = nullptr;

static bool  g_Initialized = false;

static HRESULT __stdcall hkPresent(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags)
{
	if (!g_Initialized)
	{
		g_pSwapChain = swapChain;
		swapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&g_pDevice));
		if (g_pDevice)
			g_pDevice->GetImmediateContext(&g_pContext);

		DXGI_SWAP_CHAIN_DESC desc{};
		swapChain->GetDesc(&desc);
		g_GameWindow = desc.OutputWindow;

		Renderer_Init(swapChain, g_pDevice, g_pContext, g_GameWindow);
		g_Initialized = true;
	}

	Renderer_RenderFrame();

	return oPresent(swapChain, syncInterval, flags);
}

static HRESULT __stdcall hkResizeBuffers(IDXGISwapChain* swapChain, UINT bufferCount,
                                          UINT width, UINT height, DXGI_FORMAT newFormat, UINT flags)
{
	// Buffers are being recreated (e.g. alt-tab, resolution change): release
	// our render-target view before the old buffers go away so we don't
	// hold a dangling reference, then let renderer.cpp recreate it lazily
	// on the next Present once the new buffers exist.
	Renderer_InvalidateDeviceObjects();
	return oResizeBuffers(swapChain, bufferCount, width, height, newFormat, flags);
}

// Creates a disposable device+swapchain bound to a throwaway window purely
// to read Present/ResizeBuffers out of the vtable. Nothing here is the
// game's real device; it's destroyed immediately after we've read the two
// function pointers we need.
static bool GetVTableAddresses(void** outPresent, void** outResizeBuffers)
{
	WNDCLASSEXW wc{ sizeof(WNDCLASSEXW), CS_CLASSDC, DefWindowProcW, 0, 0,
		GetModuleHandleW(nullptr), nullptr, nullptr, nullptr, nullptr,
		L"cs2esp_dummy", nullptr };
	RegisterClassExW(&wc);
	HWND dummyWnd = CreateWindowW(wc.lpszClassName, L"dummy", WS_OVERLAPPEDWINDOW,
		0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

	DXGI_SWAP_CHAIN_DESC sd{};
	sd.BufferCount = 1;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = dummyWnd;
	sd.SampleDesc.Count = 1;
	sd.Windowed = TRUE;
	sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

	D3D_FEATURE_LEVEL level;
	IDXGISwapChain* swapChain = nullptr;
	ID3D11Device* device = nullptr;
	ID3D11DeviceContext* context = nullptr;

	HRESULT hr = D3D11CreateDeviceAndSwapChain(
		nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
		nullptr, 0, D3D11_SDK_VERSION, &sd, &swapChain,
		&device, &level, &context);

	bool ok = false;
	if (SUCCEEDED(hr) && swapChain)
	{
		void** vtbl = *reinterpret_cast<void***>(swapChain);
		*outPresent = vtbl[8];        // IDXGISwapChain::Present
		*outResizeBuffers = vtbl[13]; // IDXGISwapChain::ResizeBuffers
		ok = true;
	}

	if (context) context->Release();
	if (device) device->Release();
	if (swapChain) swapChain->Release();
	DestroyWindow(dummyWnd);
	UnregisterClassW(wc.lpszClassName, wc.hInstance);

	return ok;
}

bool Hooks_Install()
{
	if (MH_Initialize() != MH_OK)
		return false;

	void* presentAddr = nullptr;
	void* resizeAddr = nullptr;
	if (!GetVTableAddresses(&presentAddr, &resizeAddr))
	{
		OutputDebugStringA("[cs2-esp] failed to resolve Present/ResizeBuffers vtable slots.\n");
		return false;
	}

	if (MH_CreateHook(presentAddr, &hkPresent, reinterpret_cast<void**>(&oPresent)) != MH_OK)
		return false;
	if (MH_CreateHook(resizeAddr, &hkResizeBuffers, reinterpret_cast<void**>(&oResizeBuffers)) != MH_OK)
		return false;

	if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK)
		return false;

	OutputDebugStringA("[cs2-esp] Present/ResizeBuffers hooks installed.\n");
	return true;
}

void Hooks_Uninstall()
{
	MH_DisableHook(MH_ALL_HOOKS);
	MH_Uninitialize();
}
