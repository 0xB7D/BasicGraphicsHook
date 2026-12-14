#include "detail.hpp"

namespace Nova
{
    const Theme& DefaultTheme()
    {
        static const Theme theme;
        return theme;
    }

    Theme EclipseOrbitTheme()
    {
        Theme t;
        t.Visual=VisualStyle::EclipseOrbit;
        t.Rounding=22; t.BorderSize=1; t.ScrollbarWidth=8;
        t.Window={.045f,.036f,.068f,1};
        t.TitleBar={.085f,.071f,.124f,1};
        t.Surface={.115f,.095f,.166f,1};
        t.Hover={.167f,.137f,.238f,1};
        t.Pressed={.085f,.068f,.128f,1};
        t.Border={.225f,.185f,.31f,1};
        t.Text={.945f,.925f,.98f,1};
        t.Muted={.66f,.62f,.75f,1};
        t.Accent={.62f,.47f,.96f,1};
        t.Handle={.965f,.935f,1.f,1};
        t.TabSelected={.24f,.18f,.39f,1};
        t.ItemSpacing={12,12};
        t.FramePadding={15,9};
        t.Animations.ButtonHover=.16f;
        t.Animations.DockSelection=.26f;
        t.Animations.Toggle=.21f;
        return t;
    }

    Theme NebulaTheme()
    {
        Theme t=EclipseOrbitTheme();
        t.Visual=VisualStyle::Nebula;
        t.Rounding=20; t.BorderSize=0; t.ScrollbarWidth=7;
        t.Window={.041f,.045f,.055f,1};
        t.TitleBar={.085f,.090f,.108f,1};
        t.Surface={.118f,.125f,.148f,1};
        t.Hover={.17f,.179f,.205f,1};
        t.Pressed={.081f,.087f,.105f,1};
        t.Border={.185f,.192f,.226f,1};
        t.Text={.94f,.95f,.97f,1};
        t.Muted={.59f,.61f,.66f,1};
        t.Accent={.69f,.59f,.98f,1};
        t.Handle={.91f,.92f,.96f,1};
        t.TabSelected={.20f,.21f,.25f,1};
        t.ItemSpacing={14,13};
        t.FramePadding={16,9};
        t.Animations.DockSelection=.28f;
        return t;
    }

    Theme VanguardTheme()
    {
        Theme t=NebulaTheme();
        t.Visual=VisualStyle::Vanguard;
        t.Rounding=5; t.BorderSize=1; t.ScrollbarWidth=7;
        t.Window={.039f,.051f,.071f,1};
        t.TitleBar={.066f,.086f,.112f,1};
        t.Surface={.093f,.118f,.148f,1};
        t.Hover={.125f,.177f,.215f,1};
        t.Pressed={.052f,.079f,.103f,1};
        t.Border={.17f,.23f,.29f,1};
        t.Text={.89f,.93f,.97f,1};
        t.Muted={.52f,.61f,.69f,1};
        t.Accent={.20f,.88f,.95f,1};
        t.Handle={.84f,.97f,.99f,1};
        t.TabSelected={.082f,.22f,.265f,1};
        t.ItemSpacing={12,12}; t.FramePadding={14,8};
        t.Animations.ButtonHover=.11f;
        t.Animations.DockSelection=.18f;
        t.Animations.Toggle=.16f;
        return t;
    }

    Theme MonoTheme()
    {
        Theme t;
        t.Visual=VisualStyle::Mono;
        t.Rounding=4; t.BorderSize=0; t.ScrollbarWidth=5;
        t.Window={.055f,.055f,.055f,1};
        t.TitleBar=t.Window;
        t.Surface={.095f,.095f,.095f,1};
        t.Hover={.145f,.145f,.145f,1};
        t.Pressed={.078f,.078f,.078f,1};
        t.Border={.225f,.225f,.225f,1};
        t.Text={.92f,.92f,.92f,1};
        t.Muted={.61f,.61f,.61f,1};
        t.Accent={.89f,.89f,.89f,1};
        t.Handle={.97f,.97f,.97f,1};
        t.TabSelected={.125f,.125f,.125f,1};
        t.ItemSpacing={18,14}; t.FramePadding={12,8};
        t.Animations.ButtonHover=.12f;
        t.Animations.DockSelection=.20f;
        t.Animations.Toggle=.16f;
        return t;
    }

    Theme EmberTheme()
    {
        Theme t;
        t.Visual=VisualStyle::Ember;
        t.Rounding=4; t.BorderSize=1; t.ScrollbarWidth=6;
        t.Window={.090f,.116f,.156f,1};
        t.TitleBar={.067f,.085f,.115f,1};
        t.Surface={.057f,.075f,.103f,1};
        t.Hover={.125f,.157f,.205f,1};
        t.Pressed={.047f,.060f,.084f,1};
        t.Border={.145f,.185f,.238f,1};
        t.Text={.92f,.94f,.97f,1};
        t.Muted={.59f,.65f,.73f,1};
        t.Accent={.99f,.37f,.37f,1};
        t.Handle={.95f,.95f,.97f,1};
        t.TabSelected={.24f,.13f,.16f,1};
        t.ItemSpacing={10,8}; t.FramePadding={10,5}; t.InnerSpacing={7,5};
        t.Animations.ButtonHover=.10f;
        t.Animations.DockSelection=.16f;
        t.Animations.Toggle=.14f;
        return t;
    }

