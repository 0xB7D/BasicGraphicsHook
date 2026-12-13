#pragma once
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <span>
#include <climits>

namespace GraphicsHooks::Colors
{
    constexpr ImU32 Rgba(int r, int g, int b, int a = 255)
    {
        return IM_COL32(std::clamp(r,0,255), std::clamp(g,0,255),
                        std::clamp(b,0,255), std::clamp(a,0,255));
    }
    constexpr ImU32 Rgb(int r, int g, int b) { return Rgba(r,g,b); }
    inline ImU32 Hsv(float h, float s, float v, float a = 1.f)
    {
        ImVec4 c(0,0,0,a);
        ImGui::ColorConvertHSVtoRGB(h - std::floor(h), std::clamp(s,0.f,1.f),
                                    std::clamp(v,0.f,1.f), c.x,c.y,c.z);
        return ImGui::ColorConvertFloat4ToU32(c);
    }
    inline constexpr ImU32 White = Rgb(255,255,255), Black = Rgb(0,0,0), Blue = Rgb(62,115,214);
}

namespace GraphicsHooks::Draw
{
    enum class Units { Pixels, Logical };
    struct TextStyle
    {
        ImVec2 Anchor{0,0}; // 0 = start, .5 = center, 1 = end
        float Size = 0;     // zero uses current ImGui font size
        float Outline = 0;
        ImVec2 Shadow{0,0};
        ImU32 EffectColor = Colors::Black;
    };

    // Non-owning, valid only during the current ImGui frame.
    class Layer
    {
        ImDrawList* list;
        float scale;
        ImVec2 Point(ImVec2 p) const { return {p.x*scale,p.y*scale}; }
        float FontSize(float size) const { return size > 0 ? size*scale : ImGui::GetFontSize(); }

    public:
        Layer(ImDrawList* target, Units units)
            : list(target), scale(units == Units::Logical ? ImGui::GetStyle().FontScaleDpi : 1.f) {}

