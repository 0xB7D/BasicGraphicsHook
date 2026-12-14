#include "detail.hpp"
#include <cstdint>
#include <limits>
#include <type_traits>

namespace Nova
{
    using namespace Detail;

    namespace
    {
        float Finite(float n, float fallback)
        {
            return std::isfinite(n) ? n : fallback;
        }

        // All reveal widgets share the same clipping/animation policy. The body
        // is not interactive during transitions, and is omitted once collapsed.
        bool RevealHeader(const char* label, bool& open, bool enabled, const Theme& t, bool tree)
        {
            ImGui::BeginDisabled(!enabled);
            const float h=ImGui::GetTextLineHeight()+Px(tree?10:16,t);
            if(ImGui::InvisibleButton(label,{ImMax(1.f,ImGui::GetContentRegionAvail().x),h},ImGuiButtonFlags_EnableNav))
                open=!open;
            const ImGuiID id=ImGui::GetItemID();
            const auto r=ImRect(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
            const bool hover=ImGui::IsItemHovered();
            const float f=Animate(id,"reveal-header",open?1.f:0.f,t,t.Animations.TabContent);
            if(ImGui::IsItemVisible())
            {
                auto* d=ImGui::GetWindowDrawList();
                const auto fill=Mix(tree?t.Window:t.Surface,t.Hover,hover?.65f:open?.25f:0.f);
                if(tree)
                {
                    if(hover || open)
                        Frame(d,r,fill,t.Border,ControlRadius(t,r),0);
                }
                else if(Mono(t))
                    d->AddLine({r.Min.x,r.Max.y-1},{r.Max.x,r.Max.y-1},Color(t.Border));
                else if(Orbit(t))
                    FloatingFrame(d,r,fill,t,ControlRadius(t,r),open?.45f:hover?.25f:0.f);
                else Frame(d,r,fill,t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
                const ImVec2 center{r.Min.x+Px(14,t),r.GetCenter().y};
                const float theta=f*IM_PI*.5f;
                const ImVec2 v{std::cos(theta)*Px(4,t),std::sin(theta)*Px(4,t)};
                const ImVec2 w{-v.y*.75f,v.x*.75f};
                d->AddLine(center-v+w,center+v,Color(open?t.Accent:t.Muted),Px(1.7f,t));
                d->AddLine(center+v,center-v-w,Color(open?t.Accent:t.Muted),Px(1.7f,t));
                Label(d,{{r.Min.x+Px(27,t),r.Min.y},r.Max},label,t.Text,{0,.5f});
                ImGui::RenderNavCursor(r,id);
            }
            ImGui::EndDisabled();
            return true;
        }

        bool RevealBody(const char* label,bool open,float height,const Theme& t,bool tree,float indent)
        {
            const auto id=ImGui::GetItemID();
            const float f=Animate(id,"reveal-body",open?1.f:0.f,t,t.Animations.TabContent);
            if(f<=.001f || height<=0 || !std::isfinite(height)) return false;
            ImGui::PushID(label);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                Px(ImVec2(tree?ImMax(0.f,Finite(indent,14)):10,tree?2:8),t));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,Px(t.Rounding,t));
            ImGui::PushStyleColor(ImGuiCol_ChildBg,tree||Mono(t)?ImVec4(0,0,0,0):Mix(t.Window,t.Surface,.45f));
            ImGuiWindowFlags flags=ImGuiWindowFlags_NoSavedSettings;
            if(f<.999f || !open) flags|=ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoScrollbar;
            const bool visible=ImGui::BeginChild("##body",{0,ImMax(1.f,Px(height,t)*f)},
                ImGuiChildFlags_AlwaysUseWindowPadding,flags);
            if(visible) return true;
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar(3);
            ImGui::PopID();
            return false;
        }

        void EndReveal()
        {
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar(3);
            ImGui::PopID();
        }
    }

