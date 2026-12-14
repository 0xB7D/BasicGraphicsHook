#include "detail.hpp"
#include <cstdio>

namespace Nova
{
    namespace Advanced
    {
        using namespace Detail;
        inline ImRect Bounds() { return {ImGui::GetItemRectMin(),ImGui::GetItemRectMax()}; }
        inline float Width() { return ImMax(1.f,ImGui::GetContentRegionAvail().x); }
        inline bool Valid(float a,float b)
        {
            return std::isfinite(a) && std::isfinite(b) && a<b && std::isfinite(b-a);
        }
        inline float Clamp(float x,float a,float b) { return std::isfinite(x) ? ImClamp(x,a,b) : a; }
        inline void Track(ImDrawList* d,ImVec2 a,ImVec2 b,float thickness,const ImVec4& color)
        {
            d->AddLine(a,b,Color(color),thickness);
        }
    }

    using namespace Detail;

    bool RangeSlider(const char* label,float* low,float* high,float minValue,float maxValue,const Theme& t)
    {
        if (!low || !high || low==high || !Advanced::Valid(minValue,maxValue) || ImGui::GetCurrentWindow()->SkipItems) return false;
        const float initialLow=*low, initialHigh=*high, span=maxValue-minValue;
        *low=Advanced::Clamp(*low,minValue,maxValue);
        *high=Advanced::Clamp(*high,*low,maxValue);
        float text=ImGui::GetTextLineHeight(), radius=Px(7,t);
        ImGui::InvisibleButton(label,{Advanced::Width(),text+Px(29,t)});
        auto r=Advanced::Bounds();
        float start=r.Min.x+radius, length=ImMax(1.f,r.GetWidth()-2*radius);
        auto x=[&](float v){return start+length*((v-minValue)/span);};
        if (ImGui::IsItemActive())
        {
            auto* storage=ImGui::GetStateStorage();
            const auto key=ImHashStr("handle",0,ImGui::GetItemID());
            float mouse=ImGui::GetIO().MousePos.x;
            float mid=(x(*low)+x(*high))*.5f;
            if (ImGui::IsItemActivated())
                storage->SetInt(key,*low==*high ? 0 : mouse<mid ? 1 : 2);
            int handle=storage->GetInt(key);
            if (!handle)
            {
                const float delta=mouse-ImGui::GetIO().MouseClickedPos[0].x;
                if (std::abs(delta)>1.f)
                    storage->SetInt(key,handle=delta<0 ? 1 : 2);
            }
            float next=minValue+span*ImSaturate((mouse-start)/length);
            if (handle==1) *low=ImClamp(next,minValue,*high);
            if (handle==2) *high=ImClamp(next,*low,maxValue);
        }
        if (!ImGui::IsItemVisible()) return initialLow!=*low || initialHigh!=*high;
        auto* d=ImGui::GetWindowDrawList();
        char buf[64]; std::snprintf(buf,sizeof buf,"%.1f  -  %.1f",*low,*high);
        float split=ImMax(r.Min.x,r.Max.x-ImGui::CalcTextSize(buf).x);
        Label(d,{r.Min,{split,r.Min.y+text}},label,t.Text,{0,0});
        Label(d,{{split,r.Min.y},{r.Max.x,r.Min.y+text}},buf,t.Muted,{1,0});
        float y=r.Max.y-Px(12,t);
        Advanced::Track(d,{start,y},{start+length,y},Px(Mono(t)?2:(Nebula(t)||Vanguard(t)||Ember(t)||Slate(t))?3:5,t),t.Border);
        Advanced::Track(d,{x(*low),y},{x(*high),y},Px(Mono(t)?2:(Nebula(t)||Vanguard(t)||Ember(t)||Slate(t))?3:5,t),t.Accent);
        for(float v : {*low,*high})
        {
            if (Nebula(t)) { auto glow=t.Accent;glow.w*=.16f;d->AddCircleFilled({x(v),y},radius+Px(3,t),Color(glow)); }
            if(Slate(t))
            {
                d->AddCircleFilled({x(v),y},Px(6,t),Color(t.Window));
                d->AddCircle({x(v),y},Px(6,t),Color(t.Accent),0,Px(1.7f,t));
            }
            else if(Mono(t)) d->AddCircleFilled({x(v),y},Px(4.5f,t),Color(t.Handle));
            else if(Ember(t)) d->AddRectFilled({x(v)-Px(4,t),y-Px(5,t)},{x(v)+Px(4,t),y+Px(5,t)},Color(t.Handle),Px(2,t));
            else if(Vanguard(t)) d->AddRectFilled({x(v)-Px(3.5f,t),y-radius},{x(v)+Px(3.5f,t),y+radius},Color(t.Handle),Px(1,t));
            else d->AddCircleFilled({x(v),y},Nebula(t)?radius*.8f:radius,Color(t.Handle));
        }
        return initialLow!=*low || initialHigh!=*high;
    }

