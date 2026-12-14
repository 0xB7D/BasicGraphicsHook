#include "detail.hpp"
#include <cstdio>
#include <cstring>
#include <limits>

namespace Nova
{
    using namespace Detail;

    namespace
    {
        ImVec4 SeriesColor(const ChartSeries& series,int i,const Theme& t)
        {
            if(series.Color.w>0 && std::isfinite(series.Color.x) && std::isfinite(series.Color.y) &&
               std::isfinite(series.Color.z) && std::isfinite(series.Color.w))
                return series.Color;
            if(i==0) return t.Accent;
            const ImVec4 colors[]={{.35f,.78f,.60f,1},{.96f,.66f,.32f,1},{.76f,.58f,.96f,1},
                                  {.94f,.43f,.52f,1},{.49f,.74f,.95f,1},{.76f,.83f,.43f,1}};
            return Mix(colors[(i-1)%6],t.Handle,.12f);
        }
        bool Finite(ImVec2 p) { return std::isfinite(p.x)&&std::isfinite(p.y); }
    }

    ChartResult Chart(const char* label,const ChartSeries* series,int seriesCount,int sampleCount,
                      const ChartOptions& o,const Theme& t,const char* const* sampleLabels)
    {
        ChartResult result;
        if(!label || !series || seriesCount<=0 || seriesCount>16 || sampleCount<=0 ||
           ImGui::GetCurrentWindow()->SkipItems || !std::isfinite(o.Height) || o.Height<=0) return result;
        double low=o.Minimum, high=o.Maximum;
        if(o.AutoRange)
        {
            low=std::numeric_limits<double>::infinity();
            high=-low;
            for(int s=0;s<seriesCount;++s)
                if(series[s].Values)
                    for(int i=0;i<sampleCount;++i)
                    {
                        const double v=series[s].Values[i];
                        if(std::isfinite(v)) { low=std::min(low,v); high=std::max(high,v); }
                    }
            if(!std::isfinite(low)||!std::isfinite(high)) { low=0; high=1; }
            if(o.Kind==ChartKind::Bars || o.Kind==ChartKind::Area)
            { low=std::min(0.,low); high=std::max(0.,high); }
            if(low==high)
            {
                const double pad=std::max(1.,std::abs(low)*.05);
                low-=pad; high+=pad;
            }
        }
        if(!std::isfinite(low)||!std::isfinite(high)||!(high>low)) { low=0; high=1; }
        const double maxFloat=std::numeric_limits<float>::max();
        result.Minimum=float(std::max(-maxFloat,low)); result.Maximum=float(std::min(maxFloat,high));
        low=result.Minimum; high=result.Maximum;
        if(!(high>low)) { low=0; high=1; result.Minimum=0; result.Maximum=1; }
        const double span=high-low;
        ImGui::PushID(label);
        if(ImGui::FindRenderedTextEnd(label)!=label)
            ImGui::TextUnformatted(label,ImGui::FindRenderedTextEnd(label));
        const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x);
        const float height=ImMax(Px(90,t),Px(o.Height,t));
        ImGui::InvisibleButton("##chart",{width,height});
        const ImRect bounds(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        const bool clicked=ImGui::IsItemClicked();
        if(!ImGui::IsItemVisible()) { ImGui::PopID(); return result; }
        auto* d=ImGui::GetWindowDrawList();
        Frame(d,bounds,Mix(t.Window,t.Surface,.32f),t.Border,Px(t.Rounding,t),Px(t.BorderSize,t));
        const float font=ImGui::GetTextLineHeight();
        const float axisWidth=ImMin(Px(64,t),width*.27f);
        const float top=Px(10,t)+(o.Legend?font+Px(8,t):0);
        const ImRect plot(bounds.Min+ImVec2(axisWidth,top),bounds.Max-ImVec2(Px(12,t),font+Px(12,t)));
        if(plot.GetWidth()<2 || plot.GetHeight()<2) { ImGui::PopID(); return result; }
        if(o.Legend)
        {
            float x=plot.Min.x;
            const float y=bounds.Min.y+Px(8,t);
            d->PushClipRect(bounds.Min,bounds.Max,true);
            for(int s=0;s<seriesCount && x<plot.Max.x;++s)
            {
                const char* name=series[s].Label?series[s].Label:"";
                const float w=ImGui::CalcTextSize(name).x;
                const auto color=Color(SeriesColor(series[s],s,t));
                d->AddRectFilled({x,y+font*.3f},{x+Px(9,t),y+font*.7f},color,Px(1,t));
                d->AddText({x+Px(14,t),y},Color(t.Muted),name);
                x+=Px(25,t)+w;
            }
            d->PopClipRect();
        }
        auto yOf=[&](double v){return plot.Max.y-float(std::clamp((v-low)/span,0.,1.))*plot.GetHeight();};
        const bool bars=o.Kind==ChartKind::Bars;
        const float slot=plot.GetWidth()/sampleCount;
        auto xOf=[&](int i){return bars || sampleCount==1 ?plot.Min.x+slot*(i+.5f):
                                     plot.Min.x+plot.GetWidth()*float(i)/float(sampleCount-1);};
        for(int tick=0;tick<=4;++tick)
        {
            const float y=plot.Max.y-plot.GetHeight()*tick*.25f;
            char text[32]; std::snprintf(text,sizeof text,"%.4g",low+span*tick*.25);
            Label(d,{{bounds.Min.x+Px(3,t),y-font*.5f},{plot.Min.x-Px(6,t),y+font*.5f}},
                text,t.Muted,{1,.5f});
            d->AddLine({plot.Min.x,y},{plot.Max.x,y},Color(Mix(t.Window,t.Border,.65f)));
        }
        const float baseline=yOf(0);
        // Keep draw cost bounded by the plot width when displaying very large series.
        const int stride=ImMax(1,1+(sampleCount-1)/ImMax(1,int(ImClamp(plot.GetWidth()*2.f,1.f,4096.f))));
        d->PushClipRect(plot.Min,plot.Max,true);
        for(int s=0;s<seriesCount;++s)
        {
            const auto* values=series[s].Values;
            if(!values) continue;
            const auto color=SeriesColor(series[s],s,t);
            if(bars)
            {
                const float group=ImMax(1.f,slot*stride*.74f);
                const float bar=group/seriesCount;
                for(int i=0;i<sampleCount;)
                {
                    if(std::isfinite(values[i]))
                    {
                        const float x=xOf(i)-group*.5f+s*bar;
                        const float y=yOf(values[i]);
                        d->AddRectFilled({x,ImMin(y,baseline)},{x+ImMax(.3f,bar*.86f),ImMax(y,baseline)},Color(color),Px(1,t));
                    }
                    if(sampleCount-1-i<stride) break;
                    i+=stride;
                }
            }
            else
            {
                bool previous=false;
                ImVec2 last;
                auto fill=color; fill.w*=.18f;
                auto triangle=[&](ImVec2 a,ImVec2 b,ImVec2 c)
                {
                    if((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)<0) std::swap(b,c);
                    d->AddTriangleFilled(a,b,c,Color(fill));
                };
                auto emit=[&](int i)
                {
                    const ImVec2 p{xOf(i),yOf(values[i])};
                    if(previous)
                    {
                        if(o.Kind==ChartKind::Area)
                        {
                            if((last.y-baseline)*(p.y-baseline)<0)
                            {
                                const float cross=last.x+(p.x-last.x)*(baseline-last.y)/(p.y-last.y);
                                triangle(last,{last.x,baseline},{cross,baseline});
                                triangle(p,{cross,baseline},{p.x,baseline});
                            }
                            else if(last.y<=baseline && p.y<=baseline)
                                d->AddQuadFilled(last,p,{p.x,baseline},{last.x,baseline},Color(fill));
                            else
                                d->AddQuadFilled(last,{last.x,baseline},{p.x,baseline},p,Color(fill));
                        }
                        d->AddLine(last,p,Color(color),Px(2,t));
                    }
                    else if(sampleCount==1) d->AddCircleFilled(p,Px(3,t),Color(color));
                    last=p; previous=true;
                };
                // Preserve segment endpoints and extrema in each pixel bucket;
                // break at every non-finite value, even in a dense series.
                for(int begin=0;begin<sampleCount;)
                {
                    const int end=begin+ImMin(stride,sampleCount-begin);
                    int i=begin;
                    while(i<end)
                    {
                        if(!std::isfinite(values[i])) { previous=false; ++i; continue; }
                        const int first=i;
                        int minIndex=i,maxIndex=i;
                        while(++i<end && std::isfinite(values[i]))
                        {
                            if(values[i]<values[minIndex]) minIndex=i;
                            if(values[i]>values[maxIndex]) maxIndex=i;
                        }
                        int indices[]={first,minIndex,maxIndex,i-1};
                        std::sort(indices,indices+4);
                        int prior=-1;
                        for(int index:indices) if(index!=prior) { emit(index); prior=index; }
                    }
                    begin=end;
                }
            }
        }
        const auto mouse=ImGui::GetIO().MousePos;
        if(ImGui::IsItemHovered() && plot.Contains(mouse))
        {
            const float f=ImSaturate((mouse.x-plot.Min.x)/plot.GetWidth());
            const double index=bars?double(f)*sampleCount:double(f)*(sampleCount-1)+.5;
            const int i=int(std::clamp(index,0.,double(sampleCount-1)));
            result.HoveredIndex=i;
            if(clicked) result.ClickedIndex=i;
            const float x=xOf(i);
            d->AddLine({x,plot.Min.y},{x,plot.Max.y},Color(t.Muted),Px(1,t));
            for(int s=0;s<seriesCount;++s)
                if(series[s].Values && std::isfinite(series[s].Values[i]))
                {
                    const auto p=ImVec2(x,yOf(series[s].Values[i]));
                    d->AddCircleFilled(p,Px(4,t),Color(t.Window));
                    d->AddCircle(p,Px(4,t),Color(SeriesColor(series[s],s,t)),0,Px(1.5f,t));
                }
        }
        d->PopClipRect();
        char first[24],last[24];
        std::snprintf(first,sizeof first,"%d",1); std::snprintf(last,sizeof last,"%d",sampleCount);
        const char* left=sampleLabels&&sampleLabels[0]?sampleLabels[0]:first;
        const char* right=sampleLabels&&sampleLabels[sampleCount-1]?sampleLabels[sampleCount-1]:last;
        Label(d,{{plot.Min.x,plot.Max.y+Px(4,t)},{plot.GetCenter().x, bounds.Max.y}},left,t.Muted,{0,0});
        if(sampleCount>1)
            Label(d,{{plot.GetCenter().x,plot.Max.y+Px(4,t)},{plot.Max.x,bounds.Max.y}},right,t.Muted,{1,0});
        if(o.Tooltip && result.HoveredIndex>=0 && ImGui::BeginTooltip())
        {
            int i=result.HoveredIndex;
            if(sampleLabels && sampleLabels[i]) ImGui::TextUnformatted(sampleLabels[i]);
            else ImGui::Text("Sample %d",i+1);
            for(int s=0;s<seriesCount;++s)
                if(series[s].Values && std::isfinite(series[s].Values[i]))
                    ImGui::TextColored(SeriesColor(series[s],s,t),"%s: %.4g",series[s].Label?series[s].Label:"",series[s].Values[i]);
            ImGui::EndTooltip();
        }
        ImGui::PopID();
        return result;
    }

