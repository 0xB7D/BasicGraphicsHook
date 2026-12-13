#include "detail.hpp"

namespace Nova
{
    using namespace Detail;

    static bool DrawButton(ImGuiID id, const ImRect& r, const char* text, const Icon& icon,
                           bool accent, bool selected, const Theme& t, bool border = true,
                           bool leftAlign = false, bool slidingSelection = false)
    {
        if (!ImGui::ItemAdd(r, id))
            return false;
        bool hover = false, held = false;
        const bool pressed = ImGui::ButtonBehavior(r, id, &hover, &held);
        const auto base = accent ? t.Accent : selected ? t.TabSelected : t.Surface;
        const float hoverAmount = Animate(id,"hover",hover?1.0f:0.0f,t,t.Animations.ButtonHover);
        const float pressAmount = Animate(id,"press",(held && hover)?1.0f:0.0f,t,t.Animations.ButtonPress);
        const auto hoverTarget = accent ? Mix(t.Accent,t.Handle,.18f) : t.Hover;
        ImVec4 fill = Mix(Mix(base,hoverTarget,hoverAmount),Mix(base,t.Pressed,.45f),pressAmount);
        auto* d = ImGui::GetWindowDrawList();
        if (slidingSelection)
        {
            // The dock owns the moving selected background; only draw transient overlays here.
            fill=Mix(t.Hover,t.Pressed,pressAmount);
            fill.w*=ImClamp(hoverAmount*.42f+pressAmount*.36f,0.0f,1.0f);
            if (fill.w>0.0f)
                Frame(d,r,fill,t.Border,Px(t.Rounding,t),0);
        }
        else
            Frame(d,r,fill,accent?Mix(t.Accent,t.Handle,.12f):t.Border,
                  Px(t.Rounding,t),border?Px(t.BorderSize,t):0);
        ImGui::RenderNavCursor(r, id);
        const float imageSize = ImMin(Px(16,t), r.GetHeight() - Px(6,t));
        const float gap = text && *text ? Px(7,t) : 0;
        float textWidth = text ? ImGui::CalcTextSize(text,nullptr,true).x : 0;
        float total = textWidth + (icon ? imageSize + gap : 0);
        float x = leftAlign ? r.Min.x + Px(10,t) : r.Min.x + ImMax(Px(4,t), (r.GetWidth()-total)/2);
        d->PushClipRect(r.Min, r.Max, true);
        if (icon && imageSize > 0)
        {
            DrawIcon(d,icon,ImVec2(x,r.GetCenter().y-imageSize/2),imageSize);
            x += imageSize+gap;
        }
        const float labelAlpha = border ? 1.0f :
            Animate(id,"tab-label",(selected || hover)?1.0f:0.0f,t,t.Animations.ButtonHover);
        Label(d, ImRect(ImVec2(x,r.Min.y), ImVec2(r.Max.x-Px(4,t),r.Max.y)),
              text,Mix(t.Muted,t.Text,labelAlpha),ImVec2(0,.5f));
        d->PopClipRect();
        return pressed;
    }

    bool Button(const char* label, const ButtonOptions& o, const Theme& t)
    {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;
        ImGui::BeginDisabled(!o.Enabled);
        ImVec2 text = ImGui::CalcTextSize(label, nullptr, true);
        ImVec2 size = ImGui::CalcItemSize(Px(o.Size,t), text.x + Px(24 + (o.Image ? 23 : 0),t),
                                          ImMax(Px(34,t), text.y+Px(16,t)));
        ImRect r(w->DC.CursorPos, w->DC.CursorPos+size);
        ImGui::ItemSize(r);
        bool pressed = DrawButton(w->GetID(label),r,label,o.Image,o.Accent,o.Selected,t);
        ImGui::EndDisabled();
        return pressed;
    }

