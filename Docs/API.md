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

## Responsive layouts

Inside OnMenu with NovaUI enabled, use a unique ID per layout in the same scope.

```cpp
const auto& theme = GetNovaTheme();
Nova::LayoutOptions options;
options.MinColumnWidth = 180;
options.Gap = {12, 12};
options.Resizable = true;
options.SplitRatio = 0.45f;
if (Nova::BeginColumns("settings", 2, options, theme))
{
    if (Nova::BeginCard("General", theme))
        ImGui::TextUnformatted("Left panel");
    Nova::EndCard();
    Nova::NextColumn();
    if (Nova::BeginCard("Status", theme))
        Nova::AlignedText("Ready", Nova::Align::Center, Nova::Align::Center, 40, theme);
    Nova::EndCard();
    Nova::EndColumns();
}
```

BeginColumns enters the first cell. NextColumn wraps to a new row when needed.
EndColumns pairs only with a successful begin. Always pair BeginCard with EndCard.
For a single layout at default scale, use Nova::BeginColumns(2). Nested layouts
measure their own available width.

MinColumnWidth controls the wrap threshold for equal columns. Manual resizing
and unequal splits may make individual panels narrower. Resizable defaults to
false. SplitRatio sets the initial left share when two columns fit. ImGui
keeps drag adjustments per column count in memory while the table is retained.

Dimensions use logical pixels scaled by the supplied theme. Gap(8, theme)
adds vertical space and SameLine(8, theme) places the next control eight
units to the right of the previous control. AlignedText draws clipped text
across the available width with Start, Center or End on each axis.

## Optional elements

See [Effects](Effects.md) for opt-in drawing effects.

See [Timelines](Timelines.md) for synchronized animation tracks.

See [Profiles](Profiles.md) for optional configuration storage and serialization.

See [Input and interaction](Input.md) for the shared shortcut and drag-and-drop API.

See [Advanced widgets](Advanced-widgets.md) for all ten controls and a complete usage example.

See [Fonts and icons](Fonts-and-icons.md) for named fonts, sizing and icon painters.

Include GraphicsHook.hpp. The elements require ENABLE_IMGUI and work with both UI modes.
Use them on the UI callback thread. No extra initialization or render calls are needed.

```cpp
// Inside GraphicsHooks::App::OnMenu()
static ImGuiKey shortcut = ImGuiKey_F6;
if (Keybind("Preview", shortcut))
    Notify(Toast::Success, "Shortcut updated", 2.5f);

AccentPicker("Accent");
if (ImGui::Button("Restore theme color")) ResetAccent();
```

### NovaUI components

Use these inside `App::OnMenu()` with NovaUI and ImGui enabled. Each component
can be used independently. Pass `GetNovaTheme()` to honor the active theme, DPI,
accent and animation preferences.

```cpp
#if ENABLE_IMGUI && USE_NOVA_UI
const auto& theme = GetNovaTheme();
static int page = 0;
static bool enabled = true;
const Nova::TabItem pages[] = {{"General"}, {"About"}};
Nova::AnimatedTabs("pages", pages, 2, &page, theme);
Nova::BeginTabContent("transition", page, theme);
if (page == 0)
{
    if (Nova::BeginCard("Options", theme))
    {
        Nova::Toggle("Enabled", &enabled, {}, theme);
        Nova::Tooltip("Enable this option.", theme);
    }
    Nova::EndCard();
}
else ImGui::TextUnformatted(FrameworkVersion);
Nova::EndTabContent();
#endif
```

- `Nova::Sidebar("pages", pages, 2, &page, 120, theme)` provides vertical navigation with a width in logical pixels. Use `ImGui::SameLine()` and a group to position content beside it.
- Both navigation functions return true on selection changes. Supply a valid initial index and a unique ID for each control. Disabled items ignore clicks. Use `Nova::Tabs` with `TabOptions::SlideSelection` for custom geometry.
- The page fade is optional. Pair each `BeginTabContent` with `EndTabContent`.
- Call `Nova::Tooltip` immediately after its target. The optional third argument is a hover delay in seconds, defaulting to 0.35. Set it to zero for immediate display.
- Cards fill available width and measure their contents vertically. Pair each `BeginCard` with `EndCard` even when clipped. Use a hidden ID such as `"Options##audio"` when titles repeat.
- The existing `SetAnimations(false)` disables navigation motion and tooltip fades. Hover delays still apply.

