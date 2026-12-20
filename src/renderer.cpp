#include "renderer.hpp"
#include "esp.hpp"
#include "build_check.hpp"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static ID3D11Device*           s_Device  = nullptr;
static ID3D11DeviceContext*    s_Context = nullptr;
static IDXGISwapChain*         s_SwapChain = nullptr;
static ID3D11RenderTargetView* s_RenderTargetView = nullptr;
static HWND                    s_GameWindow = nullptr;
static WNDPROC                 s_OriginalWndProc = nullptr;
static bool                    s_Ready = false;
static bool                    s_EspEnabled = true; // Insert key toggles this

static void CreateRenderTarget()
{
	ID3D11Texture2D* backBuffer = nullptr;
	s_SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backBuffer));
	if (backBuffer)
	{
		s_Device->CreateRenderTargetView(backBuffer, nullptr, &s_RenderTargetView);
		backBuffer->Release();
	}
}

void Renderer_InvalidateDeviceObjects()
{
	if (s_RenderTargetView)
	{
		s_RenderTargetView->Release();
		s_RenderTargetView = nullptr;
	}
}

LRESULT CALLBACK Renderer_WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
	return CallWindowProcW(s_OriginalWndProc, hWnd, msg, wParam, lParam);
}

void Renderer_Init(IDXGISwapChain* swapChain, ID3D11Device* device,
                    ID3D11DeviceContext* context, HWND gameWindow)
{
	if (s_Ready) return;

	s_SwapChain  = swapChain;
	s_Device     = device;
	s_Context    = context;
	s_GameWindow = gameWindow;

	CreateRenderTarget();

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

	// Subclass the game's window so ImGui_ImplWin32_WndProcHandler sees
	// messages; we never swallow them (always forward to the original
	// WndProc), since this is boxes-only and needs no menu input capture.
	s_OriginalWndProc = reinterpret_cast<WNDPROC>(
		SetWindowLongPtrW(gameWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(Renderer_WndProc)));

	ImGui_ImplWin32_Init(gameWindow);
	ImGui_ImplDX11_Init(s_Device, s_Context);

	g_BuildValidated = ValidateModuleRanges();

	s_Ready = true;
}

void Renderer_RenderFrame()
{
	if (!s_Ready) return;

	if (GetAsyncKeyState(VK_INSERT) & 1)
		s_EspEnabled = !s_EspEnabled;

	if (!s_RenderTargetView)
		CreateRenderTarget();

	// Re-check module ranges periodically is unnecessary (modules don't
	// move once loaded); validated once at init. If it failed, we still
	// pump ImGui frames (so hooks stay alive / debuggable) but draw nothing.
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	if (s_EspEnabled && g_BuildValidated)
	{
		RECT rect{};
		GetClientRect(s_GameWindow, &rect);
		int screenW = rect.right - rect.left;
		int screenH = rect.bottom - rect.top;

		if (screenW > 0 && screenH > 0)
		{
			std::vector<EspBoxEntry> boxes;
			CollectEspBoxes(boxes, screenW, screenH);

			ImDrawList* draw = ImGui::GetBackgroundDrawList();
			for (const auto& box : boxes)
			{
				ImU32 color = IM_COL32(255, 60, 60, 255); // flat color; team-color split is a one-line change, not done by default
				draw->AddRect(ImVec2(box.topLeft.x, box.topLeft.y),
				              ImVec2(box.bottomRight.x, box.bottomRight.y),
				              color, 0.f, 0, 1.5f);
			}
		}
	}
	else if (!g_BuildValidated)
	{
		// Visible, impossible-to-miss signal rather than silently drawing
		// nothing: offsets did not validate against this client.dll.
		ImDrawList* draw = ImGui::GetBackgroundDrawList();
		draw->AddText(ImVec2(10, 10), IM_COL32(255, 255, 0, 255),
			"[cs2-esp] offsets did NOT validate against this client.dll - ESP disabled. Re-dump offsets.");
	}

	ImGui::Render();
	s_Context->OMSetRenderTargets(1, &s_RenderTargetView, nullptr);
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void Renderer_Shutdown()
{
	if (!s_Ready) return;

	if (s_OriginalWndProc)
		SetWindowLongPtrW(s_GameWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s_OriginalWndProc));

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	Renderer_InvalidateDeviceObjects();
	s_Ready = false;
}
