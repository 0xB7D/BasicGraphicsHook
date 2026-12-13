#pragma once

#include "imgui.h"
#include <cstddef>

namespace Nova
{
    inline constexpr const char* Version = "0.3.1";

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
    };

    const Theme& DefaultTheme();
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
        explicit operator bool() const
        {
            return Paint || Texture._TexData != nullptr || Texture._TexID != ImTextureID_Invalid;
        }
    };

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
    };
    bool Button(const char* label, const ButtonOptions& options = {},
                const Theme& theme = DefaultTheme());

    struct ToggleOptions
    {
        float Width = 42.0f;
        float Height = 23.0f;
        bool ShowLabel = true;
        bool LabelOnRight = false;
        bool AlignRight = false; // place switch at right edge when label is on left
        bool Enabled = true;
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
        bool StretchDock = false; // extend the rounded dock to Width (or the available width) without stretching the tabs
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
