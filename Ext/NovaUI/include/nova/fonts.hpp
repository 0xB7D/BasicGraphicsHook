#pragma once
#include <imgui.h>
#include <cmath>
#include <climits>
#include <filesystem>
#include <fstream>
#include <cstring>
#include <string_view>

namespace Nova::Fonts
{
    namespace Detail
    {
        // Keep names on the atlas itself. No registry can outlive its fonts.
        inline bool Configure(std::string_view name, ImFontConfig& cfg)
        {
            if (!ImGui::GetCurrentContext() || name.empty() || name.size() > sizeof(cfg.Name)-5 ||
                name.find('\0') != std::string_view::npos) return false;
            std::memcpy(cfg.Name,"NUI:",4);
            std::memcpy(cfg.Name+4,name.data(),name.size());
            cfg.Name[4+name.size()] = 0;
            cfg.Flags |= ImFontFlags_NoLoadError;
            return true;
        }

        template<class Loader>
        ImFont* Register(std::string_view name, Loader loader)
        {
            ImFontConfig cfg;
            if (!Configure(name,cfg)) return nullptr;
            auto* atlas = ImGui::GetIO().Fonts;
            for (const auto& source : atlas->Sources)
                if (std::strcmp(source.Name,cfg.Name)==0) return source.DstFont;
            if (atlas->Locked) return nullptr;
            return loader(atlas,cfg);
        }
    }

    inline ImFont* Find(std::string_view name)
    {
        if (!ImGui::GetCurrentContext() || name.empty()) return nullptr;
        for (const auto& source : ImGui::GetIO().Fonts->Sources)
        {
            std::string_view key(source.Name);
            if (key.starts_with("NUI:") && key.substr(4)==name) return source.DstFont;
        }
        return nullptr;
    }

    // Register trusted fonts during OnInitialize. Embedded bytes must stay alive.
    inline ImFont* Embedded(std::string_view name, const unsigned char* bytes, int length)
    {
        if (!bytes || length <= 100) return nullptr;
        return Detail::Register(name,[&](ImFontAtlas* atlas,ImFontConfig& cfg) {
            cfg.FontDataOwnedByAtlas = false;
            return atlas->AddFontFromMemoryTTF(const_cast<unsigned char*>(bytes),length,16.f,&cfg);
        });
    }

    inline ImFont* File(std::string_view name, const char* path)
    {
        if (!path || !*path) return nullptr;
        return Detail::Register(name,[&](ImFontAtlas* atlas,ImFontConfig& cfg) {
            // Reject short reads and lengths that cannot fit ImGui's int API.
            // Read the same open file we measured, including on Unicode paths.
            std::ifstream input;
            try
            {
                input.open(std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(path))),std::ios::binary | std::ios::ate);
            }
            catch (const std::filesystem::filesystem_error&) { return static_cast<ImFont*>(nullptr); }
            const std::streamoff size=input.tellg();
            if (!input || size<=100 || size>INT_MAX) return static_cast<ImFont*>(nullptr);
            input.seekg(0);
            auto* bytes=ImGui::MemAlloc(static_cast<size_t>(size));
            if (!bytes || !input.read(static_cast<char*>(bytes),size))
            {
                if (bytes) ImGui::MemFree(bytes);
                return static_cast<ImFont*>(nullptr);
            }
            cfg.FontDataOwnedByAtlas=true;
            return atlas->AddFontFromMemoryTTF(bytes,static_cast<int>(size),16.f,&cfg);
        });
    }

    inline ImFont* Bitmap(std::string_view name)
    {
        return Detail::Register(name,[](ImFontAtlas* atlas,ImFontConfig& cfg) {
            cfg.PixelSnapH = true;
            return atlas->AddFontDefaultBitmap(&cfg);
        });
    }

    inline bool SetDefault(std::string_view name)
    {
        auto* font = Find(name);
        if (!font) return false;
        ImGui::GetIO().FontDefault = font;
        return true;
    }

    class Scope
    {
        bool pushed = false;
    public:
        explicit Scope(std::string_view name, float size = 0)
        {
            if (!ImGui::GetCurrentContext()) return;
            auto* font = Find(name);
            if (!(size > 0) || !std::isfinite(size)) size = 0;
            if (!font && size == 0) return;
            ImGui::PushFont(font,size);
            pushed = true;
        }
        explicit Scope(float size) : Scope({},size) {}
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
        ~Scope() { if (pushed) ImGui::PopFont(); }
    };
}
