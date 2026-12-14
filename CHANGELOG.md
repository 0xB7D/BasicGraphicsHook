# BasicGraphicsHook releases

## 1.26.0-rc.1

- Sync Nova UI ListView: full-row rounded selection, responsive columns, vector/raster icons, ellipsis, sortable headers, stable row keys, disabled rows and virtualization.
- Existing DataTable and hook backends are unchanged. Windows DLL build and in-host runtime verification remain pending.

## 1.25.0-rc.1

- Sync the complete Nova UI core and optional headers with standalone Nova UI v1.25.0-rc.1.
- Seven visual styles, full-height vertical navigation and an animated inline color picker.
- Structure widgets, workspace tools, forms, collections and feedback components from v1.21–v1.24.
- Image and icon buttons, images next to button and toggle labels, toggle-thumb icons and 32 built-in vector painters.
- Preserve the existing default application, hook backends, renderer selection, settings and callback API. Existing optional GraphicsHooks helpers remain available.
- The bundled Nova unity translation unit passes the standalone 1,610-check widget suite and extras tests on the Linux host. Windows DLL build and in-host runtime validation remain pending.

## 1.20.0-rc.1

This candidate collects the optional UI features developed since 1.0.0. The Windows build matrix and in-host runtime checks remain pending.

### Stability

- Clear stale mouse and keyboard state when hiding the menu. Suppress cached shortcut results if a binding editor takes focus in the same frame.
- Reject incomplete color and shortcut records before replacing active profile settings. Entirely absent fields retain their defaults.
- Check font file lengths and read results before transferring ownership to the font atlas. Only use trusted fonts.
- Ignore relative keyframes too short to advance a timeline's floating-point timestamp.

### Features since 1.0.0

- NovaUI window animations, responsive layouts, optional widgets, notifications and a GUI console.
- Drawing layers that can run with the menu hidden, named fonts, vector icons and optional effects.
- Menu-scoped shortcuts, drag and drop, configuration profiles and synchronized animation tracks.
- Reduced temporary storage in drawing and serialization, with clipping for long dropdown lists.

### Compatibility

The default application, renderer selection and four application callbacks are unchanged. Rebuild when upgrading. The CMake project uses numeric version 1.20.0 and the C++ framework reports 1.20.0-rc.1. Vulkan is experimental.

## 1.0.0

Initial public source release.