### Appearance panel

Call `GraphicsHooks::AppearancePanel();` once inside `App::OnMenu()` to add the collapsible settings panel. Omitting it leaves saved preferences and individual elements active.

### Notifications

Call Notify once per event from OnInitialize, OnMenu or OnRender. Choose
Toast::Success, Toast::Warning, Toast::Error or Toast::Info. The message is copied.
Duration defaults to three seconds of rendered time. Up to four messages stack
at the bottom right of the application viewport. Older messages drop off first.
Use short messages since the card clips after five lines. Toasts draw over the
menu without receiving input. They remain visible when the menu closes and
clear on renderer shutdown. Disabling animations skips the slide and fade.

### Keyboard binding

Keybind takes a unique label and a reference to an ImGuiKey. Click the button
and press a keyboard key. Escape cancels and Backspace clears. Clicking outside
or hiding the control cancels capture. The function returns true when the
binding changes. Store the key in application state. Bindings are single keys
and remain in memory. A binding does not register a system hotkey or replace
the menu key, which uses Windows virtual-key codes. Choose a separate shortcut
from the menu toggle. The Win32 backend forwards ImGui keyboard input while
the menu is visible. Check IsBindingKey() before running shortcut actions.
See Examples/Elements.cpp for a preview action.

### Color

AccentPicker displays RGB fields and a swatch that opens a color picker.
SetAccent(r, g, b) accepts components from 0 to 1. Changes apply on the next
frame to NovaUI and ImGui. ResetAccent restores the theme accent without
changing other preferences. The existing appearance file saves the RGB value
on clean shutdown when BGH_SAVE_SETTINGS is enabled.

## Rendering while the menu is hidden

With ImGui enabled, the framework calls `App::OnRender()` on each drawable frame
while the renderer is active and callbacks are healthy. Both ImGui draw lists
remain available. Hiding the menu skips the menu window and `App::OnMenu()`.
Notifications continue independently. The renderer checks draw data after
the frame is complete and skips submission when there are no vertices.

See the [Drawing API](Drawing.md) for optional shapes, text, textures and effects.

Keep persistent drawing in `OnRender()`. For example, a small status marker
can use the background layer while its label uses the foreground layer.

```cpp
void OnRender()
{
    ImGui::GetBackgroundDrawList()->AddCircleFilled({18, 18}, 4, IM_COL32(86, 222, 164, 255));
    ImGui::GetForegroundDrawList()->AddText({30, 10}, IM_COL32_WHITE, "Ready");
}
```

A minimized or zero-size host window can suspend drawable frames. Retrieve
draw lists on each frame and keep application state separate from menu widgets.

## GUI console

Set `ENABLE_CONSOLE 1` with `ENABLE_IMGUI 1` in Config.hpp and rebuild. Both
NovaUI and standard ImGui are supported. Leaving the switch off excludes the
viewer and storage. The existing debugger output, `Log::Write` and
`BGH_CONSOLE_LOG` are independent. This component never opens a Windows console.

Use these calls inside the serialized application callbacks, with an active
ImGui context. Log only when an event occurs. No thread or timer is started.

```cpp
// Inside GraphicsHooks::App::OnInitialize()
#if ENABLE_IMGUI && ENABLE_CONSOLE
Log::Info("Renderer ready");
Log::Success("Settings loaded", true); // also display a toast
Log::Warning("Using defaults");
Log::Error("Resource unavailable");
#endif

// Inside GraphicsHooks::App::OnMenu()
#if ENABLE_IMGUI && ENABLE_CONSOLE
Nova::Console("Console");
#endif
```

