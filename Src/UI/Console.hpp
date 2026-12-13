#pragma once
// Included by GraphicsHook.hpp only in builds with the GUI console enabled.
#include <ctime>
#include <deque>
#include <optional>
#include <vector>

namespace GraphicsHooks::Log
{
    namespace Viewer
    {
        static_assert(BGH_CONSOLE_HISTORY > 0, "BGH_CONSOLE_HISTORY must be positive");
        struct Entry
        {
            Toast level;
            char time[10]{};
            double created;
            std::string message;
        };

        // One history per DLL. Only access it from serialized application callbacks.
        struct History
        {
            std::deque<Entry> rows;
            unsigned long long revision = 0;
        };
        inline History& Data()
        {
            static History history;
            return history;
        }

        inline void Append(Toast level, const char* text, bool popup)
        {
            if (!text || !*text) return;
            Entry entry{level, {}, ImGui::GetTime(), text};
            std::time_t now = std::time(nullptr);
            std::tm local{};
#ifdef _WIN32
            const bool valid = localtime_s(&local, &now) == 0;
#else
            const bool valid = localtime_r(&now, &local) != nullptr;
#endif
            if (valid) std::strftime(entry.time, sizeof(entry.time), "%H:%M:%S", &local);
            // Keep each log entry on one line for clipping and horizontal scrolling.
            for (char& ch : entry.message)
                if (ch == '\r' || ch == '\n') ch = ' ';
            auto& history = Data();
            history.rows.push_back(std::move(entry));
            if (history.rows.size() > BGH_CONSOLE_HISTORY) history.rows.pop_front();
            ++history.revision;
            if (popup) Notify(level, text);
        }
    }

    inline void Success(const char* text, bool popup = false) { Viewer::Append(Toast::Success,text,popup); }
    inline void Warning(const char* text, bool popup = false) { Viewer::Append(Toast::Warning,text,popup); }
    inline void Error(const char* text, bool popup = false) { Viewer::Append(Toast::Error,text,popup); }
    inline void Info(const char* text, bool popup = false) { Viewer::Append(Toast::Info,text,popup); }
    inline void Clear()
    {
        auto& history = Viewer::Data();
        history.rows.clear();
        ++history.revision;
    }
}

namespace Nova
{
    // Keep an instance per independently filtered view. Console() supplies a default.
    struct ConsoleView
    {
        ImGuiTextFilter search;
        int level = 0;
        bool follow = true;
        bool timestamps = true;
        bool animate = true;
        float height = 0; // 0 fills remaining space
        unsigned long long revision = 0;
        std::vector<int> matches;
        int previousLevel = -1;
        int scrollFrames = 0;
        ImGuiTextBuffer clipboard;
        int scanned = 0;
    };