    bool Toggle(const char* label, bool* value, const ToggleOptions& o, const Theme& t)
    {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems || !value) return false;
        ImGui::BeginDisabled(!o.Enabled);
        const ImGuiID id = w->GetID(label);
        const float h = Px(ImMax(12.0f,o.Height),t);
        const float width = Px(ImMax(o.Height+4.0f,o.Width),t);
        const float gap = Px(10,t);
        const ImVec2 text = o.ShowLabel ? ImGui::CalcTextSize(label,nullptr,true) : ImVec2(0,0);
        const float totalW = width + (text.x > 0 ? text.x+gap : 0);
        const float rowW = o.AlignRight && !o.LabelOnRight && o.ShowLabel ?
            ImMax(totalW,ImGui::GetContentRegionAvail().x) : totalW;
        ImRect row(w->DC.CursorPos,w->DC.CursorPos+ImVec2(rowW,ImMax(h,text.y)));
        float x = row.Min.x + (o.LabelOnRight || text.x <= 0 ? 0 : rowW-width);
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
            Frame(d,track,fill,Mix(t.Border,t.Accent,f),h/2,Px(t.BorderSize,t));
            const float r = h/2-Px(3.5f,t);
            const float cx = ImLerp(track.Min.x+h/2,track.Max.x-h/2,f);
            d->AddCircleFilled(ImVec2(cx,track.GetCenter().y),ImMax(1.0f,r),Color(Mix(t.Muted,t.Handle,f)));
            if (text.x > 0)
            {
                ImRect bounds = o.LabelOnRight
                    ? ImRect(ImVec2(track.Max.x+gap,row.Min.y),row.Max)
                    : ImRect(row.Min,ImVec2(track.Min.x-gap,row.Max.y));
                Label(d,bounds,label,t.Text,ImVec2(0,.5f));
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
                    const float th = Px(5,t);
                    d->AddRectFilled(ImVec2(a,y-th),ImVec2(b,y+th),Color(Mix(t.Hover,t.Muted,highlight*.12f)),th);
                    if (x>a)
                        d->AddRectFilled(ImVec2(a,y-th),ImVec2(x,y+th),Color(Mix(t.Accent,t.Handle,highlight*.08f)),th);
                    d->AddCircleFilled(ImVec2(x,y),r,Color(t.Handle));
                }
                else
                {
                    Frame(d,frame,Mix(t.Surface,t.Hover,highlight*.3f),Mix(t.Border,t.Muted,highlight*.18f),Px(t.Rounding,t),Px(t.BorderSize,t));
                    const float inset = Px(2,t);
                    const ImRect inner(frame.Min+ImVec2(inset,inset),frame.Max-ImVec2(inset,inset));
                    const float fillWidth = inner.GetWidth()*f;
                    if (fillWidth>0)
                        d->AddRectFilled(inner.Min,ImVec2(inner.Min.x+fillWidth,inner.Max.y),
                            Color(Mix(t.Accent,t.Surface,.23f)),Px(ImMax(0.0f,t.Rounding-2),t));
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

    bool Tabs(const char* id, const TabItem* items, int count, int* selected, const TabOptions& o, const Theme& t)
    {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems || !items || !selected || count<=0) return false;
        ImGui::PushID(id);
        const bool vertical = o.Orientation==TabOrientation::Vertical;
        const bool dock = o.Dock && !vertical;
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
        ImRect bounds(pos,pos+ImVec2(available,vertical?count*h+(count-1)*gap+2*padY:h+2*padY));
        ImGui::ItemSize(bounds);
        if (ImGui::ItemAdd(bounds,0))
        {
            auto* d = w->DrawList;
            if (menuBar)
            {
                d->AddRectFilled(bounds.Min,bounds.Max,Color(t.TitleBar));
                d->AddLine(ImVec2(bounds.Min.x,bounds.Max.y-1),ImVec2(bounds.Max.x,bounds.Max.y-1),Color(t.Border));
            }
            else if (dock)
                Frame(d,bounds,t.TitleBar,t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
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
                d->AddRectFilled(start,end,Color(t.TabSelected),Px(t.Rounding,t));
                if (o.SlideSelection)
                {
                    const float inset = ImMin(Px(8,t), ImMin(ww,h)*.25f);
                    const float stroke = ImMin(Px(2,t),ww);
                    if (vertical)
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
