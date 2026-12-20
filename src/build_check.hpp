#pragma once
#include "sdk.hpp"
#include "offsets.hpp"
#include <cstdio>

// Sanity gate: every offset we dereference must land inside the real
// client.dll image. Image size comes from the PE header of the loaded module,
// so this needs no psapi.
//
// It does NOT prove the field offsets are still semantically correct after a
// patch. g_BuildValidated means "the configured RVAs resolve inside client.dll",
// not "confirmed for this build".

inline bool g_BuildValidated = false;

inline bool ValidateModuleRanges()
{
	HMODULE clientMod = GetModuleHandleW(L"client.dll");
	HMODULE engineMod = GetModuleHandleW(L"engine2.dll");
	if (!clientMod || !engineMod)
	{
		OutputDebugStringA("[cs2-esp] client.dll or engine2.dll not loaded yet.\n");
		return false;
	}

	const uintptr_t clientBase = reinterpret_cast<uintptr_t>(clientMod);
	const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(clientBase);
	if (dos->e_magic != IMAGE_DOS_SIGNATURE)
	{
		OutputDebugStringA("[cs2-esp] client.dll has no DOS header.\n");
		return false;
	}

	const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(clientBase + dos->e_lfanew);
	if (nt->Signature != IMAGE_NT_SIGNATURE)
	{
		OutputDebugStringA("[cs2-esp] client.dll has no PE signature.\n");
		return false;
	}

	const uint32_t sizeOfImage = nt->OptionalHeader.SizeOfImage;
	auto inImage = [sizeOfImage](uintptr_t rva) { return rva != 0 && rva < sizeOfImage; };

	const bool ok =
		inImage(Offsets::Client::dwEntityList) &&
		inImage(Offsets::Client::dwGameEntitySystem) &&
		inImage(Offsets::Client::dwLocalPlayerController) &&
		inImage(Offsets::Client::dwLocalPlayerPawn) &&
		inImage(Offsets::Client::dwViewMatrix);

	if (!ok)
	{
		char buf[256];
		sprintf_s(buf, "[cs2-esp] offset range check FAILED. client.dll SizeOfImage=0x%X. "
			"Offsets do not fit this client.dll -- re-dump.\n", sizeOfImage);
		OutputDebugStringA(buf);
		return false;
	}

	OutputDebugStringA("[cs2-esp] offset range check passed (RVAs inside client.dll). "
		"This does NOT confirm field semantics.\n");
	return true;
}
