#pragma once

#include "imgui.h"
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace Nova
{
    inline constexpr const char* Version = "1.26.0-rc.1";

    enum class SliderStyle { Default, Classic, Integrated };

    enum class Easing { Linear, EaseOutCubic, EaseInOutCubic };
    float Ease(float progress, Easing curve);

    // Timings are seconds. A duration of zero snaps directly to the target.
    // Retargeting an active tween starts from its current displayed value.
    struct Tween
    {
        float Value = 0.0f;
        float From = 0.0f;
        float Target = 0.0f;
        float Elapsed = 0.0f;
        void Reset(float value);
        float Advance(float target, float deltaSeconds, float duration,
                      Easing curve = Easing::EaseInOutCubic);
    };

    struct StartupOptions
    {
        bool Enabled = true;
        bool Fade = true;
        float InitialScale = 0.96f;
        float Duration = 0.30f;
        Easing Curve = Easing::EaseOutCubic;
        bool ReverseOnClose = false;
        float CloseDuration = 0.15f;
    };

    struct AnimationSettings
    {
        bool Enabled = true;
        float ButtonHover = 0.12f;
        float ButtonPress = 0.08f;
        float Toggle = 0.18f;
        float SliderHover = 0.12f;
        float TextFocus = 0.15f;
        float DockSelection = 0.22f;
        float TabContent = 0.15f;
        float WindowControlHover = 0.12f;
        float WindowControlPress = 0.08f;
        float PanelMinimize = 0.20f;
        float PanelMaximize = 0.22f;
        float PanelRestore = 0.22f;
        float PanelClose = 0.15f;
        Easing WidgetCurve = Easing::EaseInOutCubic;
        Easing DockCurve = Easing::EaseOutCubic;
        Easing ContentCurve = Easing::EaseOutCubic;
        Easing PanelCurve = Easing::EaseOutCubic;
        StartupOptions Startup;
    };

    enum class VisualStyle { Classic, EclipseOrbit, Nebula, Vanguard, Mono, Ember, Slate };

    // Geometry is expressed in logical pixels. Set Scale for DPI.
    struct Theme
    {
        float Scale = 1.0f;
        float Rounding = 8.0f;
        float BorderSize = 1.0f;
        float AnimationSeconds = -1.0f; // legacy override: -1 = per-widget durations, 0 = disable globally
        AnimationSettings Animations;
        SliderStyle DefaultSliderStyle = SliderStyle::Classic;
        ImVec4 Window = ImVec4(0.082f, 0.082f, 0.094f, 1);
        ImVec4 TitleBar = ImVec4(0.125f, 0.125f, 0.141f, 1);
        ImVec4 Surface = ImVec4(0.145f, 0.145f, 0.161f, 1);
        ImVec4 Hover = ImVec4(0.188f, 0.188f, 0.212f, 1);
        ImVec4 Pressed = ImVec4(0.110f, 0.110f, 0.125f, 1);
        ImVec4 Border = ImVec4(0.212f, 0.212f, 0.235f, 1);
        ImVec4 Text = ImVec4(0.933f, 0.933f, 0.945f, 1);
        ImVec4 Muted = ImVec4(0.59f, 0.59f, 0.63f, 1);
        ImVec4 Accent = ImVec4(0.231f, 0.427f, 0.769f, 1);
        ImVec4 Handle = ImVec4(0.96f, 0.96f, 0.97f, 1);
        ImVec4 TabSelected = ImVec4(0.212f, 0.212f, 0.239f, 1);
        ImVec2 WindowPadding{16,16};
        ImVec2 FramePadding{12,8};
        ImVec2 ItemSpacing{10,12};
        ImVec2 InnerSpacing{8,6};
        float ScrollbarWidth = 12;
        VisualStyle Visual = VisualStyle::Classic;
    };

    const Theme& DefaultTheme();
    Theme EclipseOrbitTheme();
    Theme NebulaTheme();
    Theme VanguardTheme();
    Theme MonoTheme();
    Theme EmberTheme();
    Theme SlateTheme();
    Theme ThemeForStyle(VisualStyle style);
    // Opt-in window-local ambient lighting. Call first in the content of a window.
    void DrawAtmosphere(const Theme& theme);
    // Opt-in: replaces the current ImGui context's style. Call outside widgets.
    void ApplyTheme(const Theme& theme = DefaultTheme());
    bool AnimationsEnabled(const Theme& theme = DefaultTheme());

    struct PresentationFrame
    {
        float Opacity = 1.0f;
        float Scale = 1.0f;
        bool Finished = true;
    };

    // Caller owns this state; platform independent, no timers or OS-window resizing.
    class PresentationAnimation
    {
    public:
        void Start(const Theme& theme = DefaultTheme());
        bool BeginClose(const Theme& theme = DefaultTheme());
        PresentationFrame Tick(float deltaSeconds);
        PresentationFrame Sample() const;
        void Finish();
        bool IsRunning() const;
        bool IsClosing() const { return Closing; }
    private:
        StartupOptions Options;
        Tween Progress{1.0f,1.0f,1.0f,0.0f};
        float Duration = 0.0f;
        bool Closing = false;
    };

    // Optional geometry/opacity transition for embedded ImGui panels, not OS windows.
    enum class PanelTransitionKind { Minimize, Maximize, Restore, Close };
    struct PanelFrame
    {
        ImVec2 Position = ImVec2(0,0);
        ImVec2 Size = ImVec2(1,1);
        float Opacity = 1.0f;
        bool Finished = true;
    };

    class PanelAnimation
    {
    public:
        void Reset(const PanelFrame& initial);
        void TransitionTo(const PanelFrame& destination, PanelTransitionKind kind,
                          const Theme& theme = DefaultTheme());
        PanelFrame Tick(float deltaSeconds);
        PanelFrame Sample() const;
        void Finish();
        bool IsRunning() const { return Progress.Value<1.0f; }
    private:
        PanelFrame From;
        PanelFrame To;
        Tween Progress{1.0f,1.0f,1.0f,0.0f};
        float Duration=0.0f;
        Easing Curve=Easing::EaseOutCubic;
    };

    // Apply once after ImGui::Render() and before passing the draw data to a renderer.
    // Transforms client-content vertices and clip rectangles around DisplaySize's center.
    // The host should skip/finish the transition on input, or map input coordinates.
    void ApplyPresentation(ImDrawData* data, const PresentationFrame& frame);

    // Optional page-fade scope. Pair BeginTabContent with EndTabContent every frame.
    float TabContentAlpha(const char* id, int selected, const Theme& theme = DefaultTheme());
    void BeginTabContent(const char* id, int selected, const Theme& theme = DefaultTheme());
    void EndTabContent();

    struct Icon
    {
        ImTextureRef Texture;
        ImVec2 UV0 = ImVec2(0, 0);
        ImVec2 UV1 = ImVec2(1, 1);
        void (*Paint)(ImDrawList*, ImVec2, float, ImU32) = nullptr;
        ImU32 Tint = IM_COL32_WHITE;
        ImVec2 SourceSize = {1,1}; // texture aspect ratio; painter icons are square
        explicit operator bool() const
        {
            return Paint || Texture._TexData != nullptr || Texture._TexID != ImTextureID_Invalid;
        }
    };

    enum class IconPosition { Left, Right };

    // Wrap an existing renderer texture (or an atlas region). No ownership or decoding.
    Icon TextureImage(ImTextureRef texture, ImVec2 sourceSize = {1,1},
                      ImVec2 uv0 = {0,0}, ImVec2 uv1 = {1,1}, ImU32 tint = IM_COL32_WHITE);
    struct ImageOptions
    {
        ImVec2 Size = {64,64}; // logical-pixel bounds; 0 width fills, 0 height uses source aspect
        bool PreserveAspect = true;
        bool Border = false;
        const char* Tooltip = nullptr;
    };
    void Image(const Icon& image, const ImageOptions& options = {}, const Theme& theme = DefaultTheme());
    void Image(ImTextureRef texture, ImVec2 sourceSize, const ImageOptions& options = {},
               const Theme& theme = DefaultTheme());

    enum class WindowAction { None, Minimize, MaximizeRestore, Close };

    struct TitleBarConfig
    {
        const char* Title = "Nova Application";
        bool ShowMinimize = true;
        bool ShowMaximize = true;
        bool ShowClose = true;
        bool CenterTitle = false;
        bool ShowIcon = false;
        bool Maximized = false;
        bool ShowSymbolsOnHover = false;
        Icon ApplicationIcon{};
        float TopRounding = 0.0f; // Already scaled, for flush overlay headers.
        float Height = 38.0f;
        float ButtonDiameter = 13.0f;
        float ButtonSpacing = 9.0f;
        float Padding = 12.0f;
        float IconSize = 18.0f;
        ImVec4 MinimizeColor = ImVec4(1.0f, 0.737f, 0.18f, 1);
        ImVec4 MaximizeColor = ImVec4(0.157f, 0.784f, 0.251f, 1);
        ImVec4 CloseColor = ImVec4(1.0f, 0.373f, 0.341f, 1);
        bool Minimized = false;
        bool ShowSymbols = false;
    };

    struct TitleBarResult
    {
        WindowAction Action = WindowAction::None;
        ImVec2 Min = ImVec2(0, 0);
        ImVec2 Max = ImVec2(0, 0);
        ImVec2 DragMin = ImVec2(0, 0);
        ImVec2 DragMax = ImVec2(0, 0);
        int VisibleControls = 0;
        bool ContainsDragPoint(ImVec2 point) const;
    };

    // Draw at current cursor, consuming the available width. The caller owns native actions.
    TitleBarResult TitleBar(const char* id, const TitleBarConfig& config = {},
                            const Theme& theme = DefaultTheme());

    struct ButtonOptions
    {
        ImVec2 Size = ImVec2(0, 0); // 0 = automatic; negative = ImGui remaining-space rule
        bool Accent = false;
        bool Selected = false;
        bool Enabled = true;
        Icon Image{};
        IconPosition ImagePosition = IconPosition::Left;
        float ImageSize = 16;
        float ImageSpacing = 7;
        float HorizontalPadding = 12;
    };
    bool Button(const char* label, const ButtonOptions& options = {},
                const Theme& theme = DefaultTheme());

    // Distinct ID per instance; tooltip is optional. Uses the same theme/button animation.
    bool IconButton(const char* id, const Icon& image, const ButtonOptions& options = {},
                    const Theme& theme = DefaultTheme(), const char* tooltip = nullptr);
    // Fills the button's padded content area with an aspect-fit image.
    bool ImageButton(const char* id, const Icon& image, const ButtonOptions& options = {},
                     const Theme& theme = DefaultTheme(), const char* tooltip = nullptr);

    struct ToggleOptions
    {
        float Width = 42.0f;
        float Height = 23.0f;
        bool ShowLabel = true;
        bool LabelOnRight = false;
        bool AlignRight = false; // place switch at right edge when label is on left
        bool Enabled = true;
        Icon Image{}; // beside the label (or adjacent to a label-less toggle)
        IconPosition ImagePosition = IconPosition::Left;
        float ImageSize = 16;
        float ImageSpacing = 7;
        Icon OnImage{};  // rendered inside the moving thumb
        Icon OffImage{};
        float ThumbImageSize = 12;
        bool AutoThumbTint = true; // contrast-aware vector thumb icons; false preserves their tint
    };
    bool Toggle(const char* label, bool* value, const ToggleOptions& options = {},
                const Theme& theme = DefaultTheme());

    struct SliderOptions
    {
        SliderStyle Style = SliderStyle::Default;
        float Width = 0.0f; // 0 = fill available width
        float Step = 0.0f;  // 0 = continuous
        const char* Format = "%.2f";
        bool ShowLabel = true;
        bool ShowValue = true;
        bool DirectInput = true; // Ctrl+click, or keyboard navigation input
        bool Enabled = true;
    };
    // min/max must be finite, ordered; format must be a valid ImGui float format.
    bool SliderFloat(const char* label, float* value, float min, float max,
                     const SliderOptions& options = {}, const Theme& theme = DefaultTheme());

    struct ColorPickerOptions
    {
        bool Alpha = true;
        bool Enabled = true;
        float Width = 360.0f; // maximum expanded width in logical pixels; 0 fills available space
        float SwatchSize = 32.0f;
        float Duration = 0.18f;
    };

    // Inline RGBA editor. Click the persistent swatch to expand/collapse; drag
    // the channel fields or Ctrl+click to type values (0..255). No popup.
    bool ColorPicker(const char* label, ImVec4* color,
                     const ColorPickerOptions& options = {}, const Theme& theme = DefaultTheme());

    enum class TextMode { SingleLine, MultiLine, Password, Numeric };
    struct TextBoxOptions
    {
        TextMode Mode = TextMode::SingleLine;
        const char* Placeholder = "";
        float Width = 0.0f;
        float Height = 0.0f;
        bool ShowLabel = true;
        bool ReadOnly = false;
        bool Enabled = true;
        bool ClearButton = false;
        Icon Image{};
        bool IconOnRight = false;
        ImGuiInputTextFlags Flags = 0;
    };
    // Caller owns the writable UTF-8 buffer, including the null terminator.
    bool TextBox(const char* label, char* buffer, std::size_t capacity,
                 const TextBoxOptions& options = {}, const Theme& theme = DefaultTheme());

    enum class TabOrientation { Horizontal, Vertical };
    struct TabItem
    {
        const char* Label;
        Icon Image{};
        bool Enabled = true;
    };
    struct TabOptions
    {
        TabOrientation Orientation = TabOrientation::Horizontal;
        bool EqualWidth = true;
        bool ShowLabels = true;
        bool ShowIcons = true;
        bool Container = true;
        float Width = 0.0f; // 0 = available width (horizontal), 160 logical px (vertical)
        float Height = 34.0f;
        float Spacing = 4.0f;
        bool MenuBar = false; // horizontal: compact tabs on a full-width bar
        bool Dock = false;    // horizontal: floating rounded group, fit to its tabs; overrides MenuBar
        bool CenterDock = true; // center the dock and its tab group; false = left aligned
        bool StretchDock = false; // horizontal dock: fill width; vertical container: fill available height; tabs remain compact
        bool SlideSelection = false; // Opt in outside dock mode.
    };
    // Draws navigation only. Caller renders the selected page.
    bool Tabs(const char* id, const TabItem* items, int count, int* selected,
              const TabOptions& options = {}, const Theme& theme = DefaultTheme());

    // Each navigation control returns true on a selection change.
    bool AnimatedTabs(const char* id, const TabItem* items, int count, int* selected,
                      const Theme& theme = DefaultTheme());
    bool Sidebar(const char* id, const TabItem* items, int count, int* selected,
                 float width = 128.0f, const Theme& theme = DefaultTheme());

    // Attach to the preceding item. Delay is in seconds.
    void Tooltip(const char* text, const Theme& theme = DefaultTheme(), float delay = 0.35f);

    // Always call EndCard(), even when BeginCard() returns false.
    bool BeginCard(const char* title, const Theme& theme = DefaultTheme());
    void EndCard();

    // Keep a separate state for each searchable control.
    struct DropdownState
    {
        char Search[128]{};
        bool KeepSearch = false;
        int VisibleRows = 6;
    };

    bool SearchDropdown(const char* label, const char* const* items, int count,
                        int* selected, DropdownState& state, const Theme& theme = DefaultTheme());
    // selected must point to count bools. Pass nullptr for search to omit the search field.
    bool MultiSelect(const char* label, const char* const* items, int count,
                     bool* selected, DropdownState* search = nullptr, const Theme& theme = DefaultTheme());

    enum class Decision { Pending, Confirmed, Cancelled };
    struct Confirmation
    {
        bool Requested = false;
        float Opacity = 0;
        Decision Closing = Decision::Pending;
        void Open() { Requested = true; }
    };
    Decision ConfirmDialog(const char* title, const char* message, Confirmation& state,
                           const Theme& theme = DefaultTheme(),
                           const char* confirm = "Confirm", const char* cancel = "Cancel");

    struct ProgressOptions
    {
        float Height = 9;
        float Duration = .16f;
        bool ShowPercent = true;
        bool Animate = true;
    };
    // Input is a fraction. The return value is the current animated fraction.
    float ProgressBar(const char* label, float fraction, const ProgressOptions& options = {},
                      const Theme& theme = DefaultTheme());
}

