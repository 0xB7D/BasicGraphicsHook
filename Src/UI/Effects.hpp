#pragma once
#include "../GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::Effects
{
    namespace Detail
    {
        inline bool Point(ImVec2 p) { return std::isfinite(p.x) && std::isfinite(p.y); }
        inline bool Positive(float v) { return std::isfinite(v) && v>0; }
        inline ImU32 Fade(ImU32 c,float amount)
        {
            const unsigned alpha=(c>>IM_COL32_A_SHIFT)&255u;
            const auto scaled=static_cast<ImU32>(alpha*std::clamp(amount,0.f,1.f)+.5f);
            return (c & ~IM_COL32_A_MASK) | (scaled<<IM_COL32_A_SHIFT);
        }
    }

    // Frame-local wrapper. Each method submits only the requested effect.
    class Canvas
    {
        ImDrawList* target;
        float scale;
        ImVec2 P(ImVec2 p) const { return {p.x*scale,p.y*scale}; }
        static constexpr double tau=6.283185307179586;

    public:
        explicit Canvas(ImDrawList* list,Draw::Units units=Draw::Units::Pixels)
            : target(list),scale(units==Draw::Units::Logical ? ImGui::GetStyle().FontScaleDpi : 1.f) {}

        // Linear interpolation from the center to the circumference.
        void RadialGradient(ImVec2 center,float radius,ImU32 inner,ImU32 outer,int segments=64) const
        {
            center=P(center);
            radius*=scale;
            if (!target || !Detail::Point(center) || !Detail::Positive(radius) ||
                !((inner|outer)&IM_COL32_A_MASK)) return;
            const auto lo=target->GetClipRectMin(), hi=target->GetClipRectMax();
            if (center.x+radius<lo.x || center.y+radius<lo.y ||
                center.x-radius>hi.x || center.y-radius>hi.y) return;
            segments=std::clamp(segments,8,256);
            const auto uv=ImGui::GetFontTexUvWhitePixel();
            target->PrimReserve(segments*3,segments+1);
            const auto base=target->_VtxCurrentIdx;
            target->PrimWriteVtx(center,uv,inner);
            // Rotate the unit direction incrementally. Keep the accumulator in
            // double precision to avoid visible drift even at 256 segments.
            const double step=tau/segments;
            const double cosine=std::cos(step), sine=std::sin(step);
            double x=1.0, y=0.0;
            for (int i=0;i<segments;++i)
            {
                target->PrimWriteVtx({center.x+radius*float(x),center.y+radius*float(y)},uv,outer);
                const double nextX=x*cosine-y*sine;
                y=x*sine+y*cosine;
                x=nextX;
                target->PrimWriteIdx(static_cast<ImDrawIdx>(base));
                target->PrimWriteIdx(static_cast<ImDrawIdx>(base+1+i));
                target->PrimWriteIdx(static_cast<ImDrawIdx>(base+1+(i+1)%segments));
            }
        }

        // Halo only. The caller chooses whether to add a solid core.
        void Glow(ImVec2 center,float radius,ImU32 color) const
        {
            RadialGradient(center,radius,color,Detail::Fade(color,0));
        }

        void GlowLine(ImVec2 a,ImVec2 b,ImU32 color,float spread,float width=1.f,int layers=8) const
        {
            if (!target || !Detail::Point(a) || !Detail::Point(b) || !Detail::Positive(spread) ||
                !Detail::Positive(width) || !(color&IM_COL32_A_MASK)) return;
            layers=std::clamp(layers,1,24);
            const auto first=P(a), last=P(b);
            for (int i=layers;i>0;--i)
            {
                float t=float(i)/layers;
                target->AddLine(first,last,Detail::Fade(color,(2.f-1.8f*t)/layers),
                                (width+2*spread*t)*scale);
            }
        }

        void SoftShadow(ImVec2 a,ImVec2 b,ImU32 color,float blur,ImVec2 offset={0,4},
                        float rounding=0,int layers=12) const
        {
            if (!target || !Detail::Point(a) || !Detail::Point(b) || !Detail::Point(offset) ||
                b.x<=a.x || b.y<=a.y || !Detail::Positive(blur) ||
                !std::isfinite(rounding) || !(color&IM_COL32_A_MASK)) return;
            layers=std::clamp(layers,1,32);
            const float alpha=float((color>>IM_COL32_A_SHIFT)&255u)/255.f;
            float previous=0;
            for (int i=layers-1;i>=0;--i)
            {
                const float t=float(i)/layers, pad=t*blur;
                const float coverage=alpha*(1.f-t)*(1.f-t)*(1.f+2.f*t);
                const float opacity=(coverage-previous)/(1.f-previous);
                previous=coverage;
                const auto tint=Detail::Fade(color | IM_COL32_A_MASK,opacity);
                target->AddRectFilled(P({a.x+offset.x-pad,a.y+offset.y-pad}),
                    P({b.x+offset.x+pad,b.y+offset.y+pad}),tint,
                    ((std::max)(0.f,rounding)+pad)*scale);
            }
        }

        void DashedLine(ImVec2 a,ImVec2 b,ImU32 color,float dash=8,float gap=5,
                        float width=1,float offset=0) const
        {
            if (!target || !Detail::Point(a) || !Detail::Point(b) || !Detail::Positive(dash) ||
                !Detail::Positive(gap) || !Detail::Positive(width) || !std::isfinite(offset) ||
                !(color&IM_COL32_A_MASK)) return;
            const double dx=double(b.x)-a.x, dy=double(b.y)-a.y;
            const double length=std::hypot(dx,dy);
            if (!(length>0)) return;
            // Keep pathological input from producing unbounded geometry.
            const double factor=(std::max)(1.0,length/(2047.0*(double(dash)+gap)));
            const double period=(double(dash)+gap)*factor;
            double first=std::fmod(double(offset),period);
            if (first>0) first-=period;
            auto at=[&](double s) {
                return P({float(a.x+dx*(s/length)),float(a.y+dy*(s/length))});
            };
            for (int i=0;i<2048;++i)
            {
                const double start=first+i*period;
                if (start>=length) break;
                const double end=(std::min)(length,start+dash*factor);
                if (end>0) target->AddLine(at((std::max)(0.0,start)),at(end),color,width*scale);
            }
        }

        // Supply normalized progress from a timeline or any explicit clock.
        void PulseRing(ImVec2 center,float radius,ImU32 color,float phase,float width=2) const
        {
            if (!target || !Detail::Point(center) || !Detail::Positive(radius) ||
                !Detail::Positive(width) || !std::isfinite(phase)) return;
            const float t=UIAnimationsEnabled() ? std::clamp(phase,0.f,1.f) : .5f;
            target->AddCircle(P(center),radius*scale*(.25f+.75f*t),
                              Detail::Fade(color,1.f-t*t),0,width*scale);
        }

        void MarchingLine(ImVec2 a,ImVec2 b,ImU32 color,float phase,
                          float dash=8,float gap=5,float width=1) const
        {
            if (!std::isfinite(phase)) return;
            const float offset=UIAnimationsEnabled() ? (phase-std::floor(phase))*(dash+gap) : 0.f;
            DashedLine(a,b,color,dash,gap,width,offset);
        }
    };

    inline Canvas Background(Draw::Units units=Draw::Units::Pixels)
    {
        return Canvas(ImGui::GetBackgroundDrawList(),units);
    }
    inline Canvas Foreground(Draw::Units units=Draw::Units::Pixels)
    {
        return Canvas(ImGui::GetForegroundDrawList(),units);
    }
}
#endif
