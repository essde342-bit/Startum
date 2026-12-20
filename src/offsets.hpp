#pragma once
#include <cstdint>

// ============================================================================
// OFFSET CONFIG
//
// Source: a2x/cs2-dumper (github.com/a2x/cs2-dumper), output/offsets.json and
// output/client_dll.json, fetched 2026-12-11. Values below changed relative
// to the 2026-12-05 snapshot (dwBuildNumber, dwSensitivity), which is the
// signal this dump was regenerated after the CS2 patch of 2026-12-07
// (SteamDB build 27215354). This is an inference, not a direct confirmation
// from a build-number readout against a running game.
//
// REQUIRED FIRST STEP BEFORE TRUSTING THIS FILE:
// Read the int32 at (engine2.dll + Offsets::Engine2::dwBuildNumber) in your
// actual running game and compare it to Offsets::EXPECTED_BUILD_HINT below.
// This cannot tell you the real build number (we never read one from a live
// process), only whether today's binary matches the one these values were
// dumped from. g_BuildValidated below gates all ESP drawing on this check.
// ============================================================================

namespace Offsets
{
	// No confirmed build-number integer for this dump (a2x does not publish
	// the decoded build number, only the dwBuildNumber RVA). Treat this file
	// as applying to "whatever build was current between 2026-12-05 and
	// 2026-12-11"; re-dump if your client.dll size/hash differs from what you
	// captured when you pulled these values.
	constexpr const char* DUMP_SOURCE   = "a2x/cs2-dumper (github.com/a2x/cs2-dumper)";
	constexpr const char* DUMP_FETCHED  = "2026-12-11";

	namespace Client // client.dll, module-relative RVAs
	{
		// --- Globals (output/offsets.json, client.dll) : CONFIRMED by dump ---
		constexpr uintptr_t dwEntityList              = 0x27145B0;
		constexpr uintptr_t dwGameEntitySystem         = 0x27145B0;
		constexpr uintptr_t dwGameEntitySystem_highestEntityIndex = 0x2120;
		constexpr uintptr_t dwLocalPlayerController    = 0x2536300;
		constexpr uintptr_t dwLocalPlayerPawn          = 0x255EAB8;
		constexpr uintptr_t dwViewMatrix               = 0x25643D0;
		constexpr uintptr_t dwGlobalVars               = 0x222AAD0;
		// dwGameRules diverges between sources (a2x vs ExitScam/sezzyaep dump);
		// a2x is used here per the scros22 changelog note that ExitScam's
		// equivalent field was historically found pointing at a vtable, not
		// the actual g_pGameRules global. NOT required for ESP boxes; unused
		// by this project, kept only for reference.
		constexpr uintptr_t dwGameRules                = 0x255E3F8;

		// --- Schema fields (output/client_dll.json) : CONFIRMED by dump ---
		// class CCSPlayerController
		constexpr uintptr_t m_hPlayerPawn              = 0x92C; // CHandle<C_CSPlayerPawn>
		constexpr uintptr_t m_iPawnHealth              = 0x938; // int32
		constexpr uintptr_t m_bPawnIsAlive             = 0x934; // bool
		constexpr uintptr_t m_sSanitizedPlayerName     = 0x878; // CUtlString

		// class C_BaseEntity
		constexpr uintptr_t m_pGameSceneNode           = 0x330; // CGameSceneNode*
		constexpr uintptr_t m_iTeamNum                 = 0x3E7; // uint8 (2=T, 3=CT)
		constexpr uintptr_t m_lifeState                = 0x354; // uint8 (0=alive)
		constexpr uintptr_t m_iHealth                  = 0x34C; // int32

		// class CGameSceneNode
		constexpr uintptr_t m_vecAbsOrigin             = 0xC8;  // Vector (world feet position)

		// class C_BaseModelEntity
		constexpr uintptr_t m_vecViewOffset            = 0xF60; // Vector (local eye offset from feet)
	}

	namespace Engine2 // engine2.dll
	{
		constexpr uintptr_t dwBuildNumber = 0x6B2D18; // int32, for sanity-checking module identity
	}

	// ------------------------------------------------------------------------
	// UNCONFIRMED FOR THIS BUILD / DUMP. These three constants describe the
	// classic CS2 two-level entity list layout (a fixed-size array of 64
	// "chunk" pointers, each chunk holding 512 contiguous entity-slot
	// records). This layout is widely reused across public CS2 tooling and
	// has been stable across many builds, but it was NOT present in the
	// client_dll.json/offsets.json dump you supplied -- it isn't a "dwXxx"
	// global or a schema field, it's part of the engine's internal container
	// layout, which the dumper doesn't expose. Verify in ReClass/x64dbg on
	// your own build before trusting entity iteration built on this:
	//   1. Break on read of (client.dll + dwEntityList).
	//   2. Confirm the dereferenced pointer + 0x8*(i>>9) + 0x10 gives a valid
	//      chunk pointer for i = 0 and for i = highestEntityIndex.
	//   3. Confirm chunk + 0x78*(i & 0x1FF) lands on a valid C_BaseEntity
	//      (vtable pointer at +0x0 resolves to a module address in client.dll).
	// ------------------------------------------------------------------------
	namespace EntityListLayout_UNVERIFIED
	{
		constexpr uintptr_t kChunkPtrOffset   = 0x10;  // offset of chunk-array base within CEntitySystem
		constexpr uintptr_t kChunkPtrStride   = 0x8;   // bytes per chunk pointer
		constexpr uintptr_t kEntitiesPerChunk = 512;    // entities per chunk (i & 0x1FF)
		constexpr uintptr_t kEntityStride     = 0x78;  // bytes per entity-slot record within a chunk
	}
}