namespace Nova
{
    struct LayoutOptions
    {
        float MinColumnWidth = 180.0f;
        ImVec2 Gap = {12, 12};
        bool Resizable = false;
        float SplitRatio = 0.5f; // Initial left share for two columns
    };

    // Starts in the first cell. Call EndColumns only on success.
    bool BeginColumns(const char* id, int maximum, const LayoutOptions& options = {},
                      const Theme& theme = DefaultTheme());
    bool BeginColumns(int maximum, const LayoutOptions& options = {},
                      const Theme& theme = DefaultTheme());
    void NextColumn();
    void EndColumns();

    enum class Align { Start, Center, End };
    void AlignedText(const char* text, Align horizontal = Align::Start,
                     Align vertical = Align::Center, float height = 0,
                     const Theme& theme = DefaultTheme());
    void Gap(float height, const Theme& theme = DefaultTheme());
    void SameLine(float spacing, const Theme& theme = DefaultTheme());
}

namespace Nova
{
    bool RangeSlider(const char* label, float* low, float* high, float minimum, float maximum,
                     const Theme& theme = DefaultTheme());
    bool Segmented(const char* id, const char* const* labels, int count, int* selected,
                   const Theme& theme = DefaultTheme());
    bool Knob(const char* label, float* value, float minimum, float maximum,
              float diameter = 64, const Theme& theme = DefaultTheme());
    bool VerticalSlider(const char* label, float* value, float minimum, float maximum,
                        float height = 100, const Theme& theme = DefaultTheme());
    bool Checkbox(const char* label, bool* value, const Theme& theme = DefaultTheme());
    bool BeginContextMenu(const char* id, const Theme& theme = DefaultTheme());
    void EndContextMenu();
    enum class Indicator { Spinner, Dots };
    void Loading(Indicator kind = Indicator::Spinner, float size = 22, const Theme& theme = DefaultTheme());
    // End only when Begin returns true. Height is the expanded body in logical pixels.
    bool BeginCollapsibleCard(const char* title, bool* open, float height, const Theme& theme = DefaultTheme());
    void EndCollapsibleCard();
    void Badge(const char* text, const ImVec4& color, const Theme& theme = DefaultTheme());
    void MiniGraph(const char* id, const float* samples, int count, float minimum, float maximum,
                   float height = 72, const Theme& theme = DefaultTheme());
}


