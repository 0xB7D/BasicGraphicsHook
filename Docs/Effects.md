# Optional drawing effects

The framework does not include UI/Effects.hpp automatically. Include it explicitly
where you need the effects. There are no default effects, registered callbacks,
extra windows or automatic clocks. The header works with ENABLE_IMGUI enabled,
with or without NovaUI. Keep canvases local to the current frame.

## Example

```cpp
#include "UI/Effects.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    static bool halo = false;  // change through your own UI
    static bool pulse = false;
    static Animation::Timeline clockFX{1.6, Animation::Loop::Repeat};

    void OnRender()
    {
        if (!halo && !pulse) return;
        auto fx = Effects::Background(Draw::Units::Logical);
        auto color = Colors::Rgba(60,225,199,180);
        if (halo) fx.Glow({120,100}, 36, color);
        if (pulse)
        {
            if (UIAnimationsEnabled())
            {
                if (!clockFX.Playing()) clockFX.Play();
                Animation::Update(clockFX);
            }
            fx.PulseRing({120,100}, 42, color, clockFX.Progress());
        }
    }
}
#endif
```

Use OnRender for drawing that continues with the menu hidden. Use OnMenu
for controls or a local preview. The example in Examples/EffectsStudio.cpp
only draws inside the menu and begins with all switches off.

## Calls

| Method | Behavior |
|---|---|
| Glow(center, radius, color) | Fades to transparent at the edge. Draw a solid core separately if desired. |
| GlowLine(a, b, color, spread, width, layers) | Draws a halo using overlapping strokes. Up to 24 layers. |
| RadialGradient(center, radius, inner, outer, segments) | Interpolates packed RGBA colors over a triangle fan. Uses 8 to 256 segments. |
| SoftShadow(a, b, color, blur, offset, rounding, layers) | Draw before the panel. Uses up to 32 translucent rounded rectangles. |
| DashedLine(a, b, color, dash, gap, width, offset) | Static line with adjustable phase in distance units. Very dense patterns expand to limit geometry. |
| MarchingLine(a, b, color, phase, dash, gap, width) | One phase unit moves the pattern by one dash and gap. |
| PulseRing(center, radius, color, phase, width) | Expands and fades for normalized phase from zero to one. |

Effects::Background() and Effects::Foreground() are independent. Both use
screen pixels by default. Pass Draw::Units::Logical to scale coordinates
and dimensions with DPI. For an ImGui window use Effects::Canvas fx(ImGui::GetWindowDrawList())
with screen-space positions. Use the normal ImGui font texture when submitting
a radial gradient. The effects use draw-list geometry and alpha blending.
Glow and shadow approximate softness and do not sample or blur the host framebuffer.

The two animated calls respect SetAnimations(false) by displaying a static
sample. They require explicit phase values and never start playback themselves.
Choose lower layer counts to reduce geometry. Passing an opaque color with an
alpha of 255 makes the shadow center fully opaque.