    inline void Console(const char* title, ConsoleView& view)
    {
        using namespace GraphicsHooks;
        auto& history = Log::Viewer::Data();
        const auto& rows = history.rows;
        const float em = ImGui::GetFontSize();
        const auto& style = ImGui::GetStyle();
        ImGui::PushID(title);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(.48f*em,.38f*em));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(.5f*em,.28f*em));
        ImGui::BeginGroup();
        const float rowEnd = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(title);
        ImGui::SameLine();
        ImGui::TextDisabled("(%d)", static_cast<int>(rows.size()));
        const float buttons = ImGui::CalcTextSize("CopyClear").x + 4*style.FramePadding.x + style.ItemSpacing.x;
        const float gap = rowEnd - buttons - ImGui::GetItemRectMax().x;
        if (gap > style.ItemSpacing.x) ImGui::SameLine(0,gap);
        const bool copy = ImGui::Button("Copy");
        ImGui::SetItemTooltip("Copy matching entries");
        ImGui::SameLine();
        if (ImGui::Button("Clear")) Log::Clear();
        ImGui::SetItemTooltip("Clear all entries");
        const float width = ImGui::GetContentRegionAvail().x;
        const bool wide = width >= 15*em;
        const float combo = wide ? 8*em : width;
        ImGui::SetNextItemWidth(wide ? width - combo - style.ItemSpacing.x : width);
        const bool edited = ImGui::InputTextWithHint("##search","Search",view.search.InputBuf,
            sizeof(view.search.InputBuf));
        if (edited) view.search.Build();
        ImGui::SetItemTooltip("Search text, separate terms with commas or exclude with -word");
        if (wide) ImGui::SameLine();
        ImGui::SetNextItemWidth(combo);
        ImGui::Combo("##severity",&view.level,"All levels\0Success\0Warning\0Error\0Info\0");
        const bool followChanged = ImGui::Checkbox("Auto-scroll",&view.follow);
        if (width > 14*em) ImGui::SameLine();
        ImGui::Checkbox("Time",&view.timestamps);

        const bool changed = edited || view.previousLevel != view.level || view.revision != history.revision;
        if (changed)
        {
            // Each append increments revision once. Clearing or dropping a row
            // invalidates all saved indices, even if the final size is unchanged.
            const int total = static_cast<int>(rows.size());
            const bool appendOnly = !edited && view.previousLevel==view.level &&
                total>=view.scanned && history.revision-view.revision==
                static_cast<unsigned long long>(total-view.scanned);
            if (!appendOnly) view.matches.clear();
            for (int i=appendOnly ? view.scanned : 0; i<total; ++i)
            {
                const auto& row = rows[i];
                if (view.level && view.level != static_cast<int>(row.level)+1) continue;
                if (view.search.PassFilter(row.message.c_str())) view.matches.push_back(i);
            }
            view.scanned = total;
            view.previousLevel = view.level;
            view.revision = history.revision;
        }
        if (copy && !view.matches.empty())
        {
            auto& out = view.clipboard;
            out.clear();
            for (int index : view.matches)
            {
                const auto& row = rows[index];
                if (view.timestamps) out.appendf("%s  ",row.time);
                out.appendf("[%s] %s\n", Elements::SeverityLabels[static_cast<int>(row.level)],row.message.c_str());
            }
            ImGui::SetClipboardText(out.c_str());
            out.clear();
        }

        // The horizontal scrollbar can change the visible height one frame later.
        if (changed || followChanged) view.scrollFrames = 3;
        float height = view.height > 0 ? view.height : ImGui::GetContentRegionAvail().y;
        if (height < 6*em) height = 6*em;
        ImGui::PushStyleColor(ImGuiCol_ChildBg,ImVec4(.065f,.073f,.094f,1));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(.65f*em,.65f*em));
        const bool open = ImGui::BeginChild("##history",{0,height},ImGuiChildFlags_Borders,
            ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
        if (open)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(.5f*em,.46f*em));
            if (view.matches.empty())
                ImGui::TextColored({.66f,.69f,.75f,1},"%s",rows.empty() ? "No entries yet" : "No results");
            const double now = ImGui::GetTime();
            const bool animateRows = view.animate && GraphicsHooks::UIAnimationsEnabled();
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(view.matches.size()),ImGui::GetTextLineHeightWithSpacing());
            while (clipper.Step())
            {
                for (int i=clipper.DisplayStart; i<clipper.DisplayEnd; ++i)
                {
                    const auto& row = rows[view.matches[i]];
                    const int severity = static_cast<int>(row.level);
                    const double age = now-row.created;
                    const float fade = animateRows && age >= 0 && age < .18
                        ? .25f + .75f*static_cast<float>(age/.18) : 1.f;
                    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, style.Alpha*fade);
                    if (view.timestamps)
                    {
                        ImGui::TextColored({.62f,.66f,.73f,1},"%s",row.time);
                        ImGui::SameLine();
                    }
                    const auto tint = ImGui::ColorConvertU32ToFloat4(Elements::SeverityColors[severity]);
                    ImGui::TextColored(tint,"%-7s",Elements::SeverityLabels[severity]);
                    ImGui::SameLine();
                    ImGui::TextColored(tint,"%s",row.message.c_str());
                    ImGui::PopStyleVar();
                }
            }
            if (view.follow && view.scrollFrames > 0 && !view.matches.empty())
            {
                ImGui::SetScrollY(ImGui::GetCursorPosY() + style.WindowPadding.y);
                --view.scrollFrames;
            }
            ImGui::PopStyleVar();
        }
        ImGui::EndChild();
        ImGui::EndGroup();
        ImGui::PopStyleVar(2);
        ImGui::PopID();
    }

    namespace Detail
    {
        inline std::optional<ConsoleView> defaultConsole;
    }

    inline void Console(const char* title = "Console")
    {
        auto& view = Detail::defaultConsole;
        if (!view) view.emplace();
        Console(title,*view);
    }
}