namespace Nova
{
    enum class SplitAxis { Horizontal, Vertical };
    struct SplitOptions
    {
        SplitAxis Axis = SplitAxis::Horizontal; // Horizontal: left/right, vertical: top/bottom
        ImVec2 Size = {0, 240}; // zero uses available space, positive is logical pixels
        float MinimumFirst = 80;
        float MinimumSecond = 80;
        float DividerSize = 8;
        bool Borders = true;
    };
    // Ratio is caller-owned (0..1). Callbacks execute only for visible panes.
    // Returns true if the ratio was changed by dragging, keyboard adjustment or clamping.
    bool SplitPanel(const char* id, float* ratio,
                    const std::function<void()>& first, const std::function<void()>& second,
                    const SplitOptions& options = {}, const Theme& theme = DefaultTheme());

    struct TreeOptions
    {
        float Height = 100; // Expanded body height in logical pixels
        float Indent = 14;
        bool Enabled = true;
    };
    // EndTreeNode only when BeginTreeNode returns true. Nested nodes are supported.
    bool BeginTreeNode(const char* label, bool* open,
                       const TreeOptions& options = {}, const Theme& theme = DefaultTheme());
    void EndTreeNode();
    // Returns true when activated; selection remains caller-owned.
    bool TreeLeaf(const char* label, bool selected = false, const Theme& theme = DefaultTheme());

