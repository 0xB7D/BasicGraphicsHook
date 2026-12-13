#include "detail.hpp"

namespace Nova
{
    bool BeginColumns(const char* id, int maximum, const LayoutOptions& options, const Theme& theme)
    {
        if (maximum < 1 || ImGui::GetCurrentWindow()->SkipItems)
            return false;

        const auto units = [&](float x) {
            return std::isfinite(x) ? Detail::Px(ImMax(0.f, x), theme) : 0.f;
        };
        const float width = ImMax(1.f, ImGui::GetContentRegionAvail().x);
        const float gap = ImMin(width, units(options.Gap.x));
        const float minimum = ImMax(1.f, units(options.MinColumnWidth));
        const int limit = ImMin(maximum, IMGUI_TABLE_MAX_COLUMNS);
        const int count = ImMax(1, int(ImMin(float(limit), (width + gap) / (minimum + gap))));
        ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchSame |
            ImGuiTableFlags_NoPadOuterX | ImGuiTableFlags_NoSavedSettings;
        if (options.Resizable && count > 1)
            flags |= ImGuiTableFlags_Resizable | ImGuiTableFlags_NoBordersInBodyUntilResize;

        ImGui::PushID(id);
        // Keep separate table widths for each responsive column count.
        ImGui::PushID(count);
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(gap * .5f, units(options.Gap.y) * .5f));
        if (!ImGui::BeginTable("##layout", count, flags))
        {
            ImGui::PopStyleVar();
            ImGui::PopID();
            ImGui::PopID();
            return false;
        }
        const float ratio = std::isfinite(options.SplitRatio)
            ? ImClamp(options.SplitRatio, .05f, .95f) : .5f;
        for (int i = 0; i < count; ++i)
        {
            const float weight = count == 2 ? (i == 0 ? ratio : 1.f - ratio) : 1.f;
            ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, weight);
        }
        ImGui::TableNextColumn();
        ImGui::PushID(0);
        return true;
    }

    bool BeginColumns(int maximum, const LayoutOptions& options, const Theme& theme)
    {
        return BeginColumns("##columns", maximum, options, theme);
    }

    void NextColumn()
    {
        ImGui::PopID();
        ImGui::TableNextColumn();
        ImGui::PushID(ImGui::TableGetRowIndex() * ImGui::TableGetColumnCount()
                      + ImGui::TableGetColumnIndex());
    }

    void EndColumns()
    {
        ImGui::PopID();
        ImGui::EndTable();
        ImGui::PopStyleVar();
        ImGui::PopID();
        ImGui::PopID();
    }

    void AlignedText(const char* text, Align horizontal, Align vertical, float height, const Theme& theme)
    {
        if (ImGui::GetCurrentWindow()->SkipItems)
            return;
        auto fraction = [](Align a) { return a == Align::Center ? .5f : a == Align::End ? 1.f : 0.f; };
        ImGui::Dummy({ImMax(1.f, ImGui::GetContentRegionAvail().x),
                      ImMax(ImGui::GetTextLineHeight(), Detail::Px(height, theme))});
        if (ImGui::IsItemVisible())
            Detail::Label(ImGui::GetWindowDrawList(), ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()),
                          text, theme.Text, {fraction(horizontal), fraction(vertical)});
    }

    void Gap(float height, const Theme& theme)
    {
        if (height > 0 && std::isfinite(height))
        {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
            ImGui::Dummy({0, Detail::Px(height, theme)});
            ImGui::PopStyleVar();
        }
    }

    void SameLine(float spacing, const Theme& theme)
    {
        ImGui::SameLine(0, Detail::Px(ImMax(0.f, spacing), theme));
    }
}
