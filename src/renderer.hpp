#pragma once
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>

void Renderer_Init(IDXGISwapChain* swapChain, ID3D11Device* device,
                    ID3D11DeviceContext* context, HWND gameWindow);
void Renderer_RenderFrame();
void Renderer_InvalidateDeviceObjects();
void Renderer_Shutdown();

// WndProc subclass so ImGui gets input when the menu is open; falls through
// to the game's original WndProc otherwise.
LRESULT CALLBACK Renderer_WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