    struct AccordionOptions
    {
        float Height = 70;
        bool Enabled = true;
    };
    // Items in a group share activeIndex. -1 means no open item.
    // Always use distinct non-negative indices; EndAccordionItem only on true.
    bool BeginAccordionItem(const char* label, int index, int* activeIndex,
                            const AccordionOptions& options = {}, const Theme& theme = DefaultTheme());
    void EndAccordionItem();

    struct DataColumn
    {
        const char* Label;
        float Width = 0; // 0 = stretch, positive = initial logical pixel width
        bool Sortable = true;
    };
    struct DataTableOptions
    {
        float Height = 0; // 0 = no fixed scrolling height
        bool Sortable = true;
        bool Resizable = true;
        bool Striped = true;
        bool FreezeHeader = true;
    };
    struct DataTableSort
    {
        int Column = -1;
        bool Descending = false;
        bool Changed = false;
    };
    // EndDataTable only if BeginDataTable returns true. Caller owns row order and cell contents.
    bool BeginDataTable(const char* id, const DataColumn* columns, int count,
                        const DataTableOptions& options = {}, const Theme& theme = DefaultTheme());
    DataTableSort GetDataTableSort(bool acknowledge = true);
    void DataTableNextRow();
    bool DataTableNextColumn();
    void EndDataTable();

