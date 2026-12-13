#pragma once
#include "Config.hpp"
#include <cmath>

namespace GraphicsHooks
{
    enum class Theme { Dark, Light, Classic };
    namespace Detail
    {
        struct Preferences
        {
            Theme theme = Theme::Dark;
            int accent = -1;
            float scale = 1.0f;
            float fontSize = BGH_FONT_SIZE;
            int key = BGH_MENU_KEY;
            bool dpi = BGH_DPI_SCALING != 0;
            bool animate = BGH_ANIMATIONS != 0;
        };
        inline Preferences prefs{};
    }

    inline Theme GetTheme() noexcept { return Detail::prefs.theme; }
    inline float GetScale() noexcept { return Detail::prefs.scale; }
    inline int GetMenuKey() noexcept { return Detail::prefs.key; }
    inline void SetTheme(Theme value) noexcept
    {
        if (value >= Theme::Dark && value <= Theme::Classic) Detail::prefs.theme = value;
    }
    inline void SetScale(float value) noexcept
    {
        if (std::isfinite(value) && value >= 0.75f && value <= 2.0f) Detail::prefs.scale = value;
    }
    inline void SetMenuKey(int value) noexcept
    {
        if (value >= 8 && value <= 254) Detail::prefs.key = value;
    }
    inline void SetFontSize(float value) noexcept
    {
        if (std::isfinite(value) && value >= 12 && value <= 32) Detail::prefs.fontSize = value;
    }
    inline void SetDpiScaling(bool value) noexcept { Detail::prefs.dpi = value; }
    inline void SetAnimations(bool value) noexcept { Detail::prefs.animate = value; }
    inline void ResetAccent() noexcept { Detail::prefs.accent = -1; }
    inline void SetAccent(float r, float g, float b) noexcept
    {
        auto channel = [](float x) { return x >= 0 && x <= 1; };
        if (!channel(r) || !channel(g) || !channel(b)) return;
        auto rgb = [](float x) { return static_cast<int>(x * 255.f + .5f); };
        Detail::prefs.accent = (rgb(r) << 16) | (rgb(g) << 8) | rgb(b);
    }
    inline void ResetAppearance() noexcept { Detail::prefs = {}; }
}
