#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
#if USE_NOVA_UI
    static Nova::Confirmation reset;
    static float rounding = 12.f;
    static bool custom = true;

    static void UpdateTheme()
    {
        if (!custom)
        {
            Nova::ClearTheme();
            return;
        }
        Nova::Theme t;
        t.Window = ImColor(19,20,29);
        t.TitleBar = ImColor(29,30,44);
        t.Surface = ImColor(39,40,58);
        t.Accent = ImColor(152,115,252);
        t.Text = ImColor(242,243,255);
        t.Border = ImColor(61,62,86);
        t.TabSelected = ImColor(56,50,82);
        t.Rounding = rounding;
        t.WindowPadding = {16,14};
        t.ItemSpacing = {10,10};
        t.Animations.PanelCurve = Nova::Easing::EaseOutCubic;
        Nova::SetTheme(t);
    }
#endif

    static void ConfigureWindow()
    {
#if USE_NOVA_UI
        auto& window = MenuWindow();
        window.Bar.Title = "Window settings";
        window.Bar.ShowMinimize = window.Bar.ShowMaximize = true;
        window.Bar.ShowSymbols = true;
        window.AnimateWindow = true;
        window.Shadow = true;
        window.SmoothScrolling = true;
        UpdateTheme();
#endif
    }

    void OnInitialize() { ConfigureWindow(); }
    void OnRender() {}
    void OnShutdown() {}

    void OnMenu()
    {
#if USE_NOVA_UI
        auto& window = MenuWindow();
        const auto& theme = GetNovaTheme();
        Nova::ToggleOptions row;
        row.AlignRight = true;
        if (Nova::BeginCard("Window",theme))
        {
            Nova::Toggle("Smooth scrolling",&window.SmoothScrolling,row,theme);
            Nova::Toggle("Animate window",&window.AnimateWindow,row,theme);
            Nova::Toggle("Window shadow",&window.Shadow,row,theme);
            Nova::Toggle("Control symbols",&window.Bar.ShowSymbols,row,theme);
        }
        Nova::EndCard();
        if (Nova::Button("Reset layout",{},theme)) reset.Open();
        if (Nova::ConfirmDialog("Reset layout?","Restore the example's window style and controls?",
            reset,theme,"Reset","Cancel") == Nova::Decision::Confirmed)
        {
            custom = true;
            rounding = 12.f;
            window = {};
            ConfigureWindow();
            Notify(Toast::Success,"Layout reset");
        }
        if (Nova::BeginCard("Custom style",theme))
        {
            if (Nova::Toggle("Use custom theme",&custom,row,theme)) UpdateTheme();
            if (custom && Nova::SliderFloat("Rounding",&rounding,0,20,{},theme)) UpdateTheme();
            Nova::SliderFloat("Shadow spread",&window.ShadowSpread,1,32,{},theme);
            Nova::SliderFloat("Button size",&window.Bar.ButtonDiameter,10,28,{},theme);
            Nova::SliderFloat("Button spacing",&window.Bar.ButtonSpacing,2,18,{},theme);
            Nova::Toggle("Center title",&window.Bar.CenterTitle,row,theme);
            Nova::Toggle("Show minimize",&window.Bar.ShowMinimize,row,theme);
            Nova::Toggle("Show maximize",&window.Bar.ShowMaximize,row,theme);
            Nova::Toggle("Show close",&window.Bar.ShowClose,row,theme);
        }
        Nova::EndCard();
#endif
    }
}
#endif