    bool SplitPanel(const char* id,float* ratio,const std::function<void()>& first,
                    const std::function<void()>& second,const SplitOptions& o,const Theme& t)
    {
        if(!id || !ratio || ImGui::GetCurrentWindow()->SkipItems) return false;
        const float initial=*ratio;
        const bool horizontal=o.Axis==SplitAxis::Horizontal;
        auto avail=ImGui::GetContentRegionAvail();
        ImVec2 size{Finite(o.Size.x,0)>0?Px(o.Size.x,t):avail.x,Finite(o.Size.y,0)>0?Px(o.Size.y,t):avail.y};
        size.x=ImMax(3.f,size.x);
        size.y=ImMax(3.f,size.y);
        const float span=horizontal?size.x:size.y;
        const float divider=ImClamp(Px(ImMax(2.f,Finite(o.DividerSize,8)),t),1.f,span-2.f);
        const float usable=span-divider;
        float minA=ImMax(1.f,Px(ImMax(0.f,Finite(o.MinimumFirst,80)),t));
        float minB=ImMax(1.f,Px(ImMax(0.f,Finite(o.MinimumSecond,80)),t));
        if(minA+minB>usable)
        {
            const float scale=usable/(minA+minB);
            minA*=scale; minB*=scale;
        }
        const float low=minA/usable,high=ImMax(low,1.f-minB/usable);
        *ratio=ImClamp(Finite(*ratio,.5f),low,high);
        const auto origin=ImGui::GetCursorScreenPos();
        auto axis=[&](float v){return horizontal?ImVec2(v,0):ImVec2(0,v);};
        auto splitterSize=horizontal?ImVec2(divider,size.y):ImVec2(size.x,divider);
        ImGui::PushID(id);
        ImGui::BeginGroup();
        // Submit splitter first so a drag can resize both panels in this frame.
        ImGui::SetCursorScreenPos(origin+axis(usable*(*ratio)));
        ImGui::InvisibleButton("##splitter",splitterSize,ImGuiButtonFlags_EnableNav);
        const bool active=ImGui::IsItemActive(), hovered=ImGui::IsItemHovered();
        if(active && ImGui::IsMouseDragging(ImGuiMouseButton_Left,0.f))
        {
            const auto delta=ImGui::GetIO().MouseDelta;
            *ratio=ImClamp(*ratio+(horizontal?delta.x:delta.y)/usable,low,high);
        }
        if(ImGui::IsItemFocused())
        {
            const auto back=horizontal?ImGuiKey_LeftArrow:ImGuiKey_UpArrow;
            const auto forward=horizontal?ImGuiKey_RightArrow:ImGuiKey_DownArrow;
            if(ImGui::IsKeyPressed(back)) *ratio=ImClamp(*ratio-Px(8,t)/usable,low,high);
            if(ImGui::IsKeyPressed(forward)) *ratio=ImClamp(*ratio+Px(8,t)/usable,low,high);
        }
        if(hovered || active)
            ImGui::SetMouseCursor(horizontal?ImGuiMouseCursor_ResizeEW:ImGuiMouseCursor_ResizeNS);
        const float a=usable*(*ratio),b=usable-a;
        const auto p=origin+axis(a);
        auto* d=ImGui::GetWindowDrawList();
        auto col=Mix(t.Border,t.Accent,active?1.f:hovered?.75f:0.f);
        const auto center=p+splitterSize*.5f;
        const float grip=ImMin(Px(24,t),(horizontal?size.y:size.x)*.6f);
        const float thickness=Px(active||hovered?3:2,t);
        if(horizontal)
            d->AddRectFilled({center.x-thickness*.5f,center.y-grip*.5f},{center.x+thickness*.5f,center.y+grip*.5f},Color(col),thickness*.5f);
        else
            d->AddRectFilled({center.x-grip*.5f,center.y-thickness*.5f},{center.x+grip*.5f,center.y+thickness*.5f},Color(col),thickness*.5f);
        const ImGuiChildFlags flags=ImGuiChildFlags_AlwaysUseWindowPadding | (o.Borders?ImGuiChildFlags_Borders:0);
        auto pane=[&](const char* name,ImVec2 pos,ImVec2 extent,const std::function<void()>& content)
        {
            ImGui::SetCursorScreenPos(pos);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,Px(ImVec2(10,10),t));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,Px(t.Rounding,t));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize,Px(t.BorderSize,t));
            ImGui::PushStyleColor(ImGuiCol_ChildBg,o.Borders?Mix(t.Window,t.Surface,.36f):ImVec4(0,0,0,0));
            ImGui::PushStyleColor(ImGuiCol_Border,t.Border);
            const bool visible=ImGui::BeginChild(name,extent,flags,ImGuiWindowFlags_NoSavedSettings);
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(3);
            if(visible && content) content();
            ImGui::EndChild();
        };
        pane("##first",origin,horizontal?ImVec2(a,size.y):ImVec2(size.x,a),first);
        pane("##second",origin+axis(a+divider),horizontal?ImVec2(b,size.y):ImVec2(size.x,b),second);
        // Reserve the entire split as one parent item and advance to its end.
        ImGui::SetCursorScreenPos(origin);
        ImGui::Dummy(size);
        ImGui::EndGroup();
        ImGui::PopID();
        return initial!=*ratio;
    }

    bool BeginTreeNode(const char* label,bool* open,const TreeOptions& o,const Theme& t)
    {
        if(!label || !open || ImGui::GetCurrentWindow()->SkipItems || !std::isfinite(o.Height) || o.Height<=0) return false;
        RevealHeader(label,*open,o.Enabled,t,true);
        return RevealBody(label,*open,o.Height,t,true,o.Indent);
    }

    void EndTreeNode() { EndReveal(); }

    bool TreeLeaf(const char* label,bool selected,const Theme& t)
    {
        if(!label || ImGui::GetCurrentWindow()->SkipItems) return false;
        const bool pressed=ImGui::InvisibleButton(label,{ImMax(1.f,ImGui::GetContentRegionAvail().x),
            ImGui::GetTextLineHeight()+Px(8,t)},ImGuiButtonFlags_EnableNav);
        const ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        if(ImGui::IsItemVisible())
        {
            auto* d=ImGui::GetWindowDrawList();
            if(selected||ImGui::IsItemHovered())
                Frame(d,r,selected?t.TabSelected:t.Hover,t.Border,ControlRadius(t,r),0);
            const ImVec2 center{r.Min.x+Px(13,t),r.GetCenter().y};
            d->AddCircleFilled(center,Px(2.5f,t),Color(selected?t.Accent:t.Muted));
            Label(d,{{r.Min.x+Px(25,t),r.Min.y},r.Max},label,selected?t.Accent:t.Text,{0,.5f});
            ImGui::RenderNavCursor(r,ImGui::GetItemID());
        }
        return pressed;
    }

    bool BeginAccordionItem(const char* label,int index,int* active,const AccordionOptions& o,const Theme& t)
    {
        if(!label || !active || index<0 || ImGui::GetCurrentWindow()->SkipItems || !std::isfinite(o.Height) || o.Height<=0) return false;
        ImGui::PushID(index);
        bool open=*active==index;
        const bool before=open;
        RevealHeader(label,open,o.Enabled,t,false);
        if(open!=before) *active=open?index:-1;
        if(RevealBody(label,open,o.Height,t,false,0)) return true;
        ImGui::PopID();
        return false;
    }

    void EndAccordionItem() { EndReveal(); ImGui::PopID(); }

    bool BeginDataTable(const char* id,const DataColumn* columns,int count,const DataTableOptions& o,const Theme& t)
    {
        if(!id || !columns || count<=0 || count>IMGUI_TABLE_MAX_COLUMNS || ImGui::GetCurrentWindow()->SkipItems) return false;
        ImGuiTableFlags flags=ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_BordersInnerH|ImGuiTableFlags_NoSavedSettings;
        if(o.Sortable) flags|=ImGuiTableFlags_Sortable;
        if(o.Resizable) flags|=ImGuiTableFlags_Resizable;
        if(o.Striped) flags|=ImGuiTableFlags_RowBg;
        const float h=ImMax(0.f,Px(Finite(o.Height,0),t));
        if(h>0) flags|=ImGuiTableFlags_ScrollY;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,Px(ImVec2(9,7),t));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg,Mix(t.Surface,t.TitleBar,.4f));
        ImGui::PushStyleColor(ImGuiCol_TableBorderStrong,t.Border);
        ImGui::PushStyleColor(ImGuiCol_TableBorderLight,Mix(t.Window,t.Border,.55f));
        ImGui::PushStyleColor(ImGuiCol_TableRowBg,Mix(t.Window,t.Surface,.25f));
        ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt,Mix(t.Window,t.Surface,.52f));
        if(!ImGui::BeginTable(id,count,flags,{0,h}))
        {
            ImGui::PopStyleColor(5);
            ImGui::PopStyleVar();
            return false;
        }
        bool defaultSort=false;
        for(int i=0;i<count;++i)
        {
            const float width=ImMax(0.f,Finite(columns[i].Width,0));
            ImGuiTableColumnFlags c=width>0?ImGuiTableColumnFlags_WidthFixed:ImGuiTableColumnFlags_WidthStretch;
            if(!columns[i].Sortable) c|=ImGuiTableColumnFlags_NoSort;
            else if(o.Sortable && !defaultSort) { c|=ImGuiTableColumnFlags_DefaultSort; defaultSort=true; }
            ImGui::TableSetupColumn(columns[i].Label?columns[i].Label:"",c,width>0?Px(width,t):0.f);
        }
        if(h>0 && o.FreezeHeader) ImGui::TableSetupScrollFreeze(0,1);
        ImGui::TableHeadersRow();
        return true;
    }
    DataTableSort GetDataTableSort(bool acknowledge)
    {
        DataTableSort result;
        if(!GImGui || !GImGui->CurrentTable) return result;
        if(auto* specs=ImGui::TableGetSortSpecs())
        {
            result.Changed=specs->SpecsDirty;
            if(specs->SpecsCount>0)
            {
                result.Column=specs->Specs[0].ColumnIndex;
                result.Descending=specs->Specs[0].SortDirection==ImGuiSortDirection_Descending;
            }
            if(acknowledge) specs->SpecsDirty=false;
        }
        return result;
    }
    void DataTableNextRow() { ImGui::TableNextRow(); }
    bool DataTableNextColumn() { return ImGui::TableNextColumn(); }
    void EndDataTable()
    {
        ImGui::EndTable();
        ImGui::PopStyleColor(5);
        ImGui::PopStyleVar();
    }

    namespace
    {
        template<typename T>
        bool Stepper(const char* label,T* value,T minimum,T maximum,T step,const StepperOptions& o,const Theme& t)
        {
            if(!label || !value || !std::isfinite(double(minimum)) || !std::isfinite(double(maximum)) ||
               !std::isfinite(double(step)) || step<=0 || minimum>maximum || ImGui::GetCurrentWindow()->SkipItems) return false;
            const T initial=*value;
            if(!std::isfinite(double(*value))) *value=minimum;
            *value=ImClamp(*value,minimum,maximum);
            ImGui::PushID(label);
            ImGui::BeginGroup();
            ImGui::BeginDisabled(!o.Enabled);
            if(o.ShowLabel) ImGui::TextUnformatted(label,ImGui::FindRenderedTextEnd(label));
            const float width=ImMax(3.f,o.Width>0 && std::isfinite(o.Width)?Px(o.Width,t):ImGui::GetContentRegionAvail().x);
            const float gap=ImMin(Px(4,t),width*.08f),h=ImMax(Px(34,t),ImGui::GetTextLineHeight()+Px(16,t));
            const float button=ImMin(h,width*.23f);
            const float input=ImMax(1.f,width-2*button-2*gap);
            auto adjust=[&](int direction)
            {
                const double next=double(*value)+double(step)*direction;
                *value=T(ImClamp(next,double(minimum),double(maximum)));
            };
            ButtonOptions opt; opt.Size={button/ImMax(.1f,t.Scale),h/ImMax(.1f,t.Scale)};
            ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat,true);
            if(Button("-##minus",opt,t)) adjust(-1);
            ImGui::PopItemFlag();
            ImGui::SameLine(0,gap);
            ImGui::SetNextItemWidth(input);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(Px(8,t),(h-ImGui::GetFontSize())*.5f));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,Px(t.Rounding,t));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,Px(t.BorderSize,t));
            ImGui::PushStyleColor(ImGuiCol_FrameBg,t.Surface);
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,t.Hover);
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive,t.Pressed);
            ImGui::PushStyleColor(ImGuiCol_Border,t.Border);
            ImGui::PushStyleColor(ImGuiCol_Text,t.Text);
            T next=*value;
            constexpr bool integer=std::is_same_v<T,int>;
            if(ImGui::InputScalar("##value",integer?ImGuiDataType_S32:ImGuiDataType_Float,&next,nullptr,nullptr,
                integer?"%d":(o.FloatFormat?o.FloatFormat:"%.3f"),ImGuiInputTextFlags_EnterReturnsTrue))
            {
                if(std::isfinite(double(next))) *value=ImClamp(next,minimum,maximum);
            }
            ImGui::PopStyleColor(5);
            ImGui::PopStyleVar(3);
            ImGui::SameLine(0,gap);
            ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat,true);
            if(Button("+##plus",opt,t)) adjust(1);
            ImGui::PopItemFlag();
            ImGui::EndDisabled();
            ImGui::EndGroup();
            ImGui::PopID();
            return initial!=*value;
        }
    }
    bool StepperFloat(const char* label,float* value,float min,float max,float step,const StepperOptions& o,const Theme& t)
    { return Stepper(label,value,min,max,step,o,t); }
    bool StepperInt(const char* label,int* value,int min,int max,int step,const StepperOptions& o,const Theme& t)
    { return Stepper(label,value,min,max,step,o,t); }
}
