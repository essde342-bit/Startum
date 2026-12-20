#pragma once
#include <Windows.h>
#include <cstdint>
#include <cmath>

struct Vector3
{
	float x = 0.f, y = 0.f, z = 0.f;

	Vector3() = default;
	Vector3(float X, float Y, float Z) : x(X), y(Y), z(Z) {}

	Vector3 operator+(const Vector3& o) const { return { x + o.x, y + o.y, z + o.z }; }
};

struct Vector2
{
	float x = 0.f, y = 0.f;
};

// CS2's ViewMatrix (dwViewMatrix) is a 4x4 row-major float matrix, read
// directly as 16 contiguous floats from client.dll + dwViewMatrix.
// This row-major / "m[row*4+col]" layout and the clip-space formula below
// match the layout a2x/cs2-dumper and other public CS2 tooling assume; it
// has not been independently re-derived from this build's disassembly.
struct ViewMatrix
{
	float m[16];
};

// Reads process memory. This project is written as an INTERNAL dll
// (injected into cs2.exe), so "reading memory" is just dereferencing
// pointers in our own address space -- no ReadProcessMemory needed.
// All helpers below assume that.

template <typename T>
inline T Read(uintptr_t address)
{
	return *reinterpret_cast<T*>(address);
}

inline uintptr_t GetModuleBase(const wchar_t* moduleName)
{
	return reinterpret_cast<uintptr_t>(GetModuleHandleW(moduleName));
}
