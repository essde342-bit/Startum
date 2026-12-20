cmake_minimum_required(VERSION 3.20)
project(cs2_esp LANGUAGES C CXX)

if (NOT WIN32)
	message(FATAL_ERROR "This project targets Windows (D3D11 / client.dll injection) only.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Pinned tags, not floating branches: a new release landing between your
# builds should never silently change what gets compiled.
FetchContent_Declare(
	imgui
	GIT_REPOSITORY https://github.com/ocornut/imgui.git
	GIT_TAG        v1.91.1
)
FetchContent_MakeAvailable(imgui)

# MinHook 1.3.3 declares an old cmake_minimum_required; newer CMake refuses
# it unless the policy minimum is set. This only affects the MinHook subproject.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

FetchContent_Declare(
	minhook
	GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
	GIT_TAG        v1.3.3
)
FetchContent_MakeAvailable(minhook)

add_library(minhook STATIC
	${minhook_SOURCE_DIR}/src/buffer.c
	${minhook_SOURCE_DIR}/src/hook.c
	${minhook_SOURCE_DIR}/src/trampoline.c
	${minhook_SOURCE_DIR}/src/hde/hde32.c
	${minhook_SOURCE_DIR}/src/hde/hde64.c
)

target_include_directories(minhook PUBLIC ${minhook_SOURCE_DIR}/include)

add_library(cs2_esp SHARED
	src/main.cpp
	src/hooks.cpp
	src/renderer.cpp

	src/offsets.hpp
	src/sdk.hpp
	src/esp.hpp
	src/hooks.hpp
	src/renderer.hpp
	src/build_check.hpp

	${imgui_SOURCE_DIR}/imgui.cpp
	${imgui_SOURCE_DIR}/imgui_draw.cpp
	${imgui_SOURCE_DIR}/imgui_tables.cpp
	${imgui_SOURCE_DIR}/imgui_widgets.cpp
	${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
	${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
)

target_include_directories(cs2_esp PRIVATE
	${imgui_SOURCE_DIR}
	${imgui_SOURCE_DIR}/backends
	${minhook_SOURCE_DIR}/include
)

target_link_libraries(cs2_esp PRIVATE
	d3d11
	dxgi
	minhook
)

target_compile_definitions(cs2_esp PRIVATE
	WIN32_LEAN_AND_MEAN
	NOMINMAX
)

set_target_properties(cs2_esp PROPERTIES
	OUTPUT_NAME "cs2_esp"
	RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