    Theme SlateTheme()
    {
        Theme t;
        t.Visual=VisualStyle::Slate;
        t.Rounding=6; t.BorderSize=0; t.ScrollbarWidth=7;
        t.Window={.085f,.091f,.104f,1};
        t.TitleBar={.067f,.073f,.085f,1};
        t.Surface={.120f,.132f,.149f,1};
        t.Hover={.158f,.177f,.199f,1};
        t.Pressed={.078f,.09f,.105f,1};
        t.Border={.185f,.204f,.225f,1};
        t.Text={.90f,.92f,.94f,1};
        t.Muted={.59f,.64f,.69f,1};
        t.Accent={.30f,.66f,.84f,1};
        t.Handle={.84f,.92f,.97f,1};
        t.TabSelected={.125f,.177f,.213f,1};
        t.ItemSpacing={12,10}; t.FramePadding={12,7};
        t.Animations.ButtonHover=.13f;
        t.Animations.DockSelection=.19f;
        t.Animations.Toggle=.17f;
        return t;
    }

    Theme ThemeForStyle(VisualStyle style)
    {
        switch(style)
        {
            case VisualStyle::EclipseOrbit: return EclipseOrbitTheme();
            case VisualStyle::Nebula: return NebulaTheme();
            case VisualStyle::Vanguard: return VanguardTheme();
            case VisualStyle::Mono: return MonoTheme();
            case VisualStyle::Ember: return EmberTheme();
            case VisualStyle::Slate: return SlateTheme();
            default: return DefaultTheme();
        }
    }

    void DrawAtmosphere(const Theme& t)
    {
        if(t.Visual==VisualStyle::Classic || Detail::Mono(t) || Detail::Slate(t) || ImGui::GetCurrentWindow()->SkipItems) return;
        auto* d=ImGui::GetWindowDrawList();
        const auto p=ImGui::GetWindowPos(), size=ImGui::GetWindowSize();
        const float radius=ImMax(size.x,size.y)*.69f;
        const auto uv=ImGui::GetFontTexUvWhitePixel();
        auto glow=[&](ImVec2 center,float r,ImVec4 col)
        {
            constexpr int segments=64;
            const auto inner=Detail::Color(col);
            col.w=0;
            const auto outer=Detail::Color(col);
            d->PrimReserve(segments*3,segments+1);
            const auto base=d->_VtxCurrentIdx;
            d->PrimWriteVtx(center,uv,inner);
            for (int i=0;i<segments;++i)
            {
                const float a=6.283185307f*i/segments;
                d->PrimWriteVtx(center+ImVec2(std::cos(a)*r,std::sin(a)*r),uv,outer);
            }
            for (int i=0;i<segments;++i)
            {
                d->PrimWriteIdx(static_cast<ImDrawIdx>(base));
                d->PrimWriteIdx(static_cast<ImDrawIdx>(base+1+i));
                d->PrimWriteIdx(static_cast<ImDrawIdx>(base+1+(i+1)%segments));
            }
        };
        auto light=t.Accent;
        if(t.Visual==VisualStyle::Ember)
        {
            // A subtle steel-blue wash and a warm edge reflection, not a bright neon field.
            glow(p+ImVec2(size.x*.89f,size.y*.82f),radius*1.1f,ImVec4(.28f,.36f,.51f,.12f));
            light.w=.048f;
            glow(p+ImVec2(size.x*.02f,size.y*.02f),radius*.60f,light);
        }
        else if(t.Visual==VisualStyle::Vanguard)
        {
            // Cool edge lighting, fading into a mostly neutral dark workspace.
            light.w=.085f;
            glow(p+ImVec2(size.x*.94f,size.y*.04f),radius,light);
            auto blue=ImVec4(.13f,.26f,.49f,.11f);
            glow(p+ImVec2(size.x*.05f,size.y*.86f),radius*.9f,blue);
            // Restrained technical grid, most visible near the lower-right edge.
            const float step=Detail::Px(36,t);
            auto grid=t.Accent;
            const float top=p.y+size.y*.35f, bottom=p.y+size.y;
            for(float x=p.x+step;x<p.x+size.x;x+=step)
            {
                grid.w=.032f;
                const int start=d->VtxBuffer.Size;
                d->AddLine({x,top},{x,bottom},Detail::Color(grid));
                for(int i=start;i<d->VtxBuffer.Size;++i)
                {
                    auto& v=d->VtxBuffer[i];
                    const float fade=ImSaturate((v.pos.y-top)/ImMax(1.f,bottom-top));
                    const auto alpha=static_cast<ImU32>((v.col>>IM_COL32_A_SHIFT)*fade);
                    v.col=(v.col&~IM_COL32_A_MASK)|(alpha<<IM_COL32_A_SHIFT);
                }
            }
            for(float y=p.y+std::ceil(size.y*.35f/step)*step;y<bottom;y+=step)
            {
                grid.w=.032f*ImSaturate((y-top)/ImMax(1.f,bottom-top));
                d->AddLine({p.x,y},{p.x+size.x,y},Detail::Color(grid));
            }
        }
        else if(t.Visual==VisualStyle::Nebula)
        {
            // Light pools at the upper edge and fades into near-black graphite.
            light.w=.095f;
            glow(p+ImVec2(size.x*.74f,-size.y*.035f),radius*.92f,light);
            auto indigo=ImVec4(.40f,.48f,.78f,.07f);
            glow(p+ImVec2(size.x*.10f,size.y*.16f),radius*.66f,indigo);
            light.w=.038f;
            glow(p+ImVec2(size.x*.94f,size.y*.98f),radius*.74f,light);
        }
        else
        {
            light.w=.17f;
            glow(p+ImVec2(size.x*.77f,size.y*.04f),radius,light);
            light.w=.075f;
            glow(p+ImVec2(size.x*.08f,size.y*.88f),radius*.82f,light);
        }
    }

