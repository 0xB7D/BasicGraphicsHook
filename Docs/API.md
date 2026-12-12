# BasicGraphicsHook API

Build a Windows DLL for one renderer per build. Use a host you control.
The default is DX11, NovaUI, Insert and startup enabled. All compile switches live in Src/Config.hpp.

## Choosing a build

| Setting | Meaning |
|---|---|
| Version | 0 Vulkan (experimental), 1 OpenGL, 9/10/11/12 DirectX. Resolved to GRAPHICS_API before SDK includes. |
| HOOK_AUTO_START | 1 schedules startup on attach. Set 0 for explicit startup. |
| ENABLE_IMGUI | 0 disables UI and all four callbacks. |
| USE_NOVA_UI | 1 NovaUI, 0 standard Dear ImGui. |
| BGH_MENU_KEY | Windows virtual key, default 0x2D. |
| BGH_FONT_SIZE | Default 16 px. |
| BGH_DPI_SCALING / BGH_ANIMATIONS | Enable display scaling and transitions. |
| BGH_SAVE_SETTINGS | Persist appearance on clean UI shutdown. Saved values override defaults. |
| BGH_CONSOLE_LOG | Mirror debugger output to an existing Windows console on stderr. No console is created. |
| BGH_FRAME_STATS | Display average ImGui FPS and frame interval in the sample menu. This does not isolate overlay cost. |
| BGH_VERSION | Release string, exposed as FrameworkVersion. |

## Host lifecycle

Exports have C linkage and WINAPI calling convention. Serialize calls outside DllMain.
On x86, check the exported names for stdcall decoration.
GraphicsHook_Start returns BOOL and is idempotent while running. Success indicates
backend setup, not the first rendered frame. GraphicsHook_TryStop returns BOOL.
Quiesce graphics and window callbacks first. Retain the window, graphics device
and original GL context until cleanup succeeds. On FALSE keep the DLL loaded,
review debugger output and retry. The legacy void GraphicsHook_Stop discards
this result. Never unload while cached function pointers are still in use.

## Source callbacks

Define all four void functions without arguments in GraphicsHooks::App inside
Src/App.cpp. Each file in Examples replaces that file individually. Use
GraphicsHook.hpp. The C++ API is compiled into the DLL.

1. OnInitialize runs after renderer initialization, outside a frame.
2. OnRender runs every drawable ImGui frame, even when the menu is hidden.
3. OnMenu runs inside the expanded window after OnRender. Keep ImGui stacks balanced.
4. OnShutdown runs before renderer release and may run on the shutdown thread.
   A renderer rebuild can repeat this sequence. A DX9 reset need not start a new session.

Do not reenter startup, shutdown or ImGui frame management. A callback exception
pauses subsequent drawing callbacks until reinitialization. Shutdown still runs.
Use UI helpers only from the serialized callbacks.

| GraphicsHooks symbol | Contract |
|---|---|
| GetRenderer(), RendererName() | Configured Renderer enum and constant display name. |
| IsMenuVisible(), SetMenuVisible(bool) | Read or change menu visibility. Disabled builds return false. |
| GetTheme(), SetTheme(Theme) | Dark, Light or Classic. |
| GetScale(), SetScale(float) | 0.75–2.0 user multiplier, combined with display DPI. |
| GetMenuKey(), SetMenuKey(int) | Virtual-key values 8–254. Choose a usable keyboard key. |
| SetFontSize(float) | 12–32 px, before scaling. |
| SetDpiScaling(bool), SetAnimations(bool) | Control scaling and animation. |
| ResetAppearance() | Restore compiled defaults. Invalid numeric setters are ignored. |
| UseEmbeddedFont(bytes, length) | In OnInitialize, pass trusted static TTF data and int byte count. Returns bool. Keep data alive for the context lifetime. |
| GetNovaTheme() | Const theme reference in NovaUI builds with ImGui enabled. |

Style changes apply on the next frame. The settings file is
%LOCALAPPDATA%\\BasicGraphicsHook\\appearance.ini. Delete it with the app closed
to restore the configured key. Menu visibility and FPS state are session-only.
