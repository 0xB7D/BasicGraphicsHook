#pragma once
#include <imgui.h>
#include <cmath>
#include <nova/nova.hpp>


namespace Nova::Icons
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
        inline void Settings(const Pen& p)
        {
            p.Ring(12,12,8);p.Ring(12,12,3);
            for(int i=0;i<8;++i)
            {
                const float a=i*3.14159265f/4.f,c=std::cos(a),s=std::sin(a);
                p.Line(12+8*c,12+8*s,12+11*c,12+11*s);
            }
        }
        inline void Folder(const Pen& p)
        {
            p.Line(2,7,9,7);p.Line(9,7,12,10);p.Line(12,10,22,10);
            p.Line(2,7,2,20);p.Line(2,20,22,20);p.Line(22,20,22,10);
        }
        inline void Save(const Pen& p)
        {
            p.Line(3,3,18,3);p.Line(18,3,21,6);p.Line(21,6,21,21);
            p.Line(21,21,3,21);p.Line(3,21,3,3);
            p.Box(7,3,16,10);p.Box(7,14,17,21);
        }
        inline void Trash(const Pen& p)
        {
            p.Line(3,6,21,6);p.Line(8,3,16,3);p.Line(8,3,8,6);p.Line(16,3,16,6);
            p.Line(5,6,7,21);p.Line(7,21,17,21);p.Line(17,21,19,6);
            p.Line(10,9,10,18);p.Line(14,9,14,18);
        }
        inline void ArrowRight(const Pen& p){p.Line(3,12,20,12);p.Line(14,6,20,12);p.Line(20,12,14,18);}
        inline void ArrowLeft(const Pen& p){p.Line(21,12,4,12);p.Line(10,6,4,12);p.Line(4,12,10,18);}
        inline void Download(const Pen& p)
        {p.Line(12,2,12,16);p.Line(6,10,12,16);p.Line(12,16,18,10);p.Line(3,17,3,21);p.Line(3,21,21,21);p.Line(21,21,21,17);}
        inline void Volume(const Pen& p)
        {
            p.Line(2,9,7,9);p.Line(7,9,12,4);p.Line(12,4,12,20);p.Line(12,20,7,15);p.Line(7,15,2,15);p.Line(2,15,2,9);
            p.Line(15,8,18,12);p.Line(18,12,15,16);p.Line(18,5,22,12);p.Line(22,12,18,19);
        }
        inline void VolumeOff(const Pen& p)
        {
            p.Line(2,9,7,9);p.Line(7,9,12,4);p.Line(12,4,12,20);p.Line(12,20,7,15);p.Line(7,15,2,15);p.Line(2,15,2,9);
            p.Line(16,9,22,15);p.Line(16,15,22,9);
        }
        inline void Moon(const Pen& p)
        {
            auto* d=p.d;d->PathLineTo(p.P(13,2));
            d->PathBezierCubicCurveTo(p.P(1,3),p.P(0,20),p.P(12,22));
            d->PathBezierCubicCurveTo(p.P(17,23),p.P(21,19),p.P(22,14));
            d->PathBezierCubicCurveTo(p.P(12,18),p.P(6,9),p.P(13,2));
            d->PathStroke(p.color,0,p.Width());
        }
        inline void Sun(const Pen& p)
        {
            p.Ring(12,12,5);
            for(int i=0;i<8;++i){const float a=i*3.14159265f/4.f,c=std::cos(a),s=std::sin(a);p.Line(12+8*c,12+8*s,12+11*c,12+11*s);}
        }
        inline void Eye(const Pen& p)
        {
            const ImVec2 shape[]={p.P(2,12),p.P(6,7),p.P(12,5),p.P(18,7),p.P(22,12),p.P(18,17),p.P(12,19),p.P(6,17)};
            p.d->AddPolyline(shape,8,p.color,ImDrawFlags_Closed,p.Width());p.Ring(12,12,3);
        }
        inline void Lock(const Pen& p)
        {p.Box(5,10,19,22);p.Line(8,10,8,6);p.Line(8,6,12,2);p.Line(12,2,16,6);p.Line(16,6,16,10);p.Line(12,14,12,18);}
        inline void Picture(const Pen& p)
        {p.Box(2,3,22,21);p.Ring(8,8,2);p.Line(3,19,10,12);p.Line(10,12,14,16);p.Line(14,16,18,12);p.Line(18,12,22,17);}
        inline void Heart(const Pen& p)
        {
            auto* d=p.d;d->PathLineTo(p.P(12,21));d->PathBezierCubicCurveTo(p.P(4,15),p.P(1,11),p.P(3,6));
            d->PathBezierCubicCurveTo(p.P(5,2),p.P(10,3),p.P(12,7));d->PathBezierCubicCurveTo(p.P(14,3),p.P(19,2),p.P(21,6));
            d->PathBezierCubicCurveTo(p.P(23,11),p.P(20,15),p.P(12,21));d->PathStroke(p.color,0,p.Width());
        }
        inline void Star(const Pen& p)
        {
            ImVec2 points[10];for(int i=0;i<10;++i){const float a=-1.57079633f+i*.62831853f,r=i%2?4.7f:10.5f;points[i]=p.P(12+std::cos(a)*r,12+std::sin(a)*r);}
            p.d->AddPolyline(points,10,p.color,ImDrawFlags_Closed,p.Width());
        }
        inline void Refresh(const Pen& p)
        {p.d->PathArcTo(p.P(12,12),p.size*8/24,-.65f,4.7f,22);p.d->PathStroke(p.color,0,p.Width());p.Line(12,4,19,4);p.Line(19,4,19,10);}
        inline void Info(const Pen& p){p.Ring(12,12,10);p.Line(12,11,12,18);p.d->AddCircleFilled(p.P(12,7),p.Width(),p.color);}
        inline void Bell(const Pen& p){p.Line(4,17,20,17);p.Line(4,17,7,13);p.Line(7,13,7,7);p.Line(7,7,12,3);p.Line(12,3,17,7);p.Line(17,7,17,13);p.Line(17,13,20,17);p.Line(10,21,14,21);}
        inline void Bolt(const Pen& p){p.Line(13,2,4,14);p.Line(4,14,11,14);p.Line(11,14,10,22);p.Line(10,22,20,10);p.Line(20,10,13,10);p.Line(13,10,13,2);}
    }

    inline constexpr Painter Search = Detail::Paint<Detail::Search>, Check = Detail::Paint<Detail::Check>,
        Plus = Detail::Paint<Detail::Plus>, Minus = Detail::Paint<Detail::Minus>,
        Cross = Detail::Paint<Detail::Cross>, Play = Detail::Paint<Detail::Play>,
        Pause = Detail::Paint<Detail::Pause>, Pulse = Detail::Paint<Detail::Pulse>,
        Home = Detail::Paint<Detail::Home>, Grid = Detail::Paint<Detail::Grid>,
        Sliders = Detail::Paint<Detail::Sliders>, Type = Detail::Paint<Detail::Type>,
        Settings = Detail::Paint<Detail::Settings>, Folder = Detail::Paint<Detail::Folder>,
        Save = Detail::Paint<Detail::Save>, Trash = Detail::Paint<Detail::Trash>,
        ArrowRight = Detail::Paint<Detail::ArrowRight>, ArrowLeft = Detail::Paint<Detail::ArrowLeft>,
        Download = Detail::Paint<Detail::Download>, Volume = Detail::Paint<Detail::Volume>,
        VolumeOff = Detail::Paint<Detail::VolumeOff>, Moon = Detail::Paint<Detail::Moon>,
        Sun = Detail::Paint<Detail::Sun>, Eye = Detail::Paint<Detail::Eye>, Lock = Detail::Paint<Detail::Lock>,
        Picture = Detail::Paint<Detail::Picture>, Heart = Detail::Paint<Detail::Heart>,
        Star = Detail::Paint<Detail::Star>, Refresh = Detail::Paint<Detail::Refresh>,
        Info = Detail::Paint<Detail::Info>, Bell = Detail::Paint<Detail::Bell>, Bolt = Detail::Paint<Detail::Bolt>;

    inline void Show(Painter icon, float size = 18, ImU32 tint = IM_COL32_WHITE)
    {
        if (!icon || !(size > 0) || !std::isfinite(size)) return;
        size *= ImGui::GetStyle().FontScaleDpi;
        ImGui::Dummy({size,size});
        if (ImGui::IsItemVisible())
            icon(ImGui::GetWindowDrawList(),ImGui::GetItemRectMin(),size,ImGui::GetColorU32(tint));
    }

    inline Nova::Icon Image(Painter painter, ImU32 tint = IM_COL32_WHITE)
    {
        Nova::Icon icon;
        icon.Paint = painter;
        icon.Tint = tint;
        return icon;
    }

}
