#include "detail.hpp"
#include <cstdio>
#include <cstring>

namespace Nova
{
    using namespace Detail;
    namespace
    {
        // Unlike Button, this renders caller strings literally, including ##.
        bool Cell(const char* id,const char* text,ImVec2 size,const Theme& t,bool selected=false,bool enabled=true,bool removable=false,bool inert=false)
        {
            ImGui::BeginDisabled(!enabled);
            bool pressed=false;
            if(inert) ImGui::Dummy(size);
            else pressed=ImGui::InvisibleButton(id,size,ImGuiButtonFlags_EnableNav);
            const ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
            if(ImGui::IsItemVisible())
            {
                auto* d=ImGui::GetWindowDrawList();
                const bool hover=ImGui::IsItemHovered(), focus=ImGui::IsItemFocused();
                const auto tint=selected?Mix(t.Surface,t.Accent,.24f):hover? t.Hover:t.Surface;
                FloatingFrame(d,r,tint,t,ControlRadius(t,r),selected||hover?.7f:0.f);
                if(focus) d->AddRect(r.Min,r.Max,Color(t.Accent),Px(t.Rounding,t),0,Px(1,t));
                const float end=removable?Px(20,t):Px(4,t);
                const ImVec4 col=selected?Mix(t.Text,t.Accent,.35f):t.Text;
                const float textW=text?ImGui::CalcTextSize(text).x:0;
                const ImVec2 p(removable?r.Min.x+Px(5,t):r.Min.x+ImMax(Px(4,t),(r.GetWidth()-textW)*.5f),r.GetCenter().y-ImGui::GetTextLineHeight()*.5f);
                const ImVec4 clip(r.Min.x,r.Min.y,r.Max.x-end,r.Max.y);
                if(text && clip.z>p.x) d->AddText(nullptr,0,p,Color(col),text,nullptr,0,&clip);
                if(removable)
                {
                    const ImVec2 c(r.Max.x-Px(10,t),r.GetCenter().y);
                    const ImVec2 a(Px(3,t),Px(3,t));
                    d->AddLine(c-a,c+a,Color(t.Muted),Px(1.3f,t));
                    d->AddLine(c+ImVec2(-a.x,a.y),c+ImVec2(a.x,-a.y),Color(t.Muted),Px(1.3f,t));
                }
            }
            ImGui::EndDisabled();
            return pressed;
        }
        void Heading(const char* label)
        {
            const char* end=ImGui::FindRenderedTextEnd(label);
            if(end!=label) ImGui::TextUnformatted(label,end);
        }
    }

