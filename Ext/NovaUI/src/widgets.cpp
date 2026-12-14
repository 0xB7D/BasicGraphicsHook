#include "detail.hpp"

namespace Nova
{
    using namespace Detail;

    static bool DrawButton(ImGuiID id, const ImRect& r, const char* text, const Icon& icon,
                           bool accent, bool selected, const Theme& t, bool border = true,
                           bool leftAlign = false, bool slidingSelection = false,
                           IconPosition position = IconPosition::Left, float logicalIconSize=16,
                           float logicalGap=7, float logicalPadding=12, bool fullImage=false)
    {
        if (!ImGui::ItemAdd(r, id))
            return false;
        bool hover = false, held = false;
        const bool pressed = ImGui::ButtonBehavior(r, id, &hover, &held);
        const auto base = accent ? (Nebula(t)?t.Handle:t.Accent) : selected ? t.TabSelected : t.Surface;
        const float hoverAmount = Animate(id,"hover",hover?1.0f:0.0f,t,t.Animations.ButtonHover);
        const float pressAmount = Animate(id,"press",(held && hover)?1.0f:0.0f,t,t.Animations.ButtonPress);
        const auto hoverTarget = accent ? Mix(t.Accent,t.Handle,.18f) : t.Hover;
        ImVec4 fill = Mix(Mix(base,hoverTarget,hoverAmount),Mix(base,t.Pressed,.45f),pressAmount);
        auto* d = ImGui::GetWindowDrawList();
        if (Slate(t) && !border)
        {
            if(hoverAmount>.001f)
            {
                auto overlay=t.Hover; overlay.w*=hoverAmount*.45f;
                Frame(d,r,overlay,t.Border,ControlRadius(t,r),0);
            }
            if(selected && !slidingSelection)
                Frame(d,r,t.TabSelected,t.Border,ControlRadius(t,r),0);
        }
        else if (Mono(t) && !border)
        {
            // In Mono the moving line, not a filled capsule, conveys selection.
            if (hoverAmount>.001f)
                Frame(d,r,Mix(t.Window,t.Hover,hoverAmount*.75f),t.Border,ControlRadius(t,r),0);
            if(selected && !slidingSelection)
                d->AddRectFilled({r.Min.x+Px(4,t),r.Max.y-Px(2,t)},{r.Max.x-Px(4,t),r.Max.y},Color(t.Accent));
        }
        else if (Mono(t))
        {
            if(accent) Frame(d,r,fill,t.Border,ControlRadius(t,r),0);
            else if(hoverAmount>.001f || selected)
                Frame(d,r,Mix(t.Window,t.Hover,hoverAmount),t.Border,ControlRadius(t,r),0);
            else
                d->AddLine({r.Min.x+Px(8,t),r.Max.y-Px(2,t)},{r.Max.x-Px(8,t),r.Max.y-Px(2,t)},Color(t.Border));
        }
        else if (slidingSelection)
        {
            // The dock owns the moving selected background; only draw transient overlays here.
            fill=Mix(t.Hover,t.Pressed,pressAmount);
            fill.w*=ImClamp(hoverAmount*.42f+pressAmount*.36f,0.0f,1.0f);
            if (fill.w>0.0f)
                Frame(d,r,fill,t.Border,Orbit(t)?ControlRadius(t,r):Px(t.Rounding,t),0);
        }
        else if ((Nebula(t) || Vanguard(t) || Ember(t)) && !border && !selected)
        {
            if(hoverAmount>.001f)
            {
                fill=t.Hover; fill.w*=hoverAmount*.85f;
                Frame(d,r,fill,t.Border,ControlRadius(t,r),0);
            }
        }
        else if (Orbit(t))
            FloatingFrame(d,r,fill,t,Pill(r),accent?.8f: selected?.75f:hoverAmount*.55f);
        else
            Frame(d,r,fill,accent?Mix(t.Accent,t.Handle,.12f):t.Border,
                  Px(t.Rounding,t),border?Px(t.BorderSize,t):0);
        ImGui::RenderNavCursor(r, id);
        const float textWidth=text?ImGui::CalcTextSize(text,nullptr,true).x:0;
        float padding=ImMin(Px(border?ImMax(0.f,logicalPadding):(leftAlign?10.f:4.f),t),r.GetWidth()*.48f);
        if(!fullImage)
        {
            const float wanted=textWidth+(icon?Px(ImMax(0.f,logicalIconSize)+(textWidth>0?ImMax(0.f,logicalGap):0),t):0);
            padding=ImMin(padding,ImMax(ImMin(Px(4,t),r.GetWidth()*.25f),(r.GetWidth()-wanted)*.5f));
        }
        const float available=ImMax(0.f,r.GetWidth()-2*padding);
        const float imageSize=icon?ImMax(0.f,ImMin(Px(ImMax(0.f,logicalIconSize),t),ImMin(r.GetHeight()-Px(6,t),available))):0;
        const float gap=textWidth>0&&imageSize>0?ImMin(Px(ImMax(0.f,logicalGap),t),ImMax(0.f,available-imageSize)):0;
        const float shownText=ImMin(textWidth,ImMax(0.f,available-imageSize-gap));
        const float total=shownText+imageSize+gap;
        const float x=leftAlign?r.Min.x+ImMin(Px(10,t),padding):r.GetCenter().x-total*.5f;
        const float labelAlpha=border?1.f:Animate(id,"tab-label",(selected||hover)?1.f:0.f,t,t.Animations.ButtonHover);
        const ImVec4 labelColor=Orbit(t)&&accent&&((.2126f*fill.x+.7152f*fill.y+.0722f*fill.z)>.53f ||
            (Ember(t)&&(.2126f*fill.x+.7152f*fill.y+.0722f*fill.z)>.40f))
            ?Mix(t.Window,t.Pressed,.4f):(Slate(t)&&!border&&selected)?t.Accent:Mix(t.Muted,t.Text,labelAlpha);
        d->PushClipRect(r.Min,r.Max,true);
        Icon tinted=icon;
        if(Slate(t)&&!border&&selected&&tinted.Paint) tinted.Tint=ImGui::ColorConvertFloat4ToU32(t.Accent);
        if(fullImage)
        {
            const float py=ImMin(Px(ImMax(0.f,logicalPadding),t),r.GetHeight()*.48f);
            DrawImageInRect(d,tinted,{r.Min+ImVec2(padding,py),r.Max-ImVec2(padding,py)});
        }
        else
        {
            const float imageX=position==IconPosition::Left?x:x+shownText+gap;
            const float textX=position==IconPosition::Left?x+imageSize+gap:x;
            if(imageSize>0) DrawIcon(d,tinted,{imageX,r.GetCenter().y-imageSize*.5f},imageSize);
            Label(d,{{textX,r.Min.y},{textX+shownText,r.Max.y}},text,labelColor,{0,.5f});
        }
        d->PopClipRect();
        return pressed;
    }

