# Advanced widgets

Use any of these inside OnMenu with ENABLE_IMGUI and USE_NOVA_UI enabled.
The default application draws none of them. The working example is in
Examples/WidgetPlayground.cpp. Keep values alive between frames and use unique
labels or ImGui::PushID for repeated controls.

```cpp
const auto& t = GetNovaTheme();
static float low = 20, high = 80, speed = 40, gain = 70;
static int page = 0;
static bool open = true, live = true;
const char* pages[] = {"Signal", "Mixer"};
Nova::Segmented("##mode", pages, 2, &page, t);

if (page == 0)
{
    const float samples[] = {10, 25, 16, 74, 38, 42};
    Nova::MiniGraph("##plot", samples, 6, 0, 100, 72, t);
    if (Nova::BeginContextMenu("graph-options", t))
    {
        if (ImGui::MenuItem("Reset")) { low = 20; high = 80; }
        Nova::EndContextMenu();
    }
    Nova::RangeSlider("Range", &low, &high, 0, 100, t);
}
else
{
    Nova::Knob("Speed", &speed, 0, 100, 70, t);
    ImGui::SameLine();
    Nova::VerticalSlider("Gain", &gain, 0, 100, 84, t);
}
if (Nova::BeginCollapsibleCard("Status", &open, 96, t))
{
    Nova::Checkbox("Live", &live, t);
    Nova::Badge(live ? "Running" : "Paused", t.Text, t);
    ImGui::SameLine();
    Nova::Loading(Nova::Indicator::Dots, 20, t);
    Nova::EndCollapsibleCard();
}
```

- RangeSlider keeps both handles ordered. Drag left or right to separate overlapping handles.
- Segmented uses a zero-based index. Drag the knob vertically to change its value.
- Pass finite ascending bounds. Sizes use logical pixels scaled by the supplied theme.
- MiniGraph uses your sample buffer for the current frame. Replace samples to update the graph. Nonfinite values break the line.
- Call BeginContextMenu directly after its target. The menu opens on right-click release.
- Call each End function only if its corresponding Begin returned true. The card height excludes the header.
- Loading accepts Indicator::Spinner or Indicator::Dots. SetAnimations(false) makes loading symbols static and transitions instant.
