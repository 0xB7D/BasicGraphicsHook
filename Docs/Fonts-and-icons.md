# Fonts and icons

These helpers are optional. Include GraphicsHook.hpp with ENABLE_IMGUI enabled.
The examples run inside GraphicsHooks::App. Standard ImGui and NovaUI share the
same font API, icon painters and Icons::Show.

## Register once

In OnInitialize, choose only the sources you need.

```cpp
Fonts::Bitmap("Small");  // bundled ProggyClean
if (Fonts::File("Heading", "C:/MyApp/Fonts/Heading.ttf"))
    Fonts::SetDefault("Heading");  // optional, affects the whole context
```

For embedded fonts use `Fonts::Embedded("Heading", bytes, byteCount)` with a
trusted, complete TTF byte array that remains alive until the context is
destroyed. File paths are UTF-8. Prefer absolute paths. Only load trusted,
valid fonts. A missing file returns nullptr. Names are case-sensitive and
1–35 bytes. Each atlas retains the first font registered under a name.
A renderer restart can reuse it. Re-register in OnInitialize for a new context.
Use Fonts::Find(name) to look up a font. Never keep a pointer beyond its context.
UseEmbeddedFont remains available for existing applications.

## Change font locally

```cpp
{
    Fonts::Scope heading("Heading", 26.f);
    ImGui::TextUnformatted("Workspace");
}
ImGui::TextUnformatted("Back to the previous face and size.");
```

Scopes may nest. Use Fonts::Scope small(13.f) for size only. Sizes are logical
pixels. ImGui applies DPI scaling once. Missing names keep the current face.
A size of zero inherits the active size. Keep scopes inside a single frame.
Use the same scopes around Draw::Background().Text or Draw::Foreground().Text.

## Icons

```cpp
Icons::Show(Icons::Pulse, 20, Colors::Blue);
ImGui::SameLine();
ImGui::TextUnformatted("Live");

#if USE_NOVA_UI
Nova::ButtonOptions options;
options.Image = Icons::Image(Icons::Check, Colors::White);
Nova::Button("Apply", options, GetNovaTheme());
#endif
```

Choose Home, Search, Grid, Sliders, Pulse, Play, Pause, Check, Plus, Minus,
Cross or Type. Icons::Show reserves layout space. Icons::Image adapts a painter
to Nova::Icon for title bars, buttons, tabs and text boxes. Existing texture
icons still accept Texture, UV0 and UV1, with optional Tint.

For raw draw lists call `Icons::Pulse(ImGui::GetForegroundDrawList(), {24,24}, 20, Colors::White)`.
Direct calls use physical screen pixels. Custom painters use the signature
`void(ImDrawList*, ImVec2 topLeft, float size, ImU32 color)` and should draw
within the supplied square. The widget adapter already applies style alpha.

Examples/TypeStudio.cpp uses the built-in bitmap font when StudioFont.hpp is
absent. The separate Type Studio project includes Liberation Sans Bold.