    bool Button(const char* label, const ButtonOptions& o, const Theme& t)
    {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems || !label || !std::isfinite(o.Size.x) || !std::isfinite(o.Size.y) ||
            !std::isfinite(o.ImageSize)||!std::isfinite(o.ImageSpacing)||!std::isfinite(o.HorizontalPadding)) return false;
        ImGui::BeginDisabled(!o.Enabled);
        ImVec2 text = ImGui::CalcTextSize(label, nullptr, true);
        const float iconSize=o.Image?ImMax(0.f,o.ImageSize):0;
        const float gap=iconSize>0&&text.x>0?ImMax(0.f,o.ImageSpacing):0;
        ImVec2 size = ImGui::CalcItemSize(Px(o.Size,t), ImMax(Px(1,t),text.x+Px(2*ImMax(0.f,o.HorizontalPadding)+iconSize+gap,t)),
                                          ImMax(Px(34,t), ImMax(text.y,Px(iconSize,t))+Px(16,t)));
        ImRect r(w->DC.CursorPos, w->DC.CursorPos+size);
        ImGui::ItemSize(r);
        bool pressed = DrawButton(w->GetID(label),r,label,o.Image,o.Accent,o.Selected,t,true,false,false,o.ImagePosition,o.ImageSize,o.ImageSpacing,o.HorizontalPadding);
        ImGui::EndDisabled();
        return pressed;
    }

    Icon TextureImage(ImTextureRef texture,ImVec2 sourceSize,ImVec2 uv0,ImVec2 uv1,ImU32 tint)
    {
        Icon result;result.Texture=texture;result.SourceSize=sourceSize;result.UV0=uv0;result.UV1=uv1;result.Tint=tint;
        return result;
    }

    void Image(const Icon& image,const ImageOptions& o,const Theme& t)
    {
        if(ImGui::GetCurrentWindow()->SkipItems||!image||!std::isfinite(o.Size.x)||!std::isfinite(o.Size.y)||
           o.Size.x<0||o.Size.y<0) return;
        const float width=ImMax(1.f,o.Size.x>0?Px(o.Size.x,t):ImGui::GetContentRegionAvail().x);
        double aspect=1;
        if(!image.Paint&&std::isfinite(image.SourceSize.x)&&std::isfinite(image.SourceSize.y)&&image.SourceSize.x>0&&image.SourceSize.y>0)
            aspect=double(image.SourceSize.x)/image.SourceSize.y;
        const float height=o.Size.y>0?Px(o.Size.y,t):float(std::clamp(double(width)/aspect,1.,double(Px(16384,t))));
        ImGui::Dummy({width,height});
        if(!ImGui::IsItemVisible()) return;
        const ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        auto* d=ImGui::GetWindowDrawList();
        DrawImageInRect(d,image,r,o.PreserveAspect);
        if(o.Border) d->AddRect(r.Min,r.Max,Color(t.Border),Px(t.Rounding,t),0,Px(t.BorderSize,t));
        if(o.Tooltip) ImGui::SetItemTooltip("%s",o.Tooltip);
    }

    void Image(ImTextureRef texture,ImVec2 sourceSize,const ImageOptions& options,const Theme& t)
    { Image(TextureImage(texture,sourceSize),options,t); }

    bool IconButton(const char* id,const Icon& image,const ButtonOptions& options,const Theme& t,const char* tooltip)
    {
        if(!id||!image||ImGui::GetCurrentWindow()->SkipItems) return false;
        ButtonOptions o=options;o.Image=image;
        if(o.Size.x==0) o.Size.x=ImMax(34.f,o.ImageSize+16);
        if(o.Size.y==0) o.Size.y=ImMax(34.f,o.ImageSize+16);
        ImGui::PushID(id);
        const bool pressed=Button("##icon",o,t);
        if(tooltip) ImGui::SetItemTooltip("%s",tooltip);
        ImGui::PopID();
        return pressed;
    }

    bool ImageButton(const char* id,const Icon& image,const ButtonOptions& o,const Theme& t,const char* tooltip)
    {
        auto* w=ImGui::GetCurrentWindow();
        if(!id||!image||w->SkipItems||!std::isfinite(o.Size.x)||!std::isfinite(o.Size.y)||
           !std::isfinite(o.HorizontalPadding)) return false;
        ImGui::BeginDisabled(!o.Enabled);
        const ImVec2 size=ImGui::CalcItemSize(Px(o.Size,t),Px(88,t),Px(64,t));
        const ImRect r(w->DC.CursorPos,w->DC.CursorPos+size);
        ImGui::ItemSize(r);
        const bool pressed=DrawButton(w->GetID(id),r,"",image,o.Accent,o.Selected,t,true,false,false,
                                      o.ImagePosition,16,0,o.HorizontalPadding,true);
        ImGui::EndDisabled();
        if(tooltip) ImGui::SetItemTooltip("%s",tooltip);
        return pressed;
    }

    bool Toggle(const char* label, bool* value, const ToggleOptions& o, const Theme& t)
    {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems || !value || !label || !std::isfinite(o.Width)||!std::isfinite(o.Height)||
            !std::isfinite(o.ImageSize)||!std::isfinite(o.ImageSpacing)||!std::isfinite(o.ThumbImageSize)) return false;
        ImGui::BeginDisabled(!o.Enabled);
        const ImGuiID id = w->GetID(label);
        const float h = Px(ImMax(12.0f,o.Height),t);
        const float width = Px(ImMax(o.Height+4.0f,o.Width),t);
        const float gap = Px(10,t);
        const ImVec2 text = o.ShowLabel ? ImGui::CalcTextSize(label,nullptr,true) : ImVec2(0,0);
        const float labelIcon=o.Image?Px(ImMax(0.f,o.ImageSize),t):0;
        const float iconGap=labelIcon>0&&text.x>0?Px(ImMax(0.f,o.ImageSpacing),t):0;
        const float labelW=text.x+labelIcon+iconGap;
        const float totalW=width+(labelW>0?labelW+gap:0);
        const float rowW=o.AlignRight&&!o.LabelOnRight&&labelW>0?ImMax(totalW,ImGui::GetContentRegionAvail().x):totalW;
        ImRect row(w->DC.CursorPos,w->DC.CursorPos+ImVec2(rowW,ImMax(ImMax(h,text.y),labelIcon)));
        float x=row.Min.x+(o.LabelOnRight||labelW<=0?0:rowW-width);
        ImRect track(ImVec2(x,row.GetCenter().y-h/2),ImVec2(x+width,row.GetCenter().y+h/2));
        ImGui::ItemSize(row);
        bool pressed = false;
        if (ImGui::ItemAdd(row,id))
        {
            bool hovered = false, held = false;
            pressed = ImGui::ButtonBehavior(row,id,&hovered,&held);
            if (pressed)
            {
                *value = !*value;
                ImGui::MarkItemEdited(id);
            }
            float f = Animate(id,"toggle",*value?1.0f:0.0f,t,t.Animations.Toggle);
            auto fill = Mix(t.Surface,t.Accent,f);
            const float hoverAmount=Animate(id,"toggle-hover",hovered?1.0f:0.0f,t,t.Animations.ButtonHover);
            fill=Mix(fill,t.Handle,hoverAmount*.07f);
            auto* d = w->DrawList;
            const float r = h/2-Px(3.5f,t);
            const float cx = ImLerp(track.Min.x+h/2,track.Max.x-h/2,f);
            ImVec2 thumbCenter(cx,track.GetCenter().y);
            float thumbDiameter=2*ImMax(1.f,r);
            ImVec4 thumbColor=Mix(t.Muted,t.Handle,f);
            if (Slate(t))
            {
                const float trackH=h*.74f, thumb=trackH*.34f;
                const auto center=track.GetCenter();
                const ImRect small({track.Min.x,center.y-trackH*.5f},{track.Max.x,center.y+trackH*.5f});
                Frame(d,small,Mix(t.Surface,t.TabSelected,f),Mix(t.Border,t.Accent,f),trackH*.5f,Px(1,t));
                const float innerX=ImLerp(small.Min.x+trackH*.5f,small.Max.x-trackH*.5f,f);
                thumbCenter={innerX,center.y};thumbDiameter=2*thumb;
                thumbColor=Mix(t.Muted,t.Accent,f);
                d->AddCircleFilled(thumbCenter,thumb,Color(thumbColor));
            }
            else if (Ember(t))
            {
                const float trackH=h*.70f, thumb=trackH*.36f;
                const auto center=track.GetCenter();
                const ImRect small({track.Min.x,center.y-trackH*.5f},{track.Max.x,center.y+trackH*.5f});
                Frame(d,small,Mix(t.Pressed,t.Accent,f),Mix(t.Border,t.Accent,f),trackH*.5f,Px(t.BorderSize,t));
                const float innerX=ImLerp(small.Min.x+trackH*.5f,small.Max.x-trackH*.5f,f);
                thumbCenter={innerX,center.y};thumbDiameter=2*thumb;
                thumbColor=Mix(t.Muted,t.Handle,f);
                d->AddCircleFilled(thumbCenter,thumb,Color(thumbColor));
            }
            else if (Mono(t))
            {
                const float trackH=h*.68f, thumb=trackH*.36f;
                const auto center=track.GetCenter();
                const ImRect small({track.Min.x,center.y-trackH*.5f},{track.Max.x,center.y+trackH*.5f});
                d->AddRectFilled(small.Min,small.Max,Color(Mix(t.Border,t.Accent,f)),trackH*.5f);
                const float innerX=ImLerp(small.Min.x+trackH*.5f,small.Max.x-trackH*.5f,f);
                thumbCenter={innerX,center.y};thumbDiameter=2*thumb;
                thumbColor=Mix(t.Handle,t.Window,f);
                d->AddCircleFilled(thumbCenter,thumb,Color(thumbColor));
            }
            else if (Vanguard(t))
            {
                auto tint=Mix(t.Pressed,t.TabSelected,f);
                AngularFrame(d,track,tint,t,f*.75f+hoverAmount*.2f);
                const float inset=Px(4,t), thumbW=ImMin(h-Px(8,t),width*.4f);
                auto a=ImVec2(ImLerp(track.Min.x+inset,track.Max.x-inset-thumbW,f),track.Min.y+inset);
                thumbColor=Mix(t.Muted,t.Accent,f);
                d->AddRectFilled(a,{a.x+thumbW,track.Max.y-inset},Color(thumbColor),Px(1,t));
                thumbCenter={a.x+thumbW*.5f,track.GetCenter().y};thumbDiameter=ImMax(0.f,ImMin(thumbW,h-2*inset));
            }
            else if (Orbit(t))
            {
                const auto tint=Mix(t.Pressed,Nebula(t)?Mix(t.TabSelected,t.Accent,.13f):t.TabSelected,f);
                FloatingFrame(d,track,tint,t,h/2,.8f*f+.15f*hoverAmount);
                auto halo=t.Accent; halo.w=.16f*f;
                const ImVec2 center(cx,track.GetCenter().y);
                d->AddCircleFilled(center,r+Px(3,t),Color(halo));
                thumbColor=Mix(t.Muted,Nebula(t)?t.Handle:t.Accent,f);
                d->AddCircleFilled(center,ImMax(1.f,r),Color(thumbColor));
                if(f>.6f && !o.OnImage && !o.OffImage) d->AddCircleFilled(center,Px(2,t),Color(Nebula(t)?t.Accent:t.Handle));
            }
            else
            {
                Frame(d,track,fill,Mix(t.Border,t.Accent,f),h/2,Px(t.BorderSize,t));
                d->AddCircleFilled(ImVec2(cx,track.GetCenter().y),ImMax(1.0f,r),Color(thumbColor));
            }
            Icon thumbImage=*value?o.OnImage:o.OffImage;
            if(thumbImage.Paint&&o.AutoThumbTint)
            {
                auto linear=[](float v){v=ImSaturate(v);return v<=.04045f?v/12.92f:std::pow((v+.055f)/1.055f,2.4f);};
                const float luminance=.2126f*linear(thumbColor.x)+.7152f*linear(thumbColor.y)+.0722f*linear(thumbColor.z);
                const ImU32 alpha=thumbImage.Tint&IM_COL32_A_MASK;
                thumbImage.Tint=alpha|(luminance>.179f?0u:(IM_COL32_WHITE&~IM_COL32_A_MASK));
            }
            const float symbol=ImMin(Px(ImMax(0.f,o.ThumbImageSize),t),thumbDiameter*.82f);
            if(thumbImage&&symbol>0) DrawIcon(d,thumbImage,thumbCenter-ImVec2(symbol,symbol)*.5f,symbol);
            if(labelW>0)
            {
                ImRect bounds=o.LabelOnRight?ImRect({track.Max.x+gap,row.Min.y},row.Max):ImRect(row.Min,{track.Min.x-gap,row.Max.y});
                const float textStart=bounds.Min.x+(o.ImagePosition==IconPosition::Left?labelIcon+iconGap:0);
                const float iconX=o.ImagePosition==IconPosition::Left?bounds.Min.x:bounds.Min.x+text.x+iconGap;
                d->PushClipRect(bounds.Min,bounds.Max,true);
                if(labelIcon>0) DrawIcon(d,o.Image,{iconX,bounds.GetCenter().y-labelIcon*.5f},labelIcon);
                Label(d,{{textStart,bounds.Min.y},{ImMin(bounds.Max.x,textStart+text.x),bounds.Max.y}},label,t.Text,{0,.5f});
                d->PopClipRect();
            }
            ImGui::RenderNavCursor(row,id);
        }
        ImGui::EndDisabled();
        return pressed;
    }

    static float Quantize(float value, float min, float max, float step)
    {
        if (!std::isfinite(value)) return min;
        if (value <= min) return min;
        if (value >= max) return max;
        if (step > 0 && std::isfinite(step))
        {
            double n = std::round((double(value)-min)/step);
            return float(ImClamp(double(min)+n*step,double(min),double(max)));
        }
        return value;
    }

    // Interaction pattern adapted from Dear ImGui SliderScalar (MIT, see third_party/LICENSE.txt).
    bool SliderFloat(const char* label, float* value, float min, float max, const SliderOptions& o, const Theme& t)
    {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems || !value || !std::isfinite(min) || !std::isfinite(max) ||
            min > max || min < -FLT_MAX/2 || max > FLT_MAX/2)
            return false;
        const float old = *value;
        ImGui::BeginDisabled(!o.Enabled || min == max);
        ImGui::PushID(label);
        const SliderStyle style = (o.Style == SliderStyle::Default ? t.DefaultSliderStyle : o.Style) == SliderStyle::Integrated ? SliderStyle::Integrated : SliderStyle::Classic;
        const char* format = o.Format && *o.Format ? o.Format : "%.2f";
        const float width = ImMax(Px(18,t),o.Width > 0 ? Px(o.Width,t) : ImGui::GetContentRegionAvail().x);
        const float h = Px(style==SliderStyle::Classic ? 28.0f : 32.0f,t);
        ImVec2 p = w->DC.CursorPos;
        auto* d = w->DrawList;
        const bool header = o.ShowLabel || (o.ShowValue && style==SliderStyle::Classic);
        const float line = header ? ImGui::GetFontSize()+Px(5,t) : 0.0f;
        ImRect frame(p+ImVec2(0,line), p+ImVec2(width,line+h));
        const ImRect total(p,frame.Max);
        const ImGuiID id = w->GetID("##slider");
        ImGui::ItemSize(total);
        const bool inputable = o.DirectInput && o.Enabled && min < max;
        if (ImGui::ItemAdd(frame,id,&frame,inputable?ImGuiItemFlags_Inputable:0))
        {
            ImGuiContext& g = *GImGui;
            bool hover = ImGui::ItemHoverable(frame,id,g.LastItemData.ItemFlags);
            bool temp = inputable && ImGui::TempInputIsActive(id);
            if (!temp)
            {
                bool click = hover && ImGui::IsMouseClicked(0,ImGuiInputFlags_None,id);
                bool activate = click || g.NavActivateId == id;
                if (click) ImGui::SetKeyOwner(ImGuiKey_MouseLeft,id);
                if (activate && inputable && ((click && g.IO.KeyCtrl) ||
                    (g.NavActivateId==id && (g.NavActivateFlags&ImGuiActivateFlags_PreferInput))))
                    temp = true;
                if (activate && !temp)
                {
                    ImGui::SetActiveID(id,w);
                    ImGui::SetFocusID(id,w);
                    ImGui::FocusWindow(w);
                    g.ActiveIdUsingNavDirMask |= (1<<ImGuiDir_Left)|(1<<ImGuiDir_Right);
                }
            }
            if (!IsDisabled())
                *value = Quantize(*value,min,max,0);
            bool edited = false;
            if (temp)
            {
                ImGui::PushStyleColor(ImGuiCol_FrameBg,t.Surface);
                ImGui::PushStyleColor(ImGuiCol_Border,t.Accent);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,Px(t.Rounding,t));
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,Px(t.BorderSize,t));
                edited = ImGui::TempInputScalar(frame,id,"##slider",ImGuiDataType_Float,value,format,&min,&max);
                ImGui::PopStyleVar(2);
                ImGui::PopStyleColor(2);
                if (edited) *value = Quantize(*value,min,max,o.Step);
            }
            else
            {
                ImRect grab;
                ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize,Px(16,t));
                if (min < max && !IsDisabled())
                {
                    const bool stepNav = o.Step > 0 && std::isfinite(o.Step) && g.ActiveId == id &&
                        (g.ActiveIdSource == ImGuiInputSource_Keyboard || g.ActiveIdSource == ImGuiInputSource_Gamepad);
                    if (stepNav)
                    {
                        if (g.NavActivatePressedId == id && !g.ActiveIdIsJustActivated)
                            ImGui::ClearActiveID();
                        else
                        {
                            const float delta = ImGui::GetNavTweakPressedAmount(ImGuiAxis_X);
                            if (delta != 0)
                            {
                                *value = Quantize(*value + o.Step * delta,min,max,o.Step);
                                edited = true;
                            }
                        }
                    }
                    else if (ImGui::SliderBehavior(frame,id,ImGuiDataType_Float,value,&min,&max,format,
                        ImGuiSliderFlags_AlwaysClamp,&grab))
                    {
                        *value = Quantize(*value,min,max,o.Step);
                        edited = true;
                    }
                }
                // Recompute the visible handle from the final, possibly quantized value.
                const float f = max>min && std::isfinite(*value) ? ImClamp(float((double(*value)-min)/(double(max)-min)),0.0f,1.0f) : 0;
                ImGui::PopStyleVar();
                const float highlight = Animate(id,"slider-hover",(hover || g.ActiveId==id) ? 1.0f : 0.0f,t,t.Animations.SliderHover);
                if (style==SliderStyle::Classic)
                {
                    const float r = Px(8,t);
                    const float edge = ImMin(frame.GetWidth()/2,r+2);
                    const float a = frame.Min.x+edge, b = frame.Max.x-edge;
                    const float x = ImLerp(a,b,f), y = frame.GetCenter().y;
                    const float th = Px(Mono(t)?1.5f:(Ember(t)||Slate(t))?3.f:(Nebula(t)||Vanguard(t))?2.7f:5,t);
                    d->AddRectFilled(ImVec2(a,y-th),ImVec2(b,y+th),Color(Mix(t.Hover,t.Muted,highlight*.12f)),Vanguard(t)?0:th);
                    if (x>a)
                        d->AddRectFilled(ImVec2(a,y-th),ImVec2(x,y+th),Color(Mix(t.Accent,t.Handle,highlight*.08f)),Vanguard(t)?0:th);
                    if (Slate(t))
                    {
                        const float radius=Px(6,t);
                        d->AddCircleFilled({x,y},radius,Color(t.Window));
                        d->AddCircle({x,y},radius,Color(t.Accent),0,Px(1.7f,t));
                    }
                    else if (Ember(t))
                    {
                        const float w=Px(4,t), h=Px(5,t);
                        d->AddRectFilled({x-w,y-h},{x+w,y+h},Color(t.Handle),Px(2,t));
                    }
                    else if (Mono(t))
                        d->AddCircleFilled({x,y},Px(4.5f,t),Color(t.Handle));
                    else if (Vanguard(t))
                    {
                        const float w=Px(3.5f,t),h=Px(8,t);
                        d->AddRectFilled({x-w-Px(2,t),y-h-Px(2,t)},{x+w+Px(2,t),y+h+Px(2,t)},Color(t.Window),Px(1,t));
                        d->AddRectFilled({x-w,y-h},{x+w,y+h},Color(t.Handle),Px(1,t));
                    }
                    else if (Orbit(t))
                    {
                        auto halo=t.Accent;halo.w=.18f+highlight*.12f;
                        d->AddCircleFilled({x,y},r+Px(5,t),Color(halo));
                        d->AddCircleFilled({x,y},Nebula(t)?r*.82f:r,Color(Nebula(t)?t.Handle:t.Accent));
                        if (!Nebula(t)) d->AddCircleFilled({x,y},r*.43f,Color(t.Handle));
                    }
                    else d->AddCircleFilled(ImVec2(x,y),r,Color(t.Handle));
                }
                else
                {
                    if (Orbit(t)) FloatingFrame(d,frame,Mix(t.Surface,t.Hover,highlight*.3f),t,Pill(frame),highlight*.6f);
                    else Frame(d,frame,Mix(t.Surface,t.Hover,highlight*.3f),Mix(t.Border,t.Muted,highlight*.18f),Px(t.Rounding,t),Px(t.BorderSize,t));
                    const float inset = Px(2,t);
                    const ImRect inner(frame.Min+ImVec2(inset,inset),frame.Max-ImVec2(inset,inset));
                    const float fillWidth = inner.GetWidth()*f;
                    if (fillWidth>0)
                        d->AddRectFilled(inner.Min,ImVec2(inner.Min.x+fillWidth,inner.Max.y),
                            Color(Mix(t.Accent,t.Surface,Mono(t)?.80f:Slate(t)?.42f:Ember(t)?.42f:Vanguard(t)?.52f:Nebula(t)?.76f:Orbit(t)?.62f:.23f)),Orbit(t)?ControlRadius(t,inner):Px(ImMax(0.0f,t.Rounding-2),t));
                    if (o.ShowValue)
                    {
                        char buf[64];
                        ImGui::DataTypeFormatString(buf,sizeof(buf),ImGuiDataType_Float,value,format);
                        Label(d,frame,buf,t.Text,ImVec2(.5f,.5f));
                    }
                }
                ImGui::RenderNavCursor(frame,id);
            }
            if (edited && old != *value) ImGui::MarkItemEdited(id);
        }
        if (header)
        {
            char buf[64] = {};
            if (o.ShowValue && style==SliderStyle::Classic)
                ImGui::DataTypeFormatString(buf,sizeof(buf),ImGuiDataType_Float,value,format);
            const float valW = ImGui::CalcTextSize(buf).x;
            if (o.ShowLabel)
                Label(d,ImRect(total.Min,ImVec2(total.Max.x-valW-(valW>0?Px(8,t):0),frame.Min.y)),label,t.Text,ImVec2(0,0));
            if (*buf)
                Label(d,ImRect(ImVec2(total.Max.x-valW,total.Min.y),ImVec2(total.Max.x,frame.Min.y)),buf,t.Muted,ImVec2(1,0));
        }
        ImGui::PopID();
        ImGui::EndDisabled();
        return old != *value && !(std::isnan(old) && std::isnan(*value));
    }

    bool ColorPicker(const char* label, ImVec4* color, const ColorPickerOptions& o, const Theme& t)
    {
        if (!label || !color || ImGui::GetCurrentWindow()->SkipItems) return false;
        ImGui::PushID(label);
        auto* storage = ImGui::GetStateStorage();
        const ImGuiID stateId = ImGui::GetID("##inline-color-open");
        bool expanded = storage->GetBool(stateId,false);
        const float width = ImMax(1.f,ImMin(ImGui::GetContentRegionAvail().x,
            o.Width>0 ? Px(o.Width,t) : ImGui::GetContentRegionAvail().x));
        const float swatch = Px(ImMax(20.f,o.SwatchSize),t);
        ImGui::BeginDisabled(!o.Enabled);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,Px(t.Rounding,t));
        ImGui::PushStyleColor(ImGuiCol_Border,t.Border);
        const auto flags = ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop |
            (o.Alpha ? ImGuiColorEditFlags_AlphaPreviewHalf : ImGuiColorEditFlags_NoAlpha);
        const ImVec4 preview{color->x,color->y,color->z,o.Alpha?color->w:1.f};
        if (ImGui::ColorButton("##swatch",preview,flags,{swatch,swatch}))
        {
            expanded = !expanded;
            storage->SetBool(stateId,expanded);
        }
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        ImGui::SameLine();
        const char* textEnd = ImGui::FindRenderedTextEnd(label);
        if (textEnd != label)
        {
            const auto p = ImGui::GetCursorScreenPos();
            const float baseline = swatch>=ImGui::GetFrameHeight() ? ImGui::GetStyle().FramePadding.y : 0.f;
            ImGui::SetCursorScreenPos({p.x,p.y+(swatch-ImGui::GetTextLineHeight())*.5f-baseline});
            ImGui::TextUnformatted(label,textEnd);
        }
        else ImGui::Dummy({0,swatch});
        const float progress = Animate(stateId,"reveal",expanded?1.f:0.f,t,o.Duration,Easing::EaseInOutCubic);
        bool changed = false;
        if (progress>.001f)
        {
            const int count = o.Alpha ? 4 : 3;
            const float gap = Px(6,t);
            const int columns = ImMax(1,ImMin(count,int((width+gap)/(Px(65,t)+gap))));
            const int rows = (count+columns-1)/columns;
            const float fieldW = ImMax(1.f,(width-gap*(columns-1))/columns);
            const float height = ImGui::GetFrameHeight()*rows + gap*(rows-1);
            // The child reserves only the currently revealed height. Its clip region
            // prevents the expanding controls from painting over following content.
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{gap,gap});
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*progress);
            const bool visible = ImGui::BeginChild("##channels",{width,ImMax(1.f,height*progress)},ImGuiChildFlags_None,
                ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
            if (visible)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_DisabledAlpha,1.f);
                ImGui::BeginDisabled(!expanded || progress<.999f);
                const char* formats[]={"R %d","G %d","B %d","A %d"};
                const ImVec4 tones[]={{.85f,.24f,.27f,1},{.29f,.78f,.42f,1},{.28f,.52f,.95f,1},{.65f,.67f,.72f,1}};
                float* channels[]={&color->x,&color->y,&color->z,&color->w};
                for (int i=0;i<count;++i)
                {
                    if (i%columns) ImGui::SameLine(0,gap);
                    ImGui::PushID(i);
                    const float component = std::isfinite(*channels[i]) ? ImClamp(*channels[i],0.f,1.f) : 0.f;
                    int value = int(component*255.f+.5f);
                    ImGui::SetNextItemWidth(fieldW);
                    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,Px(t.Rounding,t));
                    ImGui::PushStyleColor(ImGuiCol_FrameBg,t.Surface);
                    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,t.Hover);
                    ImGui::PushStyleColor(ImGuiCol_FrameBgActive,t.Pressed);
                    if (ImGui::DragInt("##channel",&value,1.f,0,255,formats[i],ImGuiSliderFlags_AlwaysClamp))
                    {
                        *channels[i]=value/255.f;
                        changed=true;
                    }
                    ImGui::PopStyleColor(3);
                    ImGui::PopStyleVar();
                    const auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
                    const float inset=Px(4,t);
                    if (b.y-a.y>inset*2 && b.x-a.x>Px(10,t))
                        ImGui::GetWindowDrawList()->AddRectFilled({a.x+inset,a.y+inset},
                            {a.x+inset+Px(2,t),b.y-inset},Color(tones[i]),Px(1,t));
                    ImGui::PopID();
                }
                ImGui::EndDisabled();
                ImGui::PopStyleVar();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar(3);
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        return changed;
    }

    bool Tabs(const char* id, const TabItem* items, int count, int* selected, const TabOptions& o, const Theme& t)
    {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems || !items || !selected || count<=0) return false;
        ImGui::PushID(id);
        const bool vertical = o.Orientation==TabOrientation::Vertical;
        const bool dock = o.Dock && !vertical;
        const bool stretchVertical = vertical && o.StretchDock && o.Container;
        const bool slide = dock || o.SlideSelection;
        const bool menuBar = o.MenuBar && !vertical && !dock;
        float gap = Px(ImMax(0.0f,o.Spacing),t);
        const float padX = menuBar ? Px(10,t) : (dock || o.Container) ? Px(4,t) : 0;
        const float padY = (menuBar || dock || o.Container) ? Px(4,t) : 0;
        const float h = Px(ImMax(20.0f,o.Height),t);
        const float regionWidth = ImMax(1.0f,ImGui::GetContentRegionAvail().x);
        float available = ImMax(Px(24,t),o.Width>0 ? Px(o.Width,t) :
            (vertical ? Px(160,t) : regionWidth));
        // Vertical and evenly spaced tabs do not need natural label widths.
        const bool measure = !vertical && (dock || menuBar || !o.EqualWidth);
        float localWidths[32];
        ImVector<float> overflow;
        if (measure && count > IM_ARRAYSIZE(localWidths)) overflow.resize(count);
        float* widths = overflow.empty() ? localWidths : overflow.Data;
        float natural = 0;
        for (int i=0;measure && i<count;++i)
        {
            float ww = Px(20,t)+(o.ShowLabels?ImGui::CalcTextSize(items[i].Label,nullptr,true).x:0)
                       +(o.ShowIcons && items[i].Image?Px(o.ShowLabels?23:16,t):0);
            widths[i] = ww;
            natural += ww;
        }
        if (dock)
        {
            available = ImMin(available,regionWidth);
            if (!o.StretchDock)
                available = ImMin(available,natural + 2*padX + (count-1)*gap);
        }
        if (!vertical && count>1) gap = ImMin(gap,ImMax(0.0f,(available-2*padX-count)/(count-1)));
        const float contentW = ImMax(1.0f,available-2*padX-(count-1)*gap);
        ImVec2 pos = w->DC.CursorPos;
        if (dock && o.CenterDock)
        {
            pos.x += ImMax(0.0f,(regionWidth-available)*0.5f);
            ImGui::SetCursorScreenPos(pos);
        }
        const float naturalHeight = vertical ? count*h+(count-1)*gap+2*padY : h+2*padY;
        const float totalHeight = stretchVertical ? ImMax(naturalHeight,ImGui::GetContentRegionAvail().y) : naturalHeight;
        ImRect bounds(pos,pos+ImVec2(available,totalHeight));
        ImGui::ItemSize(bounds);
        if (ImGui::ItemAdd(bounds,0))
        {
            auto* d = w->DrawList;
            if (menuBar)
            {
                d->AddRectFilled(bounds.Min,bounds.Max,Color(t.TitleBar));
                d->AddLine(ImVec2(bounds.Min.x,bounds.Max.y-1),ImVec2(bounds.Max.x,bounds.Max.y-1),Color(t.Border));
            }
            else if (dock || stretchVertical)
            {
                if (Slate(t))
                {
                    Frame(d,bounds,t.TitleBar,t.Border,ControlRadius(t,bounds),0);
                    if(vertical)
                        d->AddLine({bounds.Max.x-1,bounds.Min.y},{bounds.Max.x-1,bounds.Max.y},Color(t.Surface));
                }
                else if (Mono(t))
                {
                    if(vertical)
                        d->AddLine({bounds.Max.x-1,bounds.Min.y},{bounds.Max.x-1,bounds.Max.y},Color(t.Border));
                    else
                        d->AddLine({bounds.Min.x,bounds.Max.y-1},{bounds.Max.x,bounds.Max.y-1},Color(t.Border));
                }
                else if (Orbit(t)) FloatingFrame(d,bounds,t.TitleBar,t,vertical?Px(t.Rounding,t):Pill(bounds),.15f);
                else Frame(d,bounds,t.TitleBar,t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
            }
            else if (o.Container)
                Frame(d,bounds,t.TitleBar,t.Border,Px(t.Rounding,t),0);
            ImVec2 p = pos+ImVec2(padX,padY);
            if (dock && o.CenterDock)
                p.x += ImMax(0.0f,(contentW-natural)*0.5f);
            int before = *selected;
            auto tabWidth=[&](int i)
            {
                return ImMax(1.0f,vertical ? available-2*padX : (o.EqualWidth && !menuBar && !dock) ?
                    contentW/count : widths[i]*ImMin(1.0f,contentW/ImMax(1.0f,natural)));
            };
            d->PushClipRect(bounds.Min,bounds.Max,true);
            // Separate draw channels allow us to handle clicks first, then render the
            // moving indicator behind the tab labels in this same frame.
            // Reuse draw-list channel capacity unless the caller owns an active split.
            ImDrawListSplitter nested;
            auto& layers = d->_Splitter._Count == 1 ? d->_Splitter : nested;
            if (slide)
            {
                layers.Split(d,2);
                layers.SetCurrentChannel(d,1);
            }
            const ImVec2 groupOrigin=p;
            for (int i=0;i<count;++i)
            {
                const float ww = tabWidth(i);
                ImGui::PushID(i);
                ImGui::BeginDisabled(!items[i].Enabled);
                ImRect r(p,p+ImVec2(ImMax(1.0f,ww),h));
                Theme tabTheme = t;
                tabTheme.Surface = (menuBar || dock || o.Container) ? t.TitleBar : t.Window;
                if (DrawButton(w->GetID(items[i].Label),r,o.ShowLabels?items[i].Label:"",
                               o.ShowIcons?items[i].Image:Icon{},false,*selected==i,tabTheme,false,vertical,slide))
                    *selected = i;
                if (!o.ShowLabels && ImGui::IsItemHovered()) ImGui::SetItemTooltip("%s",items[i].Label);
                ImGui::EndDisabled();
                ImGui::PopID();
                if (vertical) p.y += h+gap;
                else p.x += ww+gap;
            }
            if (slide)
                layers.SetCurrentChannel(d,0);
            if (slide && *selected>=0 && *selected<count)
            {
                const ImGuiID indicator=w->GetID("##dock-indicator");
                float targetX=0.0f;
                if (!vertical)
                    for (int i=0;i<*selected;++i) targetX+=tabWidth(i)+gap;
                const float targetY = vertical ? *selected * (h + gap) : 0;
                const float y = vertical ? Animate(indicator,"y",targetY,t,t.Animations.DockSelection,t.Animations.DockCurve) : 0.f;
                const float targetW=tabWidth(*selected);
                const float x=Animate(indicator,"x",targetX,t,t.Animations.DockSelection,t.Animations.DockCurve);
                const float ww=Animate(indicator,"width",targetW,t,t.Animations.DockSelection,t.Animations.DockCurve);
                const ImVec2 start = groupOrigin + ImVec2(x,y);
                const ImVec2 end = start + ImVec2(ww,h);
                if (!Mono(t))
                {
                    if (Orbit(t)) FloatingFrame(d,ImRect(start,end),t.TabSelected,t,Pill(ImRect(start,end)),.75f);
                    else d->AddRectFilled(start,end,Color(t.TabSelected),Px(t.Rounding,t));
                }
                if (o.SlideSelection || Vanguard(t) || Mono(t) || Ember(t) || Slate(t))
                {
                    const float inset = ImMin(Px(Mono(t)?5:8,t), ImMin(ww,h)*.25f);
                    const float stroke = ImMin(Px(Ember(t)?3:2,t),ww);
                    if (vertical && Slate(t))
                        d->AddRectFilled({end.x-stroke,start.y+inset},{end.x,end.y-inset},Color(t.Accent),stroke);
                    else if (vertical)
                        d->AddRectFilled(start+ImVec2(0,inset),ImVec2(start.x+stroke,end.y-inset),Color(t.Accent),stroke);
                    else
                        d->AddRectFilled(ImVec2(start.x+inset,end.y-stroke),end-ImVec2(inset,0),Color(t.Accent),stroke);
                }
            }
            if (slide)
                layers.Merge(d);
            d->PopClipRect();
            ImGui::PopID();
            return before!=*selected;
        }
        ImGui::PopID();
        return false;
    }
}