        void Line(ImVec2 a, ImVec2 b, ImU32 color, float width = 1) const
        {
            if (width > 0) list->AddLine(Point(a),Point(b),color,width*scale);
        }
        void Polyline(std::span<const ImVec2> points, ImU32 color, float width = 1, bool closed = false) const
        {
            if (points.size()<2 || points.size()>INT_MAX || !(width>0) || !(color&IM_COL32_A_MASK)) return;
            if (scale==1.f)
            {
                list->AddPolyline(points.data(),static_cast<int>(points.size()),color,width,
                                  closed ? ImDrawFlags_Closed : 0);
                return;
            }
            for (auto p : points) list->PathLineTo(Point(p));
            list->PathStroke(color,width*scale,closed ? ImDrawFlags_Closed : 0);
        }
        void Polygon(std::span<const ImVec2> points, ImU32 color, float width = 1) const
        {
            if (points.size() >= 3) Polyline(points,color,width,true);
        }
        // Simple clockwise contours, including concave shapes. Omit repeated last point.
        void FilledPolygon(std::span<const ImVec2> points, ImU32 color) const
        {
            if (points.size()<3 || points.size()>INT_MAX || !(color&IM_COL32_A_MASK)) return;
            if (scale==1.f)
            {
                list->AddConcavePolyFilled(points.data(),static_cast<int>(points.size()),color);
                return;
            }
            for (auto p : points) list->PathLineTo(Point(p));
            list->PathFillConcave(color);
        }
        void Rect(ImVec2 a, ImVec2 b, ImU32 color, float width = 1, float radius = 0) const
        {
            if (width > 0) list->AddRect(Point(a),Point(b),color,radius*scale,width*scale);
        }
        void FilledRect(ImVec2 a, ImVec2 b, ImU32 color, float radius = 0) const
        {
            list->AddRectFilled(Point(a),Point(b),color,radius*scale);
        }
        void Gradient(ImVec2 a, ImVec2 b, ImU32 from, ImU32 to, bool vertical = false, float radius = 0) const
        {
            if (b.x<=a.x || b.y<=a.y || !((from|to)&IM_COL32_A_MASK)) return;
            if (from==to) { FilledRect(a,b,from,radius); return; }
            if (radius <= 0)
            {
                list->AddRectFilledMultiColor(Point(a),Point(b),from,vertical ? from : to,to,vertical ? to : from);
                return;
            }
            const int first = list->VtxBuffer.Size;
            FilledRect(a,b,Colors::White,radius);
            const auto lo = ImGui::ColorConvertU32ToFloat4(from), hi = ImGui::ColorConvertU32ToFloat4(to);
            const float start = (vertical ? a.y : a.x)*scale;
            const float length = (vertical ? b.y-a.y : b.x-a.x)*scale;
            for (int i=first; i<list->VtxBuffer.Size; ++i)
            {
                auto& v = list->VtxBuffer[i];
                float t = std::clamp(((vertical ? v.pos.y : v.pos.x)-start)/length,0.f,1.f);
                auto mix = [t](float x,float y){ return x+(y-x)*t; };
                float coverage = float((v.col>>IM_COL32_A_SHIFT)&255u)/255.f;
                v.col = ImGui::ColorConvertFloat4ToU32({mix(lo.x,hi.x),mix(lo.y,hi.y),
                                                      mix(lo.z,hi.z),coverage*mix(lo.w,hi.w)});
            }
        }
        void Circle(ImVec2 p, float radius, ImU32 color, float width = 1) const
        {
            if (radius > 0 && width > 0) list->AddCircle(Point(p),radius*scale,color,0,width*scale);
        }
        void FilledCircle(ImVec2 p, float radius, ImU32 color) const
        {
            if (radius > 0) list->AddCircleFilled(Point(p),radius*scale,color);
        }
        void Triangle(ImVec2 a, ImVec2 b, ImVec2 c, ImU32 color, float width = 1) const
        {
            if (width > 0) list->AddTriangle(Point(a),Point(b),Point(c),color,width*scale);
        }
        void FilledTriangle(ImVec2 a, ImVec2 b, ImVec2 c, ImU32 color) const
        {
            list->AddTriangleFilled(Point(a),Point(b),Point(c),color);
        }
        void Arc(ImVec2 center, float radius, float start, float end, ImU32 color, float width = 1) const
        {
            if (radius <= 0 || width <= 0 || start == end || !(color&IM_COL32_A_MASK)) return;
            list->PathArcTo(Point(center),radius*scale,start,end);
            list->PathStroke(color,width*scale);
        }
        void Bezier(ImVec2 a, ImVec2 b, ImVec2 c, ImVec2 d, ImU32 color, float width = 1) const
        {
            if (width > 0) list->AddBezierCubic(Point(a),Point(b),Point(c),Point(d),color,width*scale);
        }
        void Image(ImTextureRef texture, ImVec2 a, ImVec2 b, ImU32 tint = Colors::White,
                   ImVec2 uv0 = {0,0}, ImVec2 uv1 = {1,1}) const
        {
            list->AddImage(texture,Point(a),Point(b),uv0,uv1,tint);
        }
        ImVec2 MeasureText(const char* text, float size = 0) const
        {
            if (!text || !*text) return {};
            auto extent = ImGui::GetFont()->CalcTextSizeA(FontSize(size),FLT_MAX,0,text);
            return {extent.x/scale,extent.y/scale};
        }
        void Text(ImVec2 p, const char* text, ImU32 color, const TextStyle& style = {}) const
        {
            if (!text || !*text || !(color & IM_COL32_A_MASK)) return;
            if (style.Anchor.x || style.Anchor.y)
            {
                auto size = MeasureText(text,style.Size);
                p.x -= size.x*style.Anchor.x;
                p.y -= size.y*style.Anchor.y;
            }
            auto paint = [&](float dx,float dy,ImU32 col) {
                list->AddText(ImGui::GetFont(),FontSize(style.Size),Point({p.x+dx,p.y+dy}),col,text);
            };
            if (style.Shadow.x || style.Shadow.y) paint(style.Shadow.x,style.Shadow.y,style.EffectColor);
            if (style.Outline > 0)
                for (int y=-1; y<=1; ++y)
                    for (int x=-1; x<=1; ++x)
                        if (x || y) paint(x*style.Outline,y*style.Outline,style.EffectColor);
            paint(0,0,color);
        }
        template<class F> void Clip(ImVec2 a, ImVec2 b, F&& draw) const
        {
            list->PushClipRect(Point(a),Point(b),true);
            struct Restore { ImDrawList* target; ~Restore(){ target->PopClipRect(); } } restore{list};
            draw();
        }
        template<class F> void Rotate(ImVec2 pivot, float radians, F&& draw) const
        {
            const int first = list->VtxBuffer.Size;
            draw();
            if (radians==0 || first==list->VtxBuffer.Size) return;
            const auto center = Point(pivot);
            const float c = std::cos(radians), s = std::sin(radians);
            for (int i=first; i<list->VtxBuffer.Size; ++i)
            {
                auto& p = list->VtxBuffer[i].pos;
                const float x = p.x-center.x, y = p.y-center.y;
                p = {center.x+x*c-y*s,center.y+x*s+y*c};
            }
        }
    };

    inline Layer Background(Units units = Units::Pixels) { return {ImGui::GetBackgroundDrawList(),units}; }
    inline Layer Foreground(Units units = Units::Pixels) { return {ImGui::GetForegroundDrawList(),units}; }
}
