#pragma once
#include <imgui.h>
#include <cmath>
#if USE_NOVA_UI
#include <nova/icons.hpp>
#endif

namespace GraphicsHooks::Icons
{
    // Custom painters use the same signature. Position and size are screen pixels.
    using Painter = void (*)(ImDrawList*, ImVec2, float, ImU32);
    namespace Detail
    {
        struct Pen
        {
            ImDrawList* d;
            ImVec2 origin;
            float size;
            ImU32 color;
            float Width() const { return std::fmax(1.f,size*.083f); }
            ImVec2 P(float x,float y) const { return {origin.x+x*size/24,origin.y+y*size/24}; }
            void Line(float x,float y,float u,float v) const { d->AddLine(P(x,y),P(u,v),color,Width()); }
            void Ring(float x,float y,float r) const { d->AddCircle(P(x,y),r*size/24,color,0,Width()); }
            void Box(float x,float y,float u,float v) const { d->AddRect(P(x,y),P(u,v),color,size*.06f,Width()); }
        };
        template<void (*Shape)(const Pen&)>
        void Paint(ImDrawList* d, ImVec2 p, float size, ImU32 color)
        {
            if (d && size > 0 && std::isfinite(size)) Shape({d,p,size,color});
        }
        inline void Search(const Pen& p){ p.Ring(10,10,7); p.Line(15,15,21,21); }
        inline void Check(const Pen& p){ p.Line(3,12,9,18); p.Line(9,18,21,5); }
        inline void Plus(const Pen& p){ p.Line(3,12,21,12); p.Line(12,3,12,21); }
        inline void Minus(const Pen& p){ p.Line(3,12,21,12); }
        inline void Cross(const Pen& p){ p.Line(5,5,19,19); p.Line(5,19,19,5); }
        inline void Play(const Pen& p){ p.d->AddTriangleFilled(p.P(6,3),p.P(21,12),p.P(6,21),p.color); }
        inline void Pause(const Pen& p){ p.Line(8,4,8,20); p.Line(16,4,16,20); }
        inline void Pulse(const Pen& p)
        {
            p.Line(1,12,6,12); p.Line(6,12,10,3); p.Line(10,3,14,21);
            p.Line(14,21,18,12); p.Line(18,12,23,12);
        }
        inline void Home(const Pen& p)
        {
            p.Line(2,12,12,3); p.Line(12,3,22,12); p.Line(5,10,5,21);
            p.Line(5,21,19,21); p.Line(19,21,19,10);
        }
        inline void Grid(const Pen& p)
        {
            p.Box(3,3,10,10); p.Box(14,3,21,10); p.Box(3,14,10,21); p.Box(14,14,21,21);
        }
        inline void Sliders(const Pen& p)
        {
            p.Line(2,7,6,7); p.Ring(9,7,3); p.Line(12,7,22,7);
            p.Line(2,17,12,17); p.Ring(15,17,3); p.Line(18,17,22,17);
        }
        inline void Type(const Pen& p)
        {
            p.Line(3,5,21,5); p.Line(12,5,12,20); p.Line(7,20,17,20);
            p.Line(3,5,3,9); p.Line(21,5,21,9);
        }
    }

    inline constexpr Painter Search = Detail::Paint<Detail::Search>, Check = Detail::Paint<Detail::Check>,
        Plus = Detail::Paint<Detail::Plus>, Minus = Detail::Paint<Detail::Minus>,
        Cross = Detail::Paint<Detail::Cross>, Play = Detail::Paint<Detail::Play>,
        Pause = Detail::Paint<Detail::Pause>, Pulse = Detail::Paint<Detail::Pulse>,
        Home = Detail::Paint<Detail::Home>, Grid = Detail::Paint<Detail::Grid>,
        Sliders = Detail::Paint<Detail::Sliders>, Type = Detail::Paint<Detail::Type>;

    inline void Show(Painter icon, float size = 18, ImU32 tint = IM_COL32_WHITE)
    {
        if (!icon || !(size > 0) || !std::isfinite(size)) return;
        size *= ImGui::GetStyle().FontScaleDpi;
        ImGui::Dummy({size,size});
        if (ImGui::IsItemVisible())
            icon(ImGui::GetWindowDrawList(),ImGui::GetItemRectMin(),size,ImGui::GetColorU32(tint));
    }

#if USE_NOVA_UI
    inline Nova::Icon Image(Painter painter, ImU32 tint = IM_COL32_WHITE)
    {
        Nova::Icon icon;
        icon.Paint = painter;
        icon.Tint = tint;
        return icon;
    }
#endif
}
