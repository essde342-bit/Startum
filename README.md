# cs2-esp — default enemy ESP boxes (internal DLL)

## Files delivered
- `src/offsets.hpp` — all game-specific constants, each tagged CONFIRMED (from a2x/cs2-dumper, fetched 2026-12-11) or UNCONFIRMED (classic entity-list container layout, not present in the dump — see file for the exact ReClass steps to verify it).
- `src/sdk.hpp`, `src/esp.hpp` — math, entity iteration, world-to-screen.
- `src/build_check.hpp` — module-range sanity gate; disables drawing (and shows an on-screen warning) if the configured offsets don't land inside `client.dll`.
- `src/hooks.cpp/.hpp` — `Present`/`ResizeBuffers` hook via MinHook.
- `src/renderer.cpp/.hpp` — ImGui DX11 overlay, draws boxes on `GetBackgroundDrawList()`.
- `src/main.cpp` — `DllMain`, console log, Insert-key toggle.
- `CMakeLists.txt` — pulls ImGui `v1.91.1` and MinHook `v1.3.3` via `FetchContent` (pinned tags).
- `.github/workflows/build.yml` — builds `cs2_esp.dll` (x64, Release) on `windows-latest` and uploads it as an artifact.

## Build status
**Not built here.** This container has no Windows/MSVC toolchain. Build with:
```
cmake -S . -B build -A x64
cmake --build build --config Release
```
or push to GitHub and download the `cs2_esp-dll` artifact from the Actions run.

## Checks to run first
1. Compare your `client.dll`'s size/hash to what you had when these offsets were fetched. If it differs, re-dump before trusting this file (see offsets.hpp header).
2. Inject, check the console for `offset range check passed` vs `FAILED` (also mirrored via `OutputDebugString`, viewable in DebugView).
3. If it fails, boxes stay off and an on-screen warning is drawn instead of silently showing wrong/no boxes.

## What must still be verified in-game
- **`EntityListLayout_UNVERIFIED` in `offsets.hpp`** — the two-level entity-list chunk layout (chunk pointer offset, chunk stride, entities-per-chunk, entity stride). This is the standard public-CS2-tooling layout, not something present in the a2x dump. If boxes don't appear, or appear on the wrong entities, this is the first thing to re-check in ReClass/x64dbg — exact steps are in the comment block above it.
- Box aspect ratio (`height * 0.55f` in `esp.hpp`) is a visual approximation, not derived from `CCollisionProperty` bounds — tune to taste or replace with `m_vecMins`/`m_vecMaxs` if you want exact hitbox-derived width.
- `dwGameRules` is included in `offsets.hpp` for reference only (unused by this ESP); two public dumps disagree on it (see the comment next to it) — don't rely on it without re-checking yourself if you add round-state features later.

## Toggling
`Insert` toggles box drawing at runtime. No menu is built (out of scope for "default ESP boxes" — say the word if you want one added).

## Changes in this revision (code only, offsets unchanged)
- `build_check.hpp`: module check reads the PE header instead of psapi; no extra link dependency.
- `esp.hpp`: highest entity index is read through the CGameEntitySystem pointer (it was read from the module image). Enemies are found by walking player controllers (indices 1..64) and resolving each `m_hPlayerPawn` handle, instead of treating every entity as a pawn. Pointer plausibility checks on every dereference.
- `main.cpp`: no unhooking from `DllMain` (loader-lock crash risk). The DLL stays loaded until the game exits.
- `CMakeLists.txt`: `CMAKE_POLICY_VERSION_MINIMUM 3.5` so MinHook configures on current CMake.

Still unverified in game: `EntityListLayout_UNVERIFIED`, the `highestEntityIndex` offset, and the controller-to-pawn path. Build status: not compiled here (no MSVC in this environment).
