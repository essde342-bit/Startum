#pragma once
#include "sdk.hpp"
#include "offsets.hpp"
#include <cmath>
#include <vector>

struct EspBoxEntry
{
	Vector2 topLeft;
	Vector2 bottomRight;
	int     health  = 0;
	int     team    = 0;
};

// World-to-screen with CS2's row-major ViewMatrix. Points with clip w below
// epsilon are behind the camera and are rejected.
inline bool WorldToScreen(const Vector3& world, Vector2& screen,
                          const ViewMatrix& vm, int screenW, int screenH)
{
	const float* m = vm.m;

	const float clipX = m[0] * world.x + m[1] * world.y + m[2]  * world.z + m[3];
	const float clipY = m[4] * world.x + m[5] * world.y + m[6]  * world.z + m[7];
	const float clipW = m[12] * world.x + m[13] * world.y + m[14] * world.z + m[15];

	if (!(clipW >= 0.01f))   // also rejects NaN
		return false;

	screen.x = (screenW / 2.f) + (clipX / clipW) * (screenW / 2.f);
	screen.y = (screenH / 2.f) - (clipY / clipW) * (screenH / 2.f);
	return true;
}

// Plausible user-mode pointer: rejects null and small integers that a torn
// or misaligned read would produce.
inline bool IsPlausiblePtr(uintptr_t p)
{
	return p >= 0x10000 && p < 0x00007FFFFFFFFFFFull;
}

// CS2 entity list: chunk array -> chunk -> entity identity slot. The layout
// constants live in Offsets::EntityListLayout_UNVERIFIED; verify them in
// ReClass before trusting this (steps are in offsets.hpp).
inline uintptr_t GetEntityByIndex(uintptr_t entitySystem, int index)
{
	using namespace Offsets::EntityListLayout_UNVERIFIED;
	if (index < 0 || index > 0x7FFF) return 0;

	const uintptr_t chunkArray = Read<uintptr_t>(entitySystem + kChunkPtrOffset);
	if (!IsPlausiblePtr(chunkArray)) return 0;

	const uintptr_t chunk = Read<uintptr_t>(chunkArray + kChunkPtrStride * (index / kEntitiesPerChunk));
	if (!IsPlausiblePtr(chunk)) return 0;

	const uintptr_t entity = Read<uintptr_t>(chunk + kEntityStride * (index % kEntitiesPerChunk));
	return IsPlausiblePtr(entity) ? entity : 0;
}

// CHandle<T>: low 15 bits are the entity index, 0xFFFFFFFF is invalid.
inline uintptr_t ResolveHandle(uintptr_t entitySystem, uint32_t handle)
{
	if (handle == 0xFFFFFFFFu) return 0;
	return GetEntityByIndex(entitySystem, static_cast<int>(handle & 0x7FFFu));
}

// Player controllers occupy entity indices 1..64 on CS2 (max 64 players).
// The pawn each controller owns is found through m_hPlayerPawn.
inline constexpr int kMaxPlayerIndex = 64;

// Fills `out` with one box per living enemy pawn. Anything unreadable, dead,
// local or out of view is skipped, never treated as an error.
inline void CollectEspBoxes(std::vector<EspBoxEntry>& out, int screenW, int screenH)
{
	out.clear();

	const uintptr_t clientBase = GetModuleBase(L"client.dll");
	if (!clientBase) return;

	const uintptr_t entitySystem = Read<uintptr_t>(clientBase + Offsets::Client::dwEntityList);
	const uintptr_t localPawn    = Read<uintptr_t>(clientBase + Offsets::Client::dwLocalPlayerPawn);
	const uintptr_t localCtrl    = Read<uintptr_t>(clientBase + Offsets::Client::dwLocalPlayerController);
	if (!IsPlausiblePtr(entitySystem) || !IsPlausiblePtr(localPawn) || !IsPlausiblePtr(localCtrl))
		return;

	// Highest index is a field of the CGameEntitySystem object itself, so it
	// is read through the pointer, not from the module image.
	int highest = Read<int32_t>(entitySystem + Offsets::Client::dwGameEntitySystem_highestEntityIndex);
	if (highest <= 0) return;
	if (highest > kMaxPlayerIndex) highest = kMaxPlayerIndex;

	const ViewMatrix vm = Read<ViewMatrix>(clientBase + Offsets::Client::dwViewMatrix);
	const int localTeam = Read<uint8_t>(localPawn + Offsets::Client::m_iTeamNum);

	for (int i = 1; i <= highest; ++i)
	{
		const uintptr_t controller = GetEntityByIndex(entitySystem, i);
		if (!controller || controller == localCtrl) continue;

		const uint32_t pawnHandle = Read<uint32_t>(controller + Offsets::Client::m_hPlayerPawn);
		const uintptr_t pawn = ResolveHandle(entitySystem, pawnHandle);
		if (!pawn || pawn == localPawn) continue;

		if (Read<uint8_t>(pawn + Offsets::Client::m_lifeState) != 0) continue;   // 0 == alive

		const int32_t health = Read<int32_t>(pawn + Offsets::Client::m_iHealth);
		if (health <= 0 || health > 1000) continue;

		const int team = Read<uint8_t>(pawn + Offsets::Client::m_iTeamNum);
		if (team == localTeam) continue;   // default boxes are enemy-only

		const uintptr_t sceneNode = Read<uintptr_t>(pawn + Offsets::Client::m_pGameSceneNode);
		if (!IsPlausiblePtr(sceneNode)) continue;

		const Vector3 feet       = Read<Vector3>(sceneNode + Offsets::Client::m_vecAbsOrigin);
		const Vector3 viewOffset = Read<Vector3>(pawn + Offsets::Client::m_vecViewOffset);
		if (!std::isfinite(feet.x) || !std::isfinite(feet.y) || !std::isfinite(feet.z)) continue;
		if (!std::isfinite(viewOffset.z)) continue;

		const Vector3 head = feet + viewOffset;

		Vector2 feetScreen{}, headScreen{};
		if (!WorldToScreen(feet, feetScreen, vm, screenW, screenH)) continue;
		if (!WorldToScreen(head, headScreen, vm, screenW, screenH)) continue;

		const float height = feetScreen.y - headScreen.y;
		if (!(height > 1.f)) continue;
		const float width = height * 0.55f;

		EspBoxEntry entry;
		entry.topLeft     = { headScreen.x - width / 2.f, headScreen.y };
		entry.bottomRight = { headScreen.x + width / 2.f, feetScreen.y };
		entry.health      = health;
		entry.team        = team;
		out.push_back(entry);
	}
}
