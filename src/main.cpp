#include <Windows.h>
#include <cstdio>
#include "hooks.hpp"

// The DLL stays loaded for the life of the process. Unhooking from DllMain
// runs under the loader lock and can crash while a Present call is still
// in flight, so there is deliberately no teardown on DLL_PROCESS_DETACH.

static DWORD WINAPI MainThread(LPVOID)
{
	AllocConsole();
	FILE* out = nullptr;
	freopen_s(&out, "CONOUT$", "w", stdout);
	printf("[cs2-esp] injected, installing hooks...\n");

	if (!Hooks_Install())
	{
		printf("[cs2-esp] Hooks_Install failed. Details in OutputDebugString (DebugView).\n");
		return 1;
	}

	printf("[cs2-esp] hooks installed. INSERT toggles ESP.\n");
	printf("[cs2-esp] This DLL is not unloadable: close the game to remove it.\n");
	return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		DisableThreadLibraryCalls(hModule);
		HANDLE thread = CreateThread(nullptr, 0, MainThread, nullptr, 0, nullptr);
		if (thread)
			CloseHandle(thread);
	}
	return TRUE;
}