    bool Segmented(const char* id,const char* const* labels,int count,int* selected,const Theme& t)
    {
        if (!labels || !selected || count<1 || ImGui::GetCurrentWindow()->SkipItems) return false;
        int old=*selected;
        *selected=ImClamp(*selected,0,count-1);
        ImGui::InvisibleButton(id,{Advanced::Width(),ImGui::GetTextLineHeight()+Px(18,t)});
        auto r=Advanced::Bounds();
        if (!ImGui::IsItemVisible()) return old!=*selected;
        float width=r.GetWidth()/count;
        if (ImGui::IsItemClicked()) *selected=ImClamp(int((ImGui::GetIO().MousePos.x-r.Min.x)/width),0,count-1);
        auto* d=ImGui::GetWindowDrawList();
        if (Mono(t)) d->AddLine({r.Min.x,r.Max.y-1},{r.Max.x,r.Max.y-1},Color(t.Border));
        else if (Orbit(t)) FloatingFrame(d,r,t.Surface,t,Pill(r),.1f);
        else Frame(d,r,t.Surface,t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
        float pos=Animate(ImGui::GetItemID(),"segment",float(*selected),t,t.Animations.DockSelection);
        float pad=ImMin(width*.2f,Px(3,t));
        if(!Mono(t)) d->AddRectFilled({r.Min.x+pos*width+pad,r.Min.y+pad},{r.Min.x+(pos+1)*width-pad,r.Max.y-pad},
                         Color(Orbit(t)?t.TabSelected:t.Accent),Orbit(t)&&!Vanguard(t)&&!Ember(t)&&!Slate(t)?(r.GetHeight()-2*pad)*.5f:Px(ImMax(0.f,t.Rounding-2),t));
        if(Vanguard(t)||Mono(t)||Ember(t)||Slate(t))
            d->AddRectFilled({r.Min.x+pos*width+pad,r.Max.y-pad-Px(2,t)},
                             {r.Min.x+(pos+1)*width-pad,r.Max.y-pad},Color(t.Accent));
        for (int i=0;i<count;++i)
            Label(d,{{r.Min.x+i*width,r.Min.y},{r.Min.x+(i+1)*width,r.Max.y}},labels[i],
                  i==*selected?(Slate(t)?t.Accent:t.Handle):Mono(t)?t.Muted:t.Text,{.5f,.5f});
        return old!=*selected;
    }

    namespace Advanced
    {
        bool Level(const char* label,float* value,float a,float b,float size,bool dial,const Theme& t)
        {
            if (!value || !Valid(a,b) || (!std::isfinite(size) || size<=0) || ImGui::GetCurrentWindow()->SkipItems) return false;
            float before=*value;
            *value=Clamp(*value,a,b);
            float h=Px(ImMax(24.f,size),t),w=dial?h:Px(42,t);
            float text=ImGui::GetTextLineHeight();
            ImGui::InvisibleButton(label,{w,h+text+Px(6,t)});
            auto r=Bounds();
            auto* d=ImGui::GetWindowDrawList();
            float cx=r.GetCenter().x,top=r.Min.y, bottom=top+h;
            float pad=Px(6,t);
            if (ImGui::IsItemActive())
            {
                auto& io=ImGui::GetIO();
                float fraction=dial ? (*value-a)/(b-a)-(ImGui::IsItemActivated()?0.f:io.MouseDelta.y)/Px(130,t)
                                    : (bottom-pad-io.MousePos.y)/(h-2*pad);
                *value=Clamp(a+(b-a)*ImSaturate(fraction),a,b);
            }
            if (!ImGui::IsItemVisible()) return before!=*value;
            float f=(*value-a)/(b-a);
            if (dial)
            {
                ImVec2 center{cx,top+h*.5f};
                float radius=h*.44f, angle=2.35619f+f*4.71239f;
                d->PathArcTo(center,radius,2.35619f,7.06858f);
                d->PathStroke(Color(t.Border),Px(Mono(t)?2:4,t));
                if (f>0)
                {
                    d->PathArcTo(center,radius,2.35619f,angle);
                    d->PathStroke(Color(t.Accent),Px(Mono(t)?2:4,t));
                }
                d->AddCircleFilled(center+ImVec2(std::cos(angle),std::sin(angle))*radius,Px(4,t),Color(t.Handle));
                char buf[24]; std::snprintf(buf,sizeof buf,"%.0f",*value);
                Label(d,{r.Min,{r.Max.x,bottom}},buf,t.Text,{.5f,.5f});
            }
            else
            {
                float y=bottom-pad-f*(h-2*pad);
                Track(d,{cx,top+pad},{cx,bottom-pad},Px(Mono(t)?2:6,t),t.Border);
                Track(d,{cx,y},{cx,bottom-pad},Px(Mono(t)?2:6,t),t.Accent);
                if(Mono(t)) d->AddCircleFilled({cx,y},Px(4.5f,t),Color(t.Handle));
                else d->AddRectFilled({cx-Px(12,t),y-pad},{cx+Px(12,t),y+pad},Color(t.Handle),Px(3,t));
                if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetTooltip("%.2f",*value);
            }
            Label(d,{{r.Min.x,bottom},r.Max},label,t.Text,{.5f,1});
            return before!=*value;
        }
    }

    bool Knob(const char* label,float* v,float a,float b,float size,const Theme& t)
    {
        return Advanced::Level(label,v,a,b,size,true,t);
    }
    bool VerticalSlider(const char* label,float* v,float a,float b,float size,const Theme& t)
    {
        return Advanced::Level(label,v,a,b,size,false,t);
    }

    bool Checkbox(const char* label,bool* value,const Theme& t)
    {
        if (!value || ImGui::GetCurrentWindow()->SkipItems) return false;
        float side=ImMax(Px(20,t),ImGui::GetTextLineHeight());
        bool click=ImGui::InvisibleButton(label,{ImMin(Advanced::Width(),side+Px(9,t)+ImGui::CalcTextSize(label,nullptr,true).x),side},ImGuiButtonFlags_EnableNav);
        if (click) *value=!*value;
        if (!ImGui::IsItemVisible()) return click;
        auto r=Advanced::Bounds();
        float f=Animate(ImGui::GetItemID(),"check",*value?1.f:0.f,t,t.Animations.Toggle);
        auto* d=ImGui::GetWindowDrawList();
        Frame(d,{r.Min,r.Min+ImVec2(side,side)},Mix(ImGui::IsItemHovered()?t.Hover:t.Surface,t.Accent,f),
              Mix(t.Border,t.Accent,f),Px(Mono(t)?2:5,t),Px(Mono(t)?1:t.BorderSize,t));
        if (f>0)
        {
            auto a=r.Min+ImVec2(.2f,.5f)*side,b=r.Min+ImVec2(.43f,.73f)*side,c=r.Min+ImVec2(.81f,.28f)*side;
            d->AddLine(a,ImLerp(a,b,ImSaturate(f*3)),Color((Mono(t)||Ember(t)||Slate(t))?t.Window:t.Handle),Px(2,t));
            if (f>.33334f) d->AddLine(b,ImLerp(b,c,ImSaturate((f*3-1)*.5f)),Color((Mono(t)||Ember(t)||Slate(t))?t.Window:t.Handle),Px(2,t));
        }
        Label(d,{{r.Min.x+side+Px(9,t),r.Min.y},r.Max},label,t.Text,{0,.5f});
        return click;
    }
}

namespace Nova
{
    bool BeginContextMenu(const char* id,const Theme& t)
    {
        ImGui::PushStyleColor(ImGuiCol_PopupBg,t.Surface);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered,t.Hover);
        ImGui::PushStyleColor(ImGuiCol_Text,t.Text);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,Px(t.Rounding,t));
        if (ImGui::BeginPopupContextItem(id,ImGuiPopupFlags_MouseButtonRight)) return true;
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        return false;
    }
    void EndContextMenu()
    {
        ImGui::EndPopup();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
    }

    void Loading(Indicator kind,float size,const Theme& t)
    {
        if ((!std::isfinite(size) || size<=0) || ImGui::GetCurrentWindow()->SkipItems) return;
        float h=Px(size,t);
        ImGui::Dummy({kind==Indicator::Dots?2*h:h,h});
        if (!ImGui::IsItemVisible()) return;
        auto center=Advanced::Bounds().GetCenter();
        auto* d=ImGui::GetWindowDrawList();
        bool moving=AnimationsEnabled(t);
        float phase=moving?float(std::fmod(ImGui::GetTime(),1.0)*2*IM_PI):0.f;
        if (kind==Indicator::Spinner)
        {
            d->AddCircle(center,h*.4f,Color(t.Border),0,h*.12f);
            d->PathArcTo(center,h*.4f,phase,phase+4.2f);
            d->PathStroke(Color(t.Accent),h*.12f);
        }
        else for (int i=-1;i<=1;++i)
        {
            float wave=moving?.5f+.5f*std::sin(phase-i*1.6f):.8f;
            d->AddCircleFilled({center.x+i*h*.62f,center.y},h*(.12f+.09f*wave),Color(Mix(t.Muted,t.Accent,wave)));
        }
    }

    void Badge(const char* text,const ImVec4& color,const Theme& t)
    {
        if (!text || ImGui::GetCurrentWindow()->SkipItems) return;
        ImGui::Dummy(ImGui::CalcTextSize(text,nullptr,true)+Px(ImVec2(20,8),t));
        if (!ImGui::IsItemVisible()) return;
        auto r=Advanced::Bounds();
        auto* d=ImGui::GetWindowDrawList();
        if(!Mono(t)) d->AddRectFilled(r.Min,r.Max,Color(Mix(t.Surface,color,.15f)),ControlRadius(t,r));
        Label(d,r,text,color,{.5f,.5f});
    }

    bool BeginCollapsibleCard(const char* title,bool* open,float height,const Theme& t)
    {
        if (!open || (!std::isfinite(height) || height<=0) || ImGui::GetCurrentWindow()->SkipItems) return false;
        if (ImGui::InvisibleButton(title,{Advanced::Width(),ImGui::GetTextLineHeight()+Px(16,t)},ImGuiButtonFlags_EnableNav))
            *open=!*open;
        auto r=Advanced::Bounds();
        float f=Animate(ImGui::GetItemID(),"card-open",*open?1.f:0.f,t,t.Animations.TabContent);
        auto* d=ImGui::GetWindowDrawList();
        if (Slate(t)) Frame(d,r,t.TitleBar,t.Border,Px(t.Rounding,t),0);
        else if (Ember(t))
        {
            Frame(d,r,Mix(t.Window,t.Hover,.4f),t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
            d->AddRectFilled({r.Min.x,r.Min.y+Px(4,t)},{r.Min.x+Px(3,t),r.Max.y-Px(4,t)},Color(t.Accent),Px(1,t));
        }
        else if (Mono(t)) d->AddLine({r.Min.x,r.Max.y-1},{r.Max.x,r.Max.y-1},Color(t.Border));
        else if (Nebula(t)) FloatingFrame(d,r,ImGui::IsItemHovered()?t.Hover:t.Surface,t,Pill(r),ImGui::IsItemHovered()?.3f:0);
        else Frame(d,r,ImGui::IsItemHovered()?t.Hover:t.Surface,t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
        float angle=f*IM_PI*.5f;
        ImVec2 mid{r.Min.x+Px(17,t),r.GetCenter().y};
        ImVec2 axis=ImVec2(std::cos(angle),std::sin(angle))*Px(5,t),perp{-axis.y,axis.x};
        d->AddTriangleFilled(mid+axis,mid-axis+perp,mid-axis-perp,Color(t.Text));
        Label(d,{{r.Min.x+Px(34,t),r.Min.y},r.Max},title,t.Text,{0,.5f});
        if (f<=0) return false;
        ImGui::PushID(title);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,Px(t.Rounding,t));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,Px(ImVec2(10,8),t));
        ImGui::PushStyleColor(ImGuiCol_ChildBg,Mono(t)?ImVec4(0,0,0,0):Mix(t.Surface,t.Window,.35f));
        auto flags=f<1 ? ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoScrollbar : 0;
        if (ImGui::BeginChild("##body",{0,ImMax(1.f,Px(height,t)*f)},ImGuiChildFlags_AlwaysUseWindowPadding,flags))
            return true;
        EndCollapsibleCard();
        return false;
    }

    void EndCollapsibleCard()
    {
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(3);
        ImGui::PopID();
    }

    void MiniGraph(const char* id,const float* samples,int count,float minimum,float maximum,float height,const Theme& t)
    {
        if (!samples || count<2 || !Advanced::Valid(minimum,maximum) || (!std::isfinite(height) || height<=0) || ImGui::GetCurrentWindow()->SkipItems) return;
        ImGui::InvisibleButton(id,{Advanced::Width(),Px(height,t)});
        if (!ImGui::IsItemVisible()) return;
        auto r=Advanced::Bounds();
        auto* d=ImGui::GetWindowDrawList();
        Frame(d,r,t.Surface,t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
        r.Expand(-ImMin(Px(7,t),ImMin(r.GetWidth(),r.GetHeight())*.4f));
        for(int i=1;i<4;i++)
        {
            float y=r.Min.y+r.GetHeight()*i*.25f;
            d->AddLine({r.Min.x,y},{r.Max.x,y},Color(t.Border));
        }
        int run=0;
        auto flush=[&]() {
            if (run>1) d->PathStroke(Color(t.Accent),Px(2,t));
            else if (run) d->PathClear();
            run=0;
        };
        // Preserve peaks and troughs in time order when many samples share a pixel.
        const int columns=int(ImClamp(r.GetWidth(),1.f,16384.f));
        const int stride=1+(count-1)/columns;
        const double dx=double(r.GetWidth())/(count-1);
        auto emit=[&](int i) {
            float f=ImSaturate((samples[i]-minimum)/(maximum-minimum));
            ImVec2 point{r.Min.x+float(i*dx),r.Max.y-r.GetHeight()*f};
            d->PathLineTo(point);
            // Bound temporary tessellation buffers and join chunks at one vertex.
            if (++run==1024) { flush(); d->PathLineTo(point); run=1; }
        };
        for(int i=0;i<count;)
        {
            const int end=i+ImMin(stride,count-i);
            while(i<end)
            {
                if (!std::isfinite(samples[i])) { flush(); ++i; continue; }
                const int start=i;
                int lo=i, hi=i;
                while(++i<end && std::isfinite(samples[i]))
                {
                    if (samples[i]<samples[lo]) lo=i;
                    if (samples[i]>samples[hi]) hi=i;
                }
                emit(start);
                if (hi<lo) std::swap(lo,hi);
                if (lo>start && lo<i-1) emit(lo);
                if (hi>lo && hi<i-1) emit(hi);
                if (i-1>start) emit(i-1);
            }
        }
        flush();
        if (ImGui::IsItemHovered())
        {
            double fraction=ImSaturate((ImGui::GetIO().MousePos.x-r.Min.x)/r.GetWidth());
            int i=int(fraction*(count-1)+.5);
            if (std::isfinite(samples[i])) ImGui::SetTooltip("%.2f",samples[i]);
        }
    }
}