The optional second logging argument defaults to false. Only true requests a
toast. Closing the menu leaves the history intact and toasts continue drawing.
Entries use local time and the same severity palette as notifications. Each
line break in history is replaced with a space. Long lines scroll horizontally.
The newest `BGH_CONSOLE_HISTORY` entries are held in memory (default 256).
Call `Log::Clear()` to discard them, for example on shutdown. No file is written.

Use the search field for case-insensitive message matching, commas for alternatives
and a leading minus to exclude a term. Copy uses the current filter and timestamp
setting. Clear deletes all entries, including filtered entries.

For multiple views pass each a distinct title and persistent state. They share
the same entries. Height is in pixels and zero fills the remaining space.
The global animation preference also controls entry fades.

```cpp
static Nova::ConsoleView view;
view.height = 220.f;
view.animate = false;
Nova::Console("Events", view);
```

## Dropdowns and progress bars

Call any of these inside `GraphicsHooks::App::OnMenu()` when ImGui and NovaUI
are enabled. Give each control a unique label or append a hidden ID such as
`"Output##secondary"`. Use a separate persistent search state per dropdown.

```cpp
#if ENABLE_IMGUI && USE_NOVA_UI
const auto& theme = GetNovaTheme();
const char* items[] = {"Main", "Studio", "Preview"};
static Nova::DropdownState search, filter;
static int selected = -1;
static bool enabled[3] = {true, false, false};

Nova::SearchDropdown("Output", items, 3, &selected, search, theme);
Nova::MultiSelect("Visible", items, 3, enabled, &filter, theme);
int active = 0;
for (bool on : enabled) if (on) ++active;
Nova::ProgressBar("Active", active / 3.f, {}, theme);
#endif
```

- Both dropdowns return true only if selection changes. The single selection uses the original zero-based index. An invalid index shows a placeholder.
- Search uses case-insensitive ASCII substring matching. Press Enter in the search field to select or toggle the first matching item. Search resets on opening unless `KeepSearch` is true. Set `VisibleRows` from 1 to 16 to adjust the list height.
- MultiSelect requires one writable bool per item. Pass nullptr instead of a search state to omit search. Select all and Clear affect only matching rows. Click outside to dismiss the list.
- ProgressBar accepts a fraction from 0 to 1, clamps out-of-range values and returns the displayed fraction. It starts at the initial value and animates changes. Nova::ProgressOptions controls Height in logical pixels, Duration in seconds, ShowPercent and Animate. Set Animate to false or Duration to zero for instant updates. Passing GetNovaTheme() respects the global animation setting.

## Animation

Inside GraphicsHooks::App, retain one state per animated property. Call Update
once per frame. Use OnRender for continuous motion while the menu is hidden.

```cpp
static Animation::Scalar opacity{0.f};
static Animation::Vector position{ImVec2(12,12)};
static Animation::Color tint{ImVec4(1,1,1,1)};
const bool open = IsMenuVisible();
float alpha = Animation::Update(opacity, open ? 1.f : .3f, .22f);
auto pos = Animation::Update(position, ImVec2(open ? 480.f : 12.f,12.f), .3f);
auto color = Animation::Update(tint, ImVec4(.4f,.9f,.8f,alpha), .15f);
Draw::Foreground().Text(pos,"Status",ImGui::ColorConvertFloat4ToU32(color));
```

Update uses frame delta time and honors SetAnimations(false). An optional
fourth parameter selects Animation::Curve::Linear, InCubic, OutCubic,
InOutCubic (default) or InOutSine. Timings use seconds. To supply your own
clock use state.Advance(target, deltaSeconds, seconds, curve). This lower-level
method ignores UI settings. A zero duration snaps immediately. Retargeting
starts at the current value. Value(), Running(), Finish() and Reset(value)
give explicit control. All state belongs to the caller.

NovaUI's optional minimize and maximize buttons now animate by default when
shown. The body fades during minimize and restore. Set MenuWindow().AnimateWindow
to false for instant window changes. In your Nova theme set Animations.PanelMinimize,
Animations.PanelRestore and Animations.PanelCurve to customize the transitions.
See Examples/AnimatedSignal.cpp for a working example.