    void ApplyTheme(const Theme& t)
    {
        ImGuiStyle& s = ImGui::GetStyle();
        s = ImGuiStyle();
        ImGui::StyleColorsDark();
        s.WindowRounding = s.ChildRounding = s.FrameRounding = s.PopupRounding = s.TabRounding = t.Rounding;
        s.WindowBorderSize = s.ChildBorderSize = s.FrameBorderSize = s.PopupBorderSize = t.BorderSize;
        s.WindowPadding = t.WindowPadding;
        s.FramePadding = t.FramePadding;
        s.ItemSpacing = t.ItemSpacing;
        s.ItemInnerSpacing = t.InnerSpacing;
        s.ScrollbarSize = ImMax(4.f,t.ScrollbarWidth);
        s.ScrollbarRounding = (Detail::Vanguard(t)||Detail::Mono(t)||Detail::Ember(t)||Detail::Slate(t))?2:8;
        s.GrabRounding = (Detail::Vanguard(t)||Detail::Mono(t)||Detail::Ember(t)||Detail::Slate(t))?2:8;
        s.GrabMinSize = 14;
        s.DisabledAlpha = 0.48f;
        s.Colors[ImGuiCol_Text] = t.Text;
        s.Colors[ImGuiCol_TextDisabled] = t.Muted;
        s.Colors[ImGuiCol_WindowBg] = t.Window;
        s.Colors[ImGuiCol_ChildBg] = t.Visual!=VisualStyle::Classic ? ImVec4(0,0,0,0) : t.Window;
        s.Colors[ImGuiCol_PopupBg] = t.TitleBar;
        s.Colors[ImGuiCol_Border] = t.Border;
        s.Colors[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
        s.Colors[ImGuiCol_FrameBg] = t.Surface;
        s.Colors[ImGuiCol_FrameBgHovered] = t.Hover;
        s.Colors[ImGuiCol_FrameBgActive] = t.Pressed;
        s.Colors[ImGuiCol_Button] = t.Surface;
        s.Colors[ImGuiCol_ButtonHovered] = t.Hover;
        s.Colors[ImGuiCol_ButtonActive] = t.Pressed;
        s.Colors[ImGuiCol_Header] = t.TabSelected;
        s.Colors[ImGuiCol_HeaderHovered] = t.Hover;
        s.Colors[ImGuiCol_HeaderActive] = t.Pressed;
        s.Colors[ImGuiCol_CheckMark] = t.Accent;
        s.Colors[ImGuiCol_SliderGrab] = t.Handle;
        s.Colors[ImGuiCol_SliderGrabActive] = t.Handle;
        s.Colors[ImGuiCol_Separator] = t.Border;
        s.Colors[ImGuiCol_NavCursor] = t.Accent;
        s.Colors[ImGuiCol_TextSelectedBg] = ImVec4(t.Accent.x, t.Accent.y, t.Accent.z, 0.5f);
        s.Colors[ImGuiCol_TitleBg] = s.Colors[ImGuiCol_TitleBgActive] = t.TitleBar;
        s.Colors[ImGuiCol_Tab] = t.Surface;
        s.Colors[ImGuiCol_TabHovered] = t.Hover;
        s.Colors[ImGuiCol_TabSelected] = t.TabSelected;
        s.ScaleAllSizes(ImMax(0.1f, t.Scale));
        s.FontScaleDpi = ImMax(0.1f, t.Scale);
    }
}