    struct StepperOptions
    {
        float Width = 0; // 0 = fill available width
        bool Enabled = true;
        bool ShowLabel = true;
        const char* FloatFormat = "%.3f"; // valid ImGui floating-point format
    };
    // Editable numeric value with repeatable +/- buttons. Values are clamped to inclusive bounds.
    bool StepperFloat(const char* label, float* value, float minimum, float maximum, float step,
                      const StepperOptions& options = {}, const Theme& theme = DefaultTheme());
    bool StepperInt(const char* label, int* value, int minimum, int maximum, int step = 1,
                    const StepperOptions& options = {}, const Theme& theme = DefaultTheme());
}


namespace Nova
{
    enum class ChartKind { Line, Area, Bars };
    struct ChartSeries
    {
        const char* Label = "";
        const float* Values = nullptr; // sampleCount entries, non-finite samples are gaps
        ImVec4 Color = {0,0,0,0}; // alpha zero chooses a theme-derived color
    };
    struct ChartOptions
    {
        ChartKind Kind = ChartKind::Line;
        float Height = 190;
        bool AutoRange = true;
        float Minimum = 0, Maximum = 1;
        bool Legend = true;
        bool Tooltip = true;
    };
    struct ChartResult
    {
        int HoveredIndex = -1;
        int ClickedIndex = -1;
        float Minimum = 0, Maximum = 1;
    };
    // Read-only data, up to 16 series; optional sample labels have sampleCount entries.
    ChartResult Chart(const char* label, const ChartSeries* series, int seriesCount, int sampleCount,
                      const ChartOptions& options = {}, const Theme& theme = DefaultTheme(),
                      const char* const* sampleLabels = nullptr);