## Window customization

The following options require NovaUI and ImGui. Set only the fields you need.
The settings affect the overlay inside the host viewport. They do not resize,
minimize or close the host application. The original close control hides the
overlay and the menu shortcut reopens it.

```cpp
// Inside GraphicsHooks::App::OnInitialize()
#if ENABLE_IMGUI && USE_NOVA_UI
auto& window = MenuWindow();
window.SmoothScrolling = true;
window.ScrollSeconds = .15f;
window.Bar.Title = "My application";
window.Bar.ShowMinimize = true;
window.Bar.ShowMaximize = true;
window.Bar.ShowSymbolsOnHover = true;
window.Bar.ButtonDiameter = 18;
window.Bar.ButtonSpacing = 10;
window.AnimateWindow = true;
window.Shadow = true;
window.ShadowSpread = 16;
window.ShadowColor = ImVec4(0,0,0,.4f);
#endif
```

- Smooth scrolling applies to the menu body. Nested scrolling areas retain their own wheel handling. The scrollbar remains directly draggable.
- TitleBarConfig also supports ShowClose, CenterTitle, ShowSymbols, Height, Padding and the three control colors. Keep title text alive while in use.
- Minimize collapses the overlay to a title strip. Click the same control to restore. Maximize fills the viewport work area. The fully collapsed panel skips OnMenu, while OnRender and notifications continue on drawable frames.
- SetAnimations(false) switches scrolling and window transitions to instant updates. ShadowSpread is in logical pixels and ShadowColor.w controls intensity.
- To restore the original controls, assign `MenuWindow() = {};`. Window settings are session-only.

### Custom theme

```cpp
Nova::Theme t;
t.Window = ImColor(19,20,29);
t.Surface = ImColor(39,40,58);
t.TitleBar = ImColor(29,30,44);
t.Accent = ImColor(152,115,252);
t.Rounding = 12.f;
t.BorderSize = 1.f;
t.WindowPadding = {16,14};
t.ItemSpacing = {10,10};
t.Animations.PanelRestore = .2f;
Nova::SetTheme(t);
```

Call SetTheme when your theme changes. The framework copies it and applies it
on the next frame. Pass GetNovaTheme() to individual widgets. Saved accent
overrides remain in effect until ResetAccent(). The framework manages DPI,
scale and font size through SetDpiScaling, SetScale and SetFontSize. Use
UseEmbeddedFont in OnInitialize for custom font data. Nova::ClearTheme()
returns to the existing appearance settings. Seven Nova visual styles are available
through `Nova::ThemeForStyle`; see [Nova UI integration](NovaUI.md).

### Confirmation dialog

```cpp
// Inside App::OnMenu(), at a stable ID scope
static Nova::Confirmation request;
if (ImGui::Button("Reset layout")) request.Open();
const auto result = Nova::ConfirmDialog("Reset layout?", "Restore the original controls?",
    request, GetNovaTheme(), "Reset", "Cancel");
if (result == Nova::Decision::Confirmed) MenuWindow() = {};
```

Call ConfirmDialog every frame in the same scope as the trigger. Keep a
separate state and unique title for each dialog. It returns Pending while
idle or animating. Confirmed or Cancelled is returned once after dismissal.
Escape cancels. No destructive operation is performed by the widget.

## UI lifecycle

Use `GraphicsHooks::UIAnimationsEnabled()` inside ImGui-enabled callbacks to check
both the application animation setting and the active NovaUI theme. Window transitions
finish at their current target when the work area or effective scale changes.
A temporarily smaller host viewport constrains the overlay size without changing its
preferred logical dimensions.

Renderer shutdown releases the default console view, including its search filter.
Log history is independent. Use `Log::Clear()` to discard it. If you supply your own
ConsoleView, retain ownership and release its ImGui buffers before destroying the
associated allocator. The disabled console has no history or view.
