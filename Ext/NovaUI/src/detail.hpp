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
    inline bool Orbit(const Theme& t) { return t.Visual!=VisualStyle::Classic; }
    inline bool Nebula(const Theme& t) { return t.Visual==VisualStyle::Nebula; }
    inline bool Vanguard(const Theme& t) { return t.Visual==VisualStyle::Vanguard; }
    inline bool Mono(const Theme& t) { return t.Visual==VisualStyle::Mono; }
    inline bool Ember(const Theme& t) { return t.Visual==VisualStyle::Ember; }
    inline bool Slate(const Theme& t) { return t.Visual==VisualStyle::Slate; }
    inline float ControlRadius(const Theme& t,const ImRect& r)
    { return (Vanguard(t)||Mono(t)||Ember(t)||Slate(t))?Px(ImMax(0.f,t.Rounding),t):ImMin(r.GetWidth(),r.GetHeight())*.5f; }
    inline void AngularFrame(ImDrawList* d,const ImRect& r,ImVec4 fill,const Theme& t,float highlight=0)
    {
        if(r.GetWidth()<=0 || r.GetHeight()<=0) return;
        const float cut=ImClamp(Px(t.Rounding*1.35f,t),0.f,ImMin(r.GetWidth(),r.GetHeight())*.24f);
        if(cut<.01f)
        {
            Frame(d,r,fill,Mix(t.Border,t.Accent,ImSaturate(highlight*.75f)),0,Px(t.BorderSize,t));
            return;
        }
        const ImVec2 pts[]={{r.Min.x,r.Min.y},{r.Max.x-cut,r.Min.y},{r.Max.x,r.Min.y+cut},
                           {r.Max.x,r.Max.y},{r.Min.x+cut,r.Max.y},{r.Min.x,r.Max.y-cut}};
        const int start=d->VtxBuffer.Size;
        d->AddConvexPolyFilled(pts,6,Color(fill));
        ImGui::ShadeVertsLinearColorGradientKeepAlpha(d,start,d->VtxBuffer.Size,r.Min,{r.Min.x,r.Max.y},
            Color(Mix(fill,t.Handle,.045f)),Color(Mix(fill,t.Window,.12f)));
        if(t.BorderSize>0)
        {
            auto edge=Mix(t.Border,t.Accent,ImSaturate(highlight*.75f)); edge.w*=fill.w;
            d->AddPolyline(pts,6,Color(edge),ImDrawFlags_Closed,Px(t.BorderSize,t));
        }
    }
    inline float Pill(const ImRect& r) { return ImMin(r.GetWidth(),r.GetHeight())*.5f; }
    inline void FloatingFrame(ImDrawList* d,const ImRect& r,ImVec4 fill,const Theme& t,float rounding,float highlight=0)
    {
        if (r.GetWidth()<=0 || r.GetHeight()<=0) return;
        if (Slate(t))
        {
            Frame(d,r,fill,t.Border,ControlRadius(t,r),0);
            return;
        }
        if (Ember(t))
        {
            const float edge=Px(t.BorderSize,t);
            Frame(d,r,fill,Mix(t.Border,t.Accent,highlight*.32f),ControlRadius(t,r),edge);
            if(highlight>.55f && edge>0 && r.GetWidth()>Px(8,t))
                d->AddLine({r.Min.x+Px(4,t),r.Min.y+edge*.5f},{r.Max.x-Px(4,t),r.Min.y+edge*.5f},Color(Mix(t.Border,t.Accent,highlight*.65f)),edge);
            return;
        }
        if (Mono(t)) { Frame(d,r,fill,t.Border,ControlRadius(t,r),0); return; }
        if (Vanguard(t)) { AngularFrame(d,r,fill,t,highlight); return; }
        if (Nebula(t))
        {
            const float scale=Px(1,t);
            for (int i=3;i>=1;--i)
            {
                const float spread=scale*i*1.6f;
                const auto offset=ImVec2(0,scale*4);
                d->AddRectFilled(r.Min+offset-ImVec2(spread,spread),r.Max+offset+ImVec2(spread,spread),
                    Color(ImVec4(0,0,0,.06f*fill.w)),rounding+spread);
            }
            if (highlight>.16f)
            {
                for (int i=3;i>=1;--i)
                {
                    const float spread=scale*i*1.5f;
                    auto glow=t.Accent; glow.w*=highlight*.045f*fill.w;
                    d->AddRectFilled(r.Min-ImVec2(spread,spread),r.Max+ImVec2(spread,spread),Color(glow),rounding+spread);
                }
            }
            const int start=d->VtxBuffer.Size;
            d->AddRectFilled(r.Min,r.Max,Color(fill),rounding);
            auto upper=Mix(fill,t.Handle,.045f+highlight*.04f);
            auto lower=Mix(fill,t.Window,.15f);
            ImGui::ShadeVertsLinearColorGradientKeepAlpha(d,start,d->VtxBuffer.Size,r.Min,{r.Min.x,r.Max.y},Color(upper),Color(lower));
            if (highlight>.45f)
            {
                auto edge=t.Accent; edge.w*=highlight*.38f;
                d->AddRect(r.Min,r.Max,Color(edge),rounding,0,scale);
            }
            return;
        }
        // Two soft shadow bands and a rounded vertical surface gradient.
        const ImVec2 offset(0,Px(3,t));
        auto shadow=ImVec4(0,0,0,.13f*fill.w);
        d->AddRectFilled(r.Min+offset-ImVec2(Px(2,t),Px(2,t)),r.Max+offset+ImVec2(Px(2,t),Px(2,t)),Color(shadow),rounding+Px(2,t));
        shadow.w*=1.6f;
        d->AddRectFilled(r.Min+offset,r.Max+offset,Color(shadow),rounding);
        const int start=d->VtxBuffer.Size;
        d->AddRectFilled(r.Min,r.Max,Color(fill),rounding);
        const auto top=Mix(fill,t.Handle,.045f+highlight*.07f);
        const auto bottom=Mix(fill,t.Window,.17f);
        ImGui::ShadeVertsLinearColorGradientKeepAlpha(d,start,d->VtxBuffer.Size,r.Min,ImVec2(r.Min.x,r.Max.y),Color(top),Color(bottom));
        auto edge=Mix(t.Border,t.Accent,highlight*.65f);
        edge.w*=.65f;
        if(t.BorderSize>0) d->AddRect(r.Min,r.Max,Color(edge),rounding,0,Px(t.BorderSize,t));
    }

    inline void DrawImageInRect(ImDrawList* d,const Icon& icon,const ImRect& box,bool contain=true)
    {
        if(!icon || box.GetWidth()<=0 || box.GetHeight()<=0) return;
        ImVec2 fit=box.GetSize();
        if(icon.Paint)
        {
            const float size=ImMin(fit.x,fit.y);
            d->PushClipRect(box.Min,box.Max,true);
            icon.Paint(d,box.GetCenter()-ImVec2(size,size)*.5f,size,ImGui::GetColorU32(icon.Tint));
            d->PopClipRect();
            return;
        }
        if(contain && std::isfinite(icon.SourceSize.x) && std::isfinite(icon.SourceSize.y) &&
           icon.SourceSize.x>0 && icon.SourceSize.y>0)
        {
            const double ratio=double(icon.SourceSize.x)/icon.SourceSize.y;
            if(ratio>double(fit.x)/fit.y) fit.y=float(fit.x/ratio);
            else fit.x=float(fit.y*ratio);
        }
        if(fit.x>0&&fit.y>0)
            d->AddImage(icon.Texture,box.GetCenter()-fit*.5f,box.GetCenter()+fit*.5f,icon.UV0,icon.UV1,ImGui::GetColorU32(icon.Tint));
    }
    inline void DrawIcon(ImDrawList* d, const Icon& icon, ImVec2 pos, float size)
    {
        if(size>0) DrawImageInRect(d,icon,{pos,pos+ImVec2(size,size)});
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
