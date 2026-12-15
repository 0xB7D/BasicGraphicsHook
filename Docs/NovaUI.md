# Nova UI integration

BasicGraphicsHook v1.26.0-rc.1 vendors the standalone Nova UI v1.26.0-rc.1
headers and source under `Ext/NovaUI`. The library is compiled through
`Src/UI/Nova.cpp` when ImGui and Nova UI are enabled. The existing
GraphicsHooks helpers and default menu are unchanged.

Use `#include "GraphicsHook.hpp"` from App.cpp; the Nova core and icon
API are available when `USE_NOVA_UI` is enabled. Pass
`GraphicsHooks::GetNovaTheme()` to widgets so they use the overlay's
current appearance, DPI, and animation settings. The seven built-in
visual styles are Classic, EclipseOrbit, Nebula, Vanguard, Mono, Ember,
and Slate. Set a theme at initialization or when the user changes it:

```cpp
Nova::SetTheme(Nova::ThemeForStyle(Nova::VisualStyle::Nebula));
```

Use `Nova::ClearTheme()` to restore the normal hook appearance settings.
The existing saved accent override still takes priority.

## Standalone Nova UI applications

Nova UI v1.26.0-rc.2 introduces an optional standalone application host
(`Nova::App`, `<nova/app.hpp>`) and a simpler `main.cpp` starter in the
[public NovaUI repository](https://github.com/0xB7D/NovaUI).
This is a separate application path, not part of the bundled rc.1 core.
For standalone projects using generated UI headers, including optional
window settings and multiple ImGui windows, see the
[Nova UI developer guide](https://github.com/0xB7D/NovaUI/blob/main/docs/Guide.md#generated-ui-headers-optional).
NovaUI Designer itself is not included in either public repository.

The bundled Nova UI core remains at rc.1. Existing applications should
continue using their own rendering host and one ImGui implementation;
the optional standalone application host is not needed for core widgets.

## Widgets

The bundled core includes:
- Full-height vertical navigation and the animated inline color picker.
- Trees, accordions, tables, steppers and structure/layout tools.
- Workspace tools, scrolling areas, command palettes and status bars.
- Form inputs, validation, checkbox and radio groups.
- Image galleries, pagination, editable lists, ratings, skeletons and feedback.
- Static images, icon-only and image buttons, left/right label images and
  animated toggle-thumb icons. Nova::Icons provides 32 vector painters.

```cpp
// Inside App::OnMenu(), with Nova UI enabled.
static bool audio = false;
Nova::ToggleOptions options;
options.Image = Nova::Icons::Image(Nova::Icons::Volume);
options.OnImage = Nova::Icons::Image(Nova::Icons::Check);
options.OffImage = Nova::Icons::Image(Nova::Icons::Cross);
options.Width = 58;
options.Height = 30;
Nova::Toggle("Audio", &audio, options, GraphicsHooks::GetNovaTheme());
```

For custom images, use `Nova::TextureImage` with an ImGui texture reference,
source dimensions and optional UVs. Create the texture using the active
renderer and keep it valid through drawing. Nova does not decode image
files or manage GPU resources. Custom vector painters are also supported.

Optional standalone helper headers can be included individually, or using
`<nova/extras.hpp>`; they are separate from the existing GraphicsHooks
helpers. For the complete widget API and native standalone showcase, see
[the Nova UI repository](https://github.com/0xB7D/NovaUI).


## ListView (v1.26)

`Nova::ListView` is the rounded, full-width selection list from Nova Explorer.
It supports icon padding, text ellipsis, virtualized rows, sortable headings,
and caller-owned row keys. Use it for file lists, resource browsers or settings
lists; the existing DataTable API remains available unchanged.

```cpp
static Nova::ListViewState sort{0,false};
static std::string selection = "assets";
const Nova::ListViewColumn columns[] = {{"Name",0},{"Type",100}};
const char* cells[] = {"Assets","Folder"};
const Nova::ListViewRow rows[] = {
    {"assets", cells, 2, Nova::Icons::Image(Nova::Icons::Folder)}
};
const auto result = Nova::ListView("resources",columns,2,rows,1,selection.c_str(),
                                   sort,{},GraphicsHooks::GetNovaTheme());
if (result.Clicked >= 0) selection = rows[result.Clicked].Key;
if (result.Activated >= 0) { /* open resource */ }
if (result.SortChanged) { /* reorder caller data next frame */ }
```
