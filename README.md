# BasicGraphicsHook

A Windows C++20 framework for adding Dear ImGui overlays to graphics applications
you control. Select a renderer and customize your UI in one application file.

**Version:** 1.26.0-rc.1 · x86 / x64 · Nova UI included

![Widget Playground example](Docs/Previews/widgets.png)

<details>
<summary>Preview gallery — effects and drawing examples</summary>

**Effects Studio**

![Effects Studio](Docs/Previews/effects.png)

**Drawing**

![Signal monitor and drawing controls](Docs/Previews/drawing.png)

</details>

Previews are offscreen renders of the actual example UI.

## Features

- DirectX 9, 10, 11, 12, OpenGL and experimental Vulkan.
- Shared renderer-independent application callbacks.
- [Nova UI](https://github.com/0xB7D/NovaUI) widgets, seven themes, animations and ListView.
- Optional drawing, effects, input, notifications and configuration profiles.

## Quick start

Install Visual Studio with Desktop development with C++, a Windows SDK and CMake 3.24+.

```bat
build.bat
```

Use `build.bat x86` for Win32. The DLL is generated in
`build-x64/Release/` or `build-x86/Release/`.

- Select the renderer in [Src/Config.hpp](Src/Config.hpp) (DX11 by default).
- Customize [Src/App.cpp](Src/App.cpp).
- Press **Insert** to toggle the menu in the host application.

## Documentation

- [Getting started](Docs/Getting-started.md) — build, renderer options and host lifecycle.
- [API reference](Docs/API.md) — callbacks, configuration and components.
- [Nova UI integration](Docs/NovaUI.md) — themes and widgets.
- [Examples](Examples) — ready-to-adapt sample applications.
- [Release notes](CHANGELOG.md)

**Status:** Source release candidate. The bundled Nova UI passed 1,676 headless checks.
Windows DLL build and in-host runtime validation remain pending.

[Dear ImGui](Ext/ImGui/LICENSE.txt) · [MinHook](Ext/IMH/Minhook/include/MinHook.h) · [Vulkan licenses](Ext/Vulkan/LICENSE.md)
