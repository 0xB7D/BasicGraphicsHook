#pragma once
#include "Appearance.hpp"
#include <Windows.h>
#include <string>

namespace GraphicsHooks::UI
{
    inline std::wstring SettingsFile()
    {
        wchar_t base[MAX_PATH]{};
        const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH);
        if (!length || length >= MAX_PATH) return {};
        std::wstring folder = std::wstring(base) + L"\\BasicGraphicsHook";
        if (!CreateDirectoryW(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return {};
        return folder + L"\\appearance.ini";
    }

    inline bool PreferencesIO(bool save)
    {
#if BGH_SAVE_SETTINGS
        const auto file = SettingsFile();
        if (file.empty()) return false;
        auto& prefs = Detail::prefs;
        bool ok = true;
        auto field = [&](const wchar_t* name, int value) -> int
        {
            if (!save) return static_cast<int>(GetPrivateProfileIntW(L"UI", name, value, file.c_str()));
            if (!WritePrivateProfileStringW(L"UI", name, std::to_wstring(value).c_str(), file.c_str())) ok = false;
            return value;
        };
        SetTheme(static_cast<Theme>(field(L"Theme", static_cast<int>(prefs.theme))));
        SetScale(field(L"ScalePercent", static_cast<int>(prefs.scale * 100 + 0.5f)) / 100.0f);
        SetFontSize(field(L"FontTenths", static_cast<int>(prefs.fontSize * 10 + 0.5f)) / 10.0f);
        SetMenuKey(field(L"Key", prefs.key));
        SetDpiScaling(field(L"DPI", prefs.dpi) != 0);
        SetAnimations(field(L"Animate", prefs.animate) != 0);
        const int accent = field(L"AccentRGB", prefs.accent + 1);
        if (accent >= 0 && accent <= 0x1000000) prefs.accent = accent - 1;
        return ok;
#else
        (void)save;
        return true;
#endif
    }
}