    int CommandPalette(const char* id,const CommandItem* items,int count,CommandPaletteState& state,const Theme& t)
    {
        if(!id || !items || count<=0) return -1;
        ImGui::PushID(id);
        const bool requested=state.Requested;
        if(requested)
        {
            state.Requested=false;
            state.Query[0]=0;
            state.Selected=-1;
            ImGui::OpenPopup("Command palette##popup");
        }
        const auto* viewport=ImGui::GetMainViewport();
        const float width=ImMin(Px(480,t),ImMax(100.f,viewport->WorkSize.x-Px(28,t)));
        const float height=ImMin(Px(380,t),ImMax(120.f,viewport->WorkSize.y-Px(28,t)));
        ImGui::SetNextWindowPos(viewport->GetWorkCenter(),ImGuiCond_Appearing,{.5f,.5f});
        ImGui::SetNextWindowSize({width,height},ImGuiCond_Appearing);
        ImGui::PushStyleColor(ImGuiCol_PopupBg,t.TitleBar);
        ImGui::PushStyleColor(ImGuiCol_Border,t.Border);
        ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg,{0,0,0,.48f});
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,Px(t.Rounding,t));
        int chosen=-1;
        if(ImGui::BeginPopupModal("Command palette##popup",nullptr,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove))
        {
            if(requested || ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(-1);
            const bool enter=ImGui::InputTextWithHint("##query","Search commands...",state.Query,sizeof state.Query,ImGuiInputTextFlags_EnterReturnsTrue);
            const bool edited=ImGui::IsItemEdited();
            const auto matches=[&](int i)
            {
                const auto& item=items[i];
                auto search=[&](const char* text){return text && ImStristr(text,nullptr,state.Query,nullptr);};
                return !state.Query[0] || search(item.Label)||search(item.Detail)||search(item.Keywords);
            };
            auto find=[&](int start,int dir)
            {
                for(int n=0;n<count;++n)
                {
                    start+=dir;
                    if(start<0) start=count-1;
                    if(start>=count) start=0;
                    if(items[start].Enabled && matches(start)) return start;
                }
                return -1;
            };
            if(edited || state.Selected<0 || state.Selected>=count || !items[state.Selected].Enabled || !matches(state.Selected))
                state.Selected=find(-1,1);
            bool moved=false;
            if(ImGui::IsKeyPressed(ImGuiKey_DownArrow))
            { state.Selected=find(state.Selected,1); moved=true; }
            if(ImGui::IsKeyPressed(ImGuiKey_UpArrow))
            { state.Selected=find(state.Selected,-1); moved=true; }
            if(enter && state.Selected>=0) chosen=state.Selected;
            const float footer=ImGui::GetTextLineHeightWithSpacing()+Px(32,t);
            if(ImGui::BeginChild("##commands",{0,-footer},ImGuiChildFlags_None))
            {
                int visible=0;
                for(int i=0;i<count;++i)
                {
                    if(!matches(i)) continue;
                    ++visible;
                    ImGui::PushID(i);
                    ImGui::BeginDisabled(!items[i].Enabled);
                    const bool selected=i==state.Selected;
                    const float row=ImGui::GetTextLineHeight()+Px(12,t);
                    if(ImGui::Selectable("##command",selected,ImGuiSelectableFlags_None,{0,row}) && items[i].Enabled)
                        chosen=i;
                    if(ImGui::IsItemVisible())
                    {
                        const auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
                        const float split=a.x+(b.x-a.x)*.58f;
                        auto* d=ImGui::GetWindowDrawList();
                        Label(d,{{a.x+Px(7,t),a.y},{split-Px(3,t),b.y}},items[i].Label,selected?t.Accent:t.Text,{0,.5f});
                        Label(d,{{split,a.y},{b.x-Px(6,t),b.y}},items[i].Detail,t.Muted,{1,.5f});
                    }
                    if(moved && selected) ImGui::SetScrollHereY(.5f);
                    ImGui::EndDisabled();
                    ImGui::PopID();
                }
                if(visible==0) ImGui::TextDisabled("No matching commands");
            }
            ImGui::EndChild();
            ImGui::TextDisabled("Up / Down  -  Enter to run");
            if(Button("Cancel",{},t) || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
            if(chosen>=0) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        ImGui::PopID();
        return chosen;
    }

    bool FileDropQueue::Push(const char* path,ImVec2 position)
    {
        if(!path || !*path || !Finite(position) || Events.size()>=256) return false;
        std::size_t n=0; while(n<32768 && path[n]) ++n;
        if(n==32768) return false;
        Events.push_back({std::string(path,n),position});
        return true;
    }

    int FileDropZone(const char* id,FileDropQueue& queue,std::vector<std::string>& output,
                     const FileDropOptions& o,const Theme& t)
    {
        if(!id || !std::isfinite(o.Height)||o.Height<=0 || ImGui::GetCurrentWindow()->SkipItems) return 0;
        ImGui::PushID(id);
        ImGui::BeginDisabled(!o.Enabled);
        ImGui::InvisibleButton("##drop",{ImMax(1.f,ImGui::GetContentRegionAvail().x),Px(ImMax(45.f,o.Height),t)});
        const auto r=ImRect(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        bool highlight=ImGui::IsItemHovered();
        std::vector<std::string> paths;
        if(o.Enabled && ImGui::IsItemVisible())
        {
            const auto lo=ImGui::GetWindowDrawList()->GetClipRectMin();
            const auto hi=ImGui::GetWindowDrawList()->GetClipRectMax();
            ImRect clipped=r; clipped.ClipWith(ImRect(lo,hi));
            auto it=queue.Events.begin();
            while(it!=queue.Events.end())
            {
                if(clipped.Contains(it->Position)) { paths.push_back(std::move(it->Path)); it=queue.Events.erase(it); }
                else ++it;
            }
            if(ImGui::BeginDragDropTarget())
            {
                if(const auto* payload=ImGui::AcceptDragDropPayload("NOVA_FILE_PATH",ImGuiDragDropFlags_AcceptBeforeDelivery))
                {
                    highlight=true;
                    if(payload->IsDelivery() && payload->Data && payload->DataSize>1 && payload->DataSize<=32768)
                    {
                        const char* p=static_cast<const char*>(payload->Data);
                        if(p[0] && p[payload->DataSize-1]==0 && std::memchr(p,0,payload->DataSize-1)==nullptr)
                            paths.emplace_back(p,payload->DataSize-1);
                    }
                }
                ImGui::EndDragDropTarget();
            }
        }
        if(ImGui::IsItemVisible())
        {
            auto* d=ImGui::GetWindowDrawList();
            const auto id=ImGui::GetItemID();
            const float f=Animate(id,"drop-hover",highlight?1.f:0.f,t,t.Animations.ButtonHover);
            Frame(d,r,Mix(t.Window,t.Hover,f*.65f),Mix(t.Border,t.Accent,f),Px(t.Rounding,t),Px(1,t));
            const auto center=r.GetCenter();
            const float icon=Px(12,t);
            const ImVec2 p{center.x,center.y-Px(10,t)};
            const auto ink=Color(Mix(t.Muted,t.Accent,f));
            d->AddLine({p.x,p.y-icon},{p.x,p.y+Px(3,t)},ink,Px(1.8f,t));
            d->AddLine({p.x-icon*.48f,p.y-Px(3,t)},{p.x,p.y+Px(3,t)},ink,Px(1.8f,t));
            d->AddLine({p.x+icon*.48f,p.y-Px(3,t)},{p.x,p.y+Px(3,t)},ink,Px(1.8f,t));
            d->AddLine({p.x-icon,p.y+Px(8,t)},{p.x+icon,p.y+Px(8,t)},ink,Px(1.8f,t));
            Label(d,{{r.Min.x+Px(5,t),center.y+Px(5,t)},{r.Max.x-Px(5,t),r.Max.y}},o.Hint,Mix(t.Muted,t.Text,f),{.5f,.5f});
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        const int accepted=int(paths.size());
        if(accepted) output=std::move(paths);
        return accepted;
    }
}