    struct CommandItem
    {
        const char* Label;
        const char* Detail = "";
        const char* Keywords = "";
        bool Enabled = true;
    };
    struct CommandPaletteState
    {
        char Query[128]{};
        int Selected = -1;
        bool Requested = false;
        void Open() { Requested = true; }
    };
    // Call once per frame, outside conditional page content. Returns original command
    // index on activation, otherwise -1. Open from any caller-defined shortcut.
    int CommandPalette(const char* id, const CommandItem* items, int count,
                       CommandPaletteState& state, const Theme& theme = DefaultTheme());

    struct FileDropEvent
    {
        std::string Path;
        ImVec2 Position;
    };
    struct FileDropQueue
    {
        // Host callbacks supply UTF-8 paths in ImGui client coordinates. No file
        // is opened or read. Clear unconsumed events after the frame.
        bool Push(const char* path, ImVec2 position);
        void Clear() { Events.clear(); }
        std::vector<FileDropEvent> Events;
    };
    struct FileDropOptions
    {
        float Height = 100;
        const char* Hint = "Drop files here";
        bool Enabled = true;
    };
    // Accepts coordinate-matched OS events and in-app ImGui payloads named
    // NOVA_FILE_PATH (NUL-terminated UTF-8). Replaces output on a successful drop.
    // Returns the number of paths accepted in this frame.
    int FileDropZone(const char* id, FileDropQueue& queue, std::vector<std::string>& output,
                     const FileDropOptions& options = {}, const Theme& theme = DefaultTheme());
}

