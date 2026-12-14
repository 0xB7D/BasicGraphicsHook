# Nova UI integration

BasicGraphicsHook v1.25.0-rc.1 vendors the standalone Nova UI v1.25.0-rc.1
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
