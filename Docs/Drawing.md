# Drawing API in v1.9.0

Include `GraphicsHook.hpp` and use the following inside `namespace GraphicsHooks::App`.
Both layers are opt-in. You can use either one alone with NovaUI or standard ImGui.
With ENABLE_IMGUI disabled, guard the drawing code with `#if ENABLE_IMGUI`.

```cpp
void OnRender()
{
    auto bg = Draw::Background();
    bg.FilledRect({20,20}, {220,100}, Colors::Rgba(15,20,30,220), 12);
    bg.Rect({20,20}, {220,100}, Colors::Blue, 2, 12);

    auto fg = Draw::Foreground();
    Draw::TextStyle label;
    label.Anchor = {.5f,.5f};
    label.Shadow = {1,2};
    fg.Text({120,60}, "Hello World", Colors::White, label);
}
```

OnRender runs during each drawable frame even with a closed or minimized menu.
OnMenu runs inside the expanded menu. Background draws below ImGui windows and
foreground above them. Control visibility by skipping the relevant calls.
Never retain a layer across frames or use it from another thread.

## Coordinates and colors

Coordinates are absolute screen pixels by default. Pass Draw::Units::Logical
to either factory for automatic scaling from ImGui's FontScaleDpi. The origin
is the top left. For rectangles and images, supply opposite corners in
top-left, bottom-right order. Angles are radians, positive clockwise.
Colors::Rgb and Colors::Rgba take bytes. Colors::Hsv uses normalized floats
including optional alpha. All methods also accept packed ImU32 colors.

## Reference

See [Drawing.hpp](../Src/UI/Drawing.hpp) for all parameter defaults.

| Call | Usage |
| --- | --- |
| Line, Polyline | Two endpoints or a span of points, color and stroke width. Polyline optionally closes. |
| Rect, FilledRect | Outline takes width then radius. Fill takes radius alone after the color. |
| Gradient | Two corners, two colors, vertical flag and optional radius. Horizontal by default. |
| Circle, FilledCircle | Center, radius, color and optional outline width for Circle. |
| Triangle, FilledTriangle | Three vertices and color. Use clockwise winding for fills. |
| Polygon, FilledPolygon | Pass an array or span. Use simple clockwise contours without a repeated endpoint. Concave fills are supported. |
| Arc | Center, radius, start angle, end angle, color and width. |
| Bezier | Start, two control points, end, color and width. |
| Image | Supply a renderer-compatible ImTextureRef, corners, optional tint and UV bounds. Keep the texture alive through rendering. |
| Text, MeasureText | UTF-8 strings. Size zero uses the current font size. Measurement excludes effects and uses the layer's units. |
| Clip | Intersect a screen-aligned rectangle with the current clip region for the callback. |
| Rotate | Rotate vertices emitted on this layer during the callback about a pivot. Clip regions stay screen-aligned. Text may be culled before rotation. |

```cpp
auto fg = Draw::Foreground(Draw::Units::Logical);
fg.Clip({20,20}, {200,200}, [&] {
    fg.Rotate({110,110}, .45f, [&] {
        fg.Rect({70,70}, {150,150}, Colors::Hsv(.48f,.65f,1.f), 2, 8);
    });
});
```

To run the animated signal example, use Examples/Drawing.cpp in place of
Src/App.cpp in a spare copy. The waves are synthetic. Toggle the two layers
independently in the menu and press Insert to hide or restore the menu.