namespace Nova
{
    // Returns the activated ancestor index, or -1. The last crumb is the current item.
    int Breadcrumbs(const char* id, const char* const* items, int count,
                    const Theme& theme = DefaultTheme());
    enum class StatusTone { Neutral, Success, Warning, Error };
    // Draws a non-interactive full-width status strip at the current cursor position.
    void StatusBar(const char* status, const char* detail = "",
                   StatusTone tone = StatusTone::Neutral, const Theme& theme = DefaultTheme());

    struct TagInputState { char Draft[128]{}; };
    struct TagInputOptions
    {
        int MaxTags = 16;
        bool Enabled = true;
        const char* Placeholder = "Add tag...";
    };
    // Enter or + adds trimmed non-empty, case-sensitive unique tags. Click a chip to remove.
    // Returns true only if the caller-owned list changes; Draft remains on rejected input.
    bool TagInput(const char* label, std::vector<std::string>& tags, TagInputState& state,
                  const TagInputOptions& options = {}, const Theme& theme = DefaultTheme());

    // Single radio or group. A selected radio cannot toggle itself off.
    bool RadioButton(const char* label, int* value, int choice, bool enabled = true,
                     const Theme& theme = DefaultTheme());
    bool RadioGroup(const char* id, const char* const* labels, int count, int* selected,
                    bool horizontal = false, const Theme& theme = DefaultTheme());

    struct CivilDate { int Year = 2026, Month = 1, Day = 1; };
    bool IsValidDate(CivilDate date); // Gregorian, years 1..9999
    int DaysInMonth(int year, int month); // 0 for an invalid year/month
    int Weekday(CivilDate date); // Monday=0, Sunday=6, invalid=-1
    struct DatePickerState
    {
        bool Expanded = false;
        int Year = 0, Month = 0; // 0 initializes from the selected date
    };
    // Inline calendar; selection closes it. Previous/next month does not change the date.
    bool DatePicker(const char* label, CivilDate* value, DatePickerState& state,
                    const Theme& theme = DefaultTheme());

    struct CivilTime { int Hour = 12, Minute = 0; };
    // 24-hour local wall-clock value (no timezone). Caller owns the value.
    bool TimePicker(const char* label, CivilTime* value, const Theme& theme = DefaultTheme());
}

