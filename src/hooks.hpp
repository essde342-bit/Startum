#pragma once
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>

// Finds Present's vtable slot (index 8) by creating a throwaway device +
// swapchain against the desktop window, reading its vtable pointer, then
// destroying it. This never touches the game's real swapchain until the
// MinHook detour is installed and the game calls Present itself.
bool Hooks_Install();
void Hooks_Uninstall();

// Set by the detour once we have the game's real swapchain/device/context;
// renderer.cpp waits on this before doing any ImGui setup.
extern ID3D11Device*        g_pDevice;
extern ID3D11DeviceContext* g_pContext;
extern IDXGISwapChain*      g_pSwapChain;
extern HWND                 g_GameWindow;
