#pragma once
#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui_internal.h"
#include "nova/nova.hpp"
#include <algorithm>
#include <cmath>

namespace Nova::Detail
{
    inline float Px(float x, const Theme& t) { return x * ImMax(0.1f, t.Scale); }
    inline ImVec2 Px(ImVec2 v, const Theme& t) { return ImVec2(Px(v.x, t), Px(v.y, t)); }
    inline ImU32 Color(const ImVec4& c) { return ImGui::GetColorU32(c); }
    inline ImVec4 Mix(const ImVec4& a, const ImVec4& b, float f) { return ImLerp(a, b, ImClamp(f, 0.0f, 1.0f)); }
    inline void StoreAnimation(ImGuiID id, const Tween& tween)
    {
        auto* storage = ImGui::GetStateStorage();
        storage->SetFloat(ImHashStr("value",0,id),tween.Value);
        storage->SetFloat(ImHashStr("from",0,id),tween.From);
        storage->SetFloat(ImHashStr("target",0,id),tween.Target);
        storage->SetFloat(ImHashStr("elapsed",0,id),tween.Elapsed);
    }
    inline void ResetAnimation(ImGuiID id, const char* key, float value)
    {
        Tween tween;
        tween.Reset(value);
        StoreAnimation(ImHashStr(key,0,id),tween);
    }
    inline float Animate(ImGuiID id, const char* key, float target, const Theme& theme,
                         float duration, Easing curve)
    {
        const ImGuiID animationId = ImHashStr(key,0,id);
        auto* storage = ImGui::GetStateStorage();
        Tween tween;
        // Preserve the initial sample so a later change can animate from it.
        const ImGuiID valueKey = ImHashStr("value",0,animationId);
        const ImGuiID targetKey = ImHashStr("target",0,animationId);
        tween.Value = storage->GetFloat(valueKey, NAN);
        if (std::isnan(tween.Value))
        {
            // The first sample is settled. Allocate the remaining keys on first motion.
            storage->SetFloat(valueKey,target);
            return target;
        }
        tween.Target = storage->GetFloat(targetKey,tween.Value);
        // Both must match. A reversal may already be at the new target.
        if (tween.Value == target && tween.Target == target)
            return target;
        const bool retarget = tween.Target != target;
        if (!retarget)
        {
            tween.From=storage->GetFloat(ImHashStr("from",0,animationId),tween.Value);
            tween.Elapsed=storage->GetFloat(ImHashStr("elapsed",0,animationId),0.0f);
        }
        // A component-specific zero always disables its animation. Positive legacy overrides
        // remain supported for callers that previously set AnimationSeconds.
        if (!AnimationsEnabled(theme) || duration<=0) duration=0;
        else if (theme.AnimationSeconds>0) duration=theme.AnimationSeconds;
        tween.Advance(target,ImGui::GetIO().DeltaTime,duration,curve);
        storage->SetFloat(valueKey,tween.Value);
        if (retarget)
        {
            storage->SetFloat(targetKey,tween.Target);
            storage->SetFloat(ImHashStr("from",0,animationId),tween.From);
        }
        storage->SetFloat(ImHashStr("elapsed",0,animationId),tween.Elapsed);
        return tween.Value;
    }
    inline float Animate(ImGuiID id, const char* key, float target, const Theme& theme,float duration)
    {
        return Animate(id,key,target,theme,duration,theme.Animations.WidgetCurve);
    }
    inline void Frame(ImDrawList* d, const ImRect& r, const ImVec4& fill, const ImVec4& border, float rounding, float thickness)
    {
        d->AddRectFilled(r.Min, r.Max, Color(fill), rounding);
        if (thickness > 0)
            d->AddRect(r.Min, r.Max, Color(border), rounding, ImDrawFlags_None, thickness);
    }
    inline void DrawIcon(ImDrawList* d, const Icon& icon, ImVec2 pos, float size)
    {
        if (!icon || size <= 0) return;
        const ImU32 color = ImGui::GetColorU32(icon.Tint);
        if (icon.Paint) icon.Paint(d, pos, size, color);
        else d->AddImage(icon.Texture, pos, pos + ImVec2(size, size), icon.UV0, icon.UV1, color);
    }
    inline void Label(ImDrawList* d, const ImRect& bounds, const char* text, const ImVec4& col, ImVec2 alignment)
    {
        if (!text || !*text || bounds.Max.x <= bounds.Min.x || bounds.Max.y <= bounds.Min.y)
            return;
        const auto lo=d->GetClipRectMin(), hi=d->GetClipRectMax();
        if (bounds.Max.x<=lo.x || bounds.Max.y<=lo.y || bounds.Min.x>=hi.x || bounds.Min.y>=hi.y)
            return;
        const auto color=Color(col);
        if (!(color & IM_COL32_A_MASK)) return;
        const char* end = ImGui::FindRenderedTextEnd(text);
        if (end==text) return;
        ImVec2 size = ImGui::CalcTextSize(text, end);
        ImVec2 p = bounds.Min + ImVec2((bounds.GetWidth() - size.x) * alignment.x,
                                       (bounds.GetHeight() - size.y) * alignment.y);
        // Fine clipping keeps adjacent labels on the same draw command.
        const ImVec4 clip(bounds.Min.x,bounds.Min.y,bounds.Max.x,bounds.Max.y);
        d->AddText(nullptr,0.f,p,color,text,end,0.f,&clip);
    }
    inline bool IsDisabled() { return (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0; }
}