namespace Nova
{
    struct ListViewColumn
    {
        const char* Label = "";
        float Width = 0; // logical pixels; zero stretches, fixed columns shrink in narrow views
        bool Sortable = true;
    };
    struct ListViewRow
    {
        const char* Key = nullptr; // required unique stable ID, independent of order
        const char* const* Cells = nullptr;
        int CellCount = 0;
        Icon Image{}; // optional first-column vector or borrowed raster icon
        bool Enabled = true;
    };
    struct ListViewState
    {
        int SortColumn = -1; // -1 means no sort requested
        bool Descending = false;
    };
    struct ListViewOptions
    {
        float Height = 240; // logical pixels; zero fills available height
        float RowHeight = 33;
        float RowSpacing = 4;
        float HeaderHeight = 30;
        float Padding = 7;
        float CellPadding = 10;
        float IconSize = 16;
        bool ShowHeader = true;
        bool ReserveIconSpace = false;
        bool Enabled = true;
        const char* EmptyText = "No items";
    };
    struct ListViewResult
    {
        int Clicked = -1;   // row index in the caller's current array
        int Activated = -1; // double-click (or focused Enter)
        bool SortChanged = false;
    };
    // Read-only, virtualized single-selection list. Caller owns selectedKey and row order;
    // on SortChanged reorder the data using state.SortColumn/Descending on the next frame.
    // Keys and cell strings must remain valid during this call.
    ListViewResult ListView(const char* id, const ListViewColumn* columns, int columnCount,
                            const ListViewRow* rows, int rowCount, const char* selectedKey,
                            ListViewState& state, const ListViewOptions& options = {},
                            const Theme& theme = DefaultTheme());

    struct GalleryItem
    {
        const char* Label = "";
        ImTextureRef Texture{};
        ImVec2 ImageSize = {1,1}; // source aspect ratio, used for contain fit
        ImVec2 UV0 = {0,0}, UV1 = {1,1};
        // Optional caller-drawn preview (instead of texture); clipped to the image area.
        void (*Paint)(ImDrawList*, ImVec2 min, ImVec2 max, int index) = nullptr;
    };
    struct GalleryOptions
    {
        float MinTileWidth = 128;
        float ImageHeight = 90;
        int MaxColumns = 4;
        bool Enabled = true;
    };
    // Selects a caller-owned image index; textures are borrowed, not loaded or destroyed.
    bool ImageGallery(const char* id, const GalleryItem* items, int count, int* selected,
                      const GalleryOptions& options = {}, const Theme& theme = DefaultTheme());

    // Zero-based page; count=0 sets page to -1. Compact first/last and nearby pages as space permits.
    bool Pagination(const char* id, int* page, int pageCount, const Theme& theme = DefaultTheme());

    struct FloatingActionOptions
    {
        float Diameter = 44, Margin = 12;
        bool Enabled = true;
        const char* Tooltip = nullptr;
    };
    // Anchors to the visible bottom-right corner of the current window/child, without
    // advancing the layout. Reserve that corner so the button will not overlap other inputs.
    bool FloatingActionButton(const char* id, const Icon& image = {},
                              const FloatingActionOptions& options = {}, const Theme& theme = DefaultTheme());

    struct EditableListState
    {
        int Selected = -1;
        char Draft[128]{};
    };
    struct EditableListOptions
    {
        int MaxItems = 64;
        bool Enabled = true;
    };
    // Select a row to edit its text. Add, save, delete and move commands modify the caller's
    // vector; selection and draft are caller-owned. Empty/whitespace-only edits are rejected.
    bool EditableList(const char* id, std::vector<std::string>& items, EditableListState& state,
                      const EditableListOptions& options = {}, const Theme& theme = DefaultTheme());

    // Integer 0..maximum (1..10); clicking the current star clears if allowClear is true.
    bool Rating(const char* label, int* value, int maximum = 5, bool allowClear = true,
                const Theme& theme = DefaultTheme());

    struct SkeletonOptions
    {
        ImVec2 Size = {0,16}; // 0 width fills; positive logical pixels
        bool Animate = true;
    };
    // Non-interactive placeholder. Reduced motion follows the theme.
    void Skeleton(const char* id, const SkeletonOptions& options = {}, const Theme& theme = DefaultTheme());

    struct ScrollbarOptions
    {
        bool Vertical = true;
        float Length = 140; // logical pixels, 0 uses available axis length
        float Thickness = 12, MinimumThumb = 24;
        bool Enabled = true;
    };
    // Caller-owned offset in the same units as contentExtent/viewportExtent.
    // Returns true on drag, track click, focused keyboard adjustment or clamping.
    bool Scrollbar(const char* id, float* offset, float contentExtent, float viewportExtent,
                   const ScrollbarOptions& options = {}, const Theme& theme = DefaultTheme());
}