    int Breadcrumbs(const char* id,const char* const* items,int count,const Theme& t)
    {
        if(!id||!items||count<=0||ImGui::GetCurrentWindow()->SkipItems) return -1;
        ImGui::PushID(id);
        const float h=ImMax(Px(28,t),ImGui::GetTextLineHeight()+Px(10,t));
        const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x);
        const float gap=Px(4,t), arrow=Px(12,t);
        int clicked=-1;
        float used=0;
        for(int i=0;i<count;++i)
        {
            const char* name=items[i]?items[i]:"";
            const float natural=ImGui::CalcTextSize(name).x+Px(14,t);
            const float w=ImMax(1.f,ImMin(width,natural));
            if(i && used+w+arrow+2*gap<=width)
            {
                ImGui::SameLine(0,gap);
                ImGui::Dummy({arrow,h});
                const auto c=(ImGui::GetItemRectMin()+ImGui::GetItemRectMax())*.5f;
                auto* d=ImGui::GetWindowDrawList();
                d->AddLine(c+ImVec2(-Px(2,t),-Px(4,t)),c+ImVec2(Px(2,t),0),Color(t.Muted),Px(1.2f,t));
                d->AddLine(c+ImVec2(Px(2,t),0),c+ImVec2(-Px(2,t),Px(4,t)),Color(t.Muted),Px(1.2f,t));
                ImGui::SameLine(0,gap);
                used+=arrow+2*gap;
            }
            else used=0;
            ImGui::PushID(i);
            if(Cell("##crumb",name,{w,h},t,i==count-1,true,false,i==count-1)) clicked=i;
            if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s",name);
            ImGui::PopID();
            used+=w;
        }
        ImGui::PopID();
        return clicked;
    }

    void StatusBar(const char* status,const char* detail,StatusTone tone,const Theme& t)
    {
        if(ImGui::GetCurrentWindow()->SkipItems) return;
        const float h=ImMax(Px(30,t),ImGui::GetTextLineHeight()+Px(12,t));
        const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x);
        ImGui::Dummy({width,h});
        if(!ImGui::IsItemVisible()) return;
        const ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        auto* d=ImGui::GetWindowDrawList();
        Frame(d,r,t.TitleBar,t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
        ImVec4 color=t.Muted;
        if(tone==StatusTone::Success) color={.35f,.83f,.59f,1};
        else if(tone==StatusTone::Warning) color={.99f,.72f,.30f,1};
        else if(tone==StatusTone::Error) color={.95f,.38f,.43f,1};
        const float px=Px(10,t), split=r.Min.x+width*.52f;
        d->AddCircleFilled({r.Min.x+px,r.GetCenter().y},Px(3.5f,t),Color(color));
        Label(d,{{r.Min.x+2*px,r.Min.y},{detail&&*detail?split-Px(3,t):r.Max.x-px,r.Max.y}},status,t.Text,{0,.5f});
        if(detail&&*detail) Label(d,{{split,r.Min.y},{r.Max.x-px,r.Max.y}},detail,t.Muted,{1,.5f});
    }

    bool TagInput(const char* label,std::vector<std::string>& tags,TagInputState& state,const TagInputOptions& o,const Theme& t)
    {
        if(!label||ImGui::GetCurrentWindow()->SkipItems) return false;
        ImGui::PushID(label);
        ImGui::BeginDisabled(!o.Enabled);
        Heading(label);
        const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x);
        const float h=ImMax(Px(27,t),ImGui::GetTextLineHeight()+Px(8,t)), gap=Px(5,t);
        float used=0; int remove=-1;
        for(std::size_t i=0;i<tags.size();++i)
        {
            const float w=ImMin(width,ImGui::CalcTextSize(tags[i].c_str()).x+Px(29,t));
            if(i&&used+gap+w<=width) { ImGui::SameLine(0,gap); used+=gap; }
            else used=0;
            ImGui::PushID(static_cast<int>(i));
            if(Cell("##tag",tags[i].c_str(),{w,h},t,true,true,true)) remove=static_cast<int>(i);
            if(ImGui::IsItemHovered()) ImGui::SetTooltip("Remove %s",tags[i].c_str());
            ImGui::PopID();
            used+=w;
        }
        bool changed=remove>=0;
        if(changed) tags.erase(tags.begin()+remove);
        const bool room=o.MaxTags>0&&tags.size()<static_cast<std::size_t>(o.MaxTags);
        ImGui::BeginDisabled(!room);
        state.Draft[sizeof state.Draft-1]=0;
        TextBoxOptions input;
        input.ShowLabel=false; input.Placeholder=o.Placeholder; input.Flags=ImGuiInputTextFlags_EnterReturnsTrue;
        const bool side=width>=Px(125,t);
        input.Width=side?(width-Px(42,t)-ImGui::GetStyle().ItemSpacing.x)/ImMax(.1f,t.Scale):0;
        const bool enter=TextBox("##draft",state.Draft,sizeof state.Draft,input,t);
        if(side) ImGui::SameLine();
        ButtonOptions add; add.Size={42,34};
        const bool plus=Button("+##add",add,t);
        if(room&&o.Enabled&&(enter||plus))
        {
            std::string tag(state.Draft);
            const auto first=tag.find_first_not_of(" \t\r\n");
            if(first!=std::string::npos)
            {
                tag=tag.substr(first,tag.find_last_not_of(" \t\r\n")-first+1);
                if(std::find(tags.begin(),tags.end(),tag)==tags.end())
                { tags.push_back(std::move(tag)); state.Draft[0]=0; changed=true; }
            }
        }
        ImGui::EndDisabled();
        ImGui::EndDisabled();
        ImGui::PopID();
        return changed;
    }

    bool RadioButton(const char* label,int* value,int choice,bool enabled,const Theme& t)
    {
        if(!label||!value||ImGui::GetCurrentWindow()->SkipItems) return false;
        ImGui::BeginDisabled(!enabled);
        const auto text=ImGui::CalcTextSize(label,nullptr,true);
        const float diameter=Px(18,t), h=ImMax(diameter,text.y)+Px(8,t);
        const float width=ImMax(1.f,ImMin(ImGui::GetContentRegionAvail().x,diameter+Px(10,t)+text.x));
        const bool pressed=ImGui::InvisibleButton(label,{width,h},ImGuiButtonFlags_EnableNav);
        const bool changed=pressed&&*value!=choice;
        if(changed) *value=choice;
        if(ImGui::IsItemVisible())
        {
            const ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
            const float f=Animate(ImGui::GetItemID(),"radio",*value==choice?1.f:0.f,t,t.Animations.Toggle);
            auto* d=ImGui::GetWindowDrawList();
            const auto c=ImVec2(r.Min.x+diameter*.5f,r.GetCenter().y);
            d->AddCircleFilled(c,diameter*.5f,ImGui::IsItemHovered()?Color(t.Hover):Color(t.Surface));
            d->AddCircle(c,diameter*.5f-Px(.5f,t),Color(Mix(t.Muted,t.Accent,f)),0,Px(1.4f,t));
            if(f>.001f) d->AddCircleFilled(c,diameter*.27f*f,Color(t.Accent));
            Label(d,{{r.Min.x+diameter+Px(8,t),r.Min.y},r.Max},label,t.Text,{0,.5f});
            if(ImGui::IsItemFocused()) d->AddRect(r.Min,r.Max,Color(t.Accent),Px(t.Rounding,t),0,Px(1,t));
        }
        ImGui::EndDisabled();
        return changed;
    }

    bool RadioGroup(const char* id,const char* const* labels,int count,int* selected,bool horizontal,const Theme& t)
    {
        if(!id||!labels||!selected||count<=0||ImGui::GetCurrentWindow()->SkipItems) return false;
        ImGui::PushID(id);
        bool changed=false;
        const float right=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x;
        bool previous=false;
        for(int i=0;i<count;++i)
        {
            if(!labels[i]) continue;
            const float need=ImGui::CalcTextSize(labels[i],nullptr,true).x+Px(28,t);
            if(horizontal&&previous&&ImGui::GetItemRectMax().x+ImGui::GetStyle().ItemSpacing.x+need<=right)
                ImGui::SameLine();
            ImGui::PushID(i);
            changed|=RadioButton(labels[i],selected,i,true,t);
            previous=true;
            ImGui::PopID();
        }
        ImGui::PopID();
        return changed;
    }

    int DaysInMonth(int year,int month)
    {
        if(year<1||year>9999||month<1||month>12) return 0;
        constexpr int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
        return days[month-1]+(month==2&&year%4==0&&(year%100!=0||year%400==0)?1:0);
    }
    bool IsValidDate(CivilDate d) { return d.Day>=1&&d.Day<=DaysInMonth(d.Year,d.Month); }
    int Weekday(CivilDate d)
    {
        if(!IsValidDate(d)) return -1;
        const int y=d.Year-1;
        int day=365*y+y/4-y/100+y/400+d.Day-1;
        for(int m=1;m<d.Month;++m) day+=DaysInMonth(d.Year,m);
        return day%7; // Gregorian 0001-01-01 was Monday.
    }

    bool DatePicker(const char* label,CivilDate* value,DatePickerState& s,const Theme& t)
    {
        if(!label||!value||ImGui::GetCurrentWindow()->SkipItems) return false;
        ImGui::PushID(label);
        Heading(label);
        const bool valid=IsValidDate(*value);
        char date[48];
        if(valid) std::snprintf(date,sizeof date,"%04d-%02d-%02d   %s",value->Year,value->Month,value->Day,s.Expanded?"-":"+");
        else std::snprintf(date,sizeof date,"Select date   %s",s.Expanded?"-":"+");
        ButtonOptions field; field.Size={-1,34};
        const std::string fieldLabel=std::string(date)+"###date";
        if(Button(fieldLabel.c_str(),field,t))
        {
            s.Expanded=!s.Expanded;
            if(s.Expanded) { s.Year=valid?value->Year:2026; s.Month=valid?value->Month:1; }
        }
        bool changed=false;
        if(s.Expanded)
        {
            if(!DaysInMonth(s.Year,s.Month)) { s.Year=valid?value->Year:2026; s.Month=valid?value->Month:1; }
            const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x);
            const float gap=ImMin(Px(4,t),width/28.f);
            const float cell=ImMax(1.f,(width-gap*6)/7.f);
            const float h=ImMax(Px(27,t),ImGui::GetTextLineHeight()+Px(6,t));
            const float side=cell;
            constexpr const char* months[]={"January","February","March","April","May","June","July","August","September","October","November","December"};
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{gap,gap});
            if(Cell("##prev","<",{side,h},t,false,s.Year>1||s.Month>1))
            { if(ImGui::GetIO().KeyShift) s.Year=ImMax(1,s.Year-1);
              else if(--s.Month<1){s.Month=12;--s.Year;} }
            ImGui::SetItemTooltip("Previous month (Shift: year)");
            ImGui::SameLine(0,gap);
            ImGui::Dummy({ImMax(1.f,width-2*(side+gap)),h});
            const ImRect titleRect(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
            ImGui::SameLine(0,gap);
            if(Cell("##next",">",{side,h},t,false,s.Year<9999||s.Month<12))
            { if(ImGui::GetIO().KeyShift) s.Year=ImMin(9999,s.Year+1);
              else if(++s.Month>12){s.Month=1;++s.Year;} }
            ImGui::SetItemTooltip("Next month (Shift: year)");
            char title[32]; std::snprintf(title,sizeof title,"%s %04d",months[s.Month-1],s.Year);
            Label(ImGui::GetWindowDrawList(),titleRect,title,t.Text,{.5f,.5f});
            constexpr const char* weekdays[]={"Mo","Tu","We","Th","Fr","Sa","Su"};
            for(int i=0;i<7;++i)
            {
                if(i) ImGui::SameLine(0,gap);
                ImGui::Dummy({cell,ImGui::GetTextLineHeight()+Px(4,t)});
                Label(ImGui::GetWindowDrawList(),{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},weekdays[i],t.Muted,{.5f,.5f});
            }
            const int start=Weekday({s.Year,s.Month,1}), days=DaysInMonth(s.Year,s.Month);
            for(int i=0;i<((start+days+6)/7)*7;++i)
            {
                if(i%7) ImGui::SameLine(0,gap);
                const int day=i-start+1;
                if(day<1||day>days) { ImGui::Dummy({cell,h}); continue; }
                char num[16]; std::snprintf(num,sizeof num,"%d",day);
                ImGui::PushID(day);
                const bool current=valid&&value->Year==s.Year&&value->Month==s.Month&&value->Day==day;
                if(Cell("##day",num,{cell,h},t,current))
                { changed=!current; *value={s.Year,s.Month,day}; s.Expanded=false; }
                ImGui::PopID();
            }
            ImGui::PopStyleVar();
        }
        ImGui::PopID();
        return changed;
    }

    bool TimePicker(const char* label,CivilTime* value,const Theme& t)
    {
        if(!label||!value||ImGui::GetCurrentWindow()->SkipItems) return false;
        ImGui::PushID(label);
        Heading(label);
        const float width=ImGui::GetContentRegionAvail().x;
        StepperOptions o; o.ShowLabel=true;
        const bool side=width>=Px(270,t);
        if(side) o.Width=(width-ImGui::GetStyle().ItemSpacing.x)/2/ImMax(.1f,t.Scale);
        const bool hours=StepperInt("Hour",&value->Hour,0,23,1,o,t);
        if(side)
        {
            ImGui::SameLine();
            // Steppers are groups whose baseline comes from the numeric field.
            // Reset it so the two group headings share the same top edge.
            ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset=0;
        }
        const bool minutes=StepperInt("Minute",&value->Minute,0,59,1,o,t);
        ImGui::PopID();
        return hours||minutes;
    }
}
