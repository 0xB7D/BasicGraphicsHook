#pragma once

// ============================================================================
// Basic Graphics Hook Template
// ============================================================================
// Select one rendering API, then rebuild. Do not edit the individual hooks.
//
//   0  = Vulkan        (bundled headers; experimental ImGui renderer)
//   1  = OpenGL        (GDI SwapBuffers; ImGui OpenGL 2/3)
//   9  = DirectX 9     (IDirect3DDevice9::EndScene + Reset)
//   10 = DirectX 10    (IDXGISwapChain::Present + ResizeBuffers)
//   11 = DirectX 11    (IDXGISwapChain::Present + ResizeBuffers)
//   12 = DirectX 12    (IDXGISwapChain::Present + ResizeBuffers)
// ============================================================================

// Keep this single number as the public configuration switch.
// IMPORTANT: "Version" is a common identifier in Windows SDK structures.
// We translate it to a namespaced internal macro and undefine it BEFORE
// including any Windows/DirectX/Vulkan headers, preventing SDK corruption.
#define Version 11

#if Version == 0
    #define GRAPHICS_API 0
#elif Version == 1
    #define GRAPHICS_API 1
#elif Version == 9
    #define GRAPHICS_API 9
#elif Version == 10
    #define GRAPHICS_API 10
#elif Version == 11
    #define GRAPHICS_API 11
#elif Version == 12
    #define GRAPHICS_API 12
#else
    #error "Unsupported Version; use 0, 1, 9, 10, 11 or 12."
#endif

#undef Version

// 1: Begin startup after DLL_PROCESS_ATTACH on a worker thread.
// 0: A host must call GraphicsHook_Start() explicitly.
#define HOOK_AUTO_START 1

// A single shared menu is rendered by the selected backend (0,1,9,10,11,12).
#define ENABLE_IMGUI 1


#if GRAPHICS_API == 0
    #define VK_NO_PROTOTYPES
    #define IMGUI_IMPL_VULKAN_NO_PROTOTYPES
#endif

// Appearance defaults. Key values are Windows virtual-key codes.
#define BGH_MENU_KEY 0x2D // INSERT
#define BGH_FONT_SIZE 16.0f
#define BGH_DPI_SCALING 1
#define BGH_ANIMATIONS 1
#define BGH_SAVE_SETTINGS 1

// 1 = NovaUI 1.26.0-rc.1, 0 = standard Dear ImGui. Rebuild after changing.
#ifndef USE_NOVA_UI
    #define USE_NOVA_UI 1
#endif

// Release identification and diagnostics. Console output uses an existing console.
#define BGH_VERSION "1.26.0-rc.1"
#define BGH_CONSOLE_LOG 0
#define BGH_FRAME_STATS 0

// In-menu log viewer. Independent of BGH_CONSOLE_LOG and disabled by default.
#ifndef ENABLE_CONSOLE
    #define ENABLE_CONSOLE 0
#endif
#ifndef BGH_CONSOLE_HISTORY
    #define BGH_CONSOLE_HISTORY 256
#endif
