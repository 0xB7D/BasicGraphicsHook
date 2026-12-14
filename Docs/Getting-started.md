# BasicGraphicsHook — getting started

A Windows C++20 DLL for adding a Dear ImGui overlay to a graphics application you control. Choose a renderer at build time and write shared UI code in [App.cpp](../Src/App.cpp). The default build uses DirectX 11 and NovaUI.

**1.26.0-rc.1** is a source release candidate. Windows build and runtime validation are pending. Vulkan remains experimental.

## Nova UI 1.26

The bundled library now matches [standalone Nova UI](https://github.com/0xB7D/NovaUI).
All seven themes and the new widgets are available from the same API. The existing
default menu remains unchanged; opt in to the new styles in your own app.

```cpp
// App::OnInitialize(), with USE_NOVA_UI enabled:
Nova::SetTheme(Nova::ThemeForStyle(Nova::VisualStyle::Vanguard));

// App::OnMenu():
Nova::ButtonOptions options;
options.Image = Nova::Icons::Image(Nova::Icons::Folder);
options.ImagePosition = Nova::IconPosition::Right;
if (Nova::Button("Open", options, GraphicsHooks::GetNovaTheme()))
{
    // Your action.
}
```

See the [Nova UI integration guide](NovaUI.md) for the new components.

## Start here

1. Build the project using the Windows instructions below.
2. Open [Src/App.cpp](../Src/App.cpp) to change the menu or draw on each frame. **Insert** toggles the menu.
3. To try a feature, replace App.cpp in a working copy with one file from [Examples](../Examples). Each example defines its own callbacks.

The default menu displays the renderer and an optional FPS switch. The examples, console, profile storage and drawing effects are opt-in. The [API reference](API.md) covers configuration and callback lifetime.

## Feature guide

| Area | Guide | Example |
| --- | --- | --- |
| Window controls, themes and layout | [Window options](API.md#window-customization) | [Responsive cards](../Examples/Layout.cpp) |
| Widgets and context menus | [Advanced widgets](Advanced-widgets.md) | [Widget Playground](../Examples/WidgetPlayground.cpp) |
| Font selection and icons | [Fonts and icons](Fonts-and-icons.md) | [Type Studio](../Examples/TypeStudio.cpp) |
| Drawing layers | [Drawing](Drawing.md) | [Signal monitor](../Examples/Drawing.cpp) |
| Glows, shadows and gradients | [Effects](Effects.md) | [Effects Studio](../Examples/EffectsStudio.cpp) |
| Keyboard and mouse controls | [Input](Input.md) | [Input Lab](../Examples/InputLab.cpp) |
| Named settings | [Profiles](Profiles.md) | [Profile Studio](../Examples/ProfileStudio.cpp) |
| Synchronized animations | [Timelines](Timelines.md) | [Timeline Studio](../Examples/TimelineStudio.cpp) |
| Notifications and logs | [Console](API.md#gui-console) | [GUI console](../Examples/Console.cpp) |

## Updating from 1.0.0

Keep your own App.cpp and port any customized switches into the new Config.hpp. Rebuild the complete project so the NovaUI headers and implementations stay in sync. Existing global appearance settings are independent of named profiles. See [release notes](../CHANGELOG.md) for compatibility details.

## Build on Windows

Install Visual Studio with Desktop development with C++, a Windows SDK and CMake 3.24 or newer. From Developer PowerShell, run one of these commands.

```powershell
.\build.bat       # x64 Release
.\build.bat x86   # Win32 Release
```

The output is `build-x64/Release/GraphicsHook.dll` or `build-x86/Release/GraphicsHook.dll`. You can also open `Basic.slnx` in Visual Studio with the v145 toolset.

## Select a renderer

Change `#define Version 11` in [Config.hpp](../Src/Config.hpp) and rebuild. Match the DLL architecture to your host.

| Version | Renderer | Scope |
| --- | --- | --- |
| 9 | DirectX 9 | First device, standard Reset |
| 10 | DirectX 10 | First swap chain |
| 11 | DirectX 11 | First swap chain |
| 12 | DirectX 12 | Requires the direct queue for the swap chain |
| 1 | OpenGL | One active WGL context, GL3 with GL2 fallback |
| 0 | Vulkan (experimental) | One device and swap chain, graphics-capable present queue |

Vulkan headers are included. The system Vulkan runtime is required. Start the framework before the host creates its Vulkan instance, device, surface and swap chain.

## Customize the overlay

Press **Insert** to toggle the menu. The Appearance panel is hidden by default. To include it, call `GraphicsHooks::AppearancePanel();` inside `App::OnMenu()` where you want the settings to appear. To reset preferences, close the host and delete `%LOCALAPPDATA%\BasicGraphicsHook\appearance.ini`.

- Set `USE_NOVA_UI` to `0` for standard Dear ImGui controls.
- Set `ENABLE_IMGUI` to `0` to disable the UI and its callbacks.
- Add widgets in `OnMenu` and draw persistent overlays in `OnRender`. For a starting point, replace `Src/App.cpp` with [Minimal.cpp](../Examples/Minimal.cpp) or [FrameTime.cpp](../Examples/FrameTime.cpp).

## Host lifecycle

Startup runs automatically by default. Set `HOOK_AUTO_START` to `0` for explicit startup. Before unloading, pause rendering and wait for callbacks to finish. Keep the window, device and original graphics context alive while calling `GraphicsHook_TryStop()` outside DllMain. If it returns false, keep the DLL loaded and retry after resolving the reported issue. See the [API reference](API.md) for callback and shutdown details.

## Verify a build

Run `.\Tests\BuildMatrix.ps1 -Full` in Developer PowerShell to build all 36 combinations of architecture, renderer and UI. Use `-Smoke` for six x64 builds. The script writes DLLs, logs and a results CSV to a temporary directory. Test rendering, resizing and shutdown separately in your host.

## Dependencies

The source includes Dear ImGui, NovaUI, MinHook and Vulkan headers. See the [Dear ImGui license](../Ext/ImGui/LICENSE.txt), [MinHook notices](../Ext/IMH/Minhook/include/MinHook.h) and [Vulkan licenses](../Ext/Vulkan/LICENSE.md).
