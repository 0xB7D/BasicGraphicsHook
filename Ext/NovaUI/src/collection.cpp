#include "detail.hpp"
#include <cstdio>
#include <cstring>
#include <limits>

namespace Nova
{
    using namespace Detail;
    namespace
    {
        bool TextureValid(ImTextureRef texture)
        { return texture._TexData!=nullptr || texture._TexID!=ImTextureID_Invalid; }

        float Scale(const Theme& t) { return ImMax(.1f,t.Scale); }

        void FocusOutline(ImDrawList* d,const ImRect& r,const Theme& t)
        {
            if(ImGui::IsItemFocused())
                d->AddRect(r.Min,r.Max,Color(t.Accent),Px(t.Rounding,t),0,Px(1,t));
        }

        bool TextRow(const char* id,const char* text,ImVec2 size,bool selected,const Theme& t)
        {
            const bool hit=ImGui::InvisibleButton(id,size,ImGuiButtonFlags_EnableNav);
            if(ImGui::IsItemVisible())
            {
                ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
                auto* d=ImGui::GetWindowDrawList();
                const bool hover=ImGui::IsItemHovered();
                FloatingFrame(d,r,selected?Mix(t.Surface,t.Accent,.21f):hover?t.Hover:t.Surface,t,Px(t.Rounding,t),selected?.7f:0.f);
                const ImVec4 clip(r.Min.x+Px(7,t),r.Min.y,r.Max.x-Px(5,t),r.Max.y);
                if(clip.z>clip.x&&text)
                    d->AddText(nullptr,0,{clip.x,r.GetCenter().y-ImGui::GetTextLineHeight()*.5f},
                               Color(selected?Mix(t.Text,t.Accent,.28f):t.Text),text,nullptr,0,&clip);
                FocusOutline(d,r,t);
            }
            return hit;
        }

        std::string Trim(const char* s)
        {
            std::string value(s);
            const auto first=value.find_first_not_of(" \t\r\n");
            if(first==std::string::npos) return {};
            return value.substr(first,value.find_last_not_of(" \t\r\n")-first+1);
        }

        void CopyDraft(EditableListState& s,const std::string& value)
        {
            std::size_t n=ImMin(value.size(),sizeof s.Draft-1);
            // Do not truncate halfway through a UTF-8 code point.
            if(n<value.size()) while(n>0 && (static_cast<unsigned char>(value[n])&0xc0)==0x80) --n;
            std::memcpy(s.Draft,value.data(),n); s.Draft[n]=0;
        }
    }

    bool ImageGallery(const char* id,const GalleryItem* items,int count,int* selected,const GalleryOptions& o,const Theme& t)
    {
        if(!id||!selected||count<0||(count&&!items)||ImGui::GetCurrentWindow()->SkipItems||
           !std::isfinite(o.MinTileWidth)||!std::isfinite(o.ImageHeight)) return false;
        const int initial=*selected;
        if(*selected>=count||*selected<-1) *selected=-1;
        ImGui::PushID(id);
        ImGui::BeginDisabled(!o.Enabled);
        const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x),gap=Px(8,t);
        const float minimum=Px(ImMax(40.f,o.MinTileWidth),t);
        const int columns=ImClamp(int(ImMin(64.f,(width+gap)/(minimum+gap))),1,ImClamp(o.MaxColumns,1,64));
        const float tile=ImMax(1.f,(width-(columns-1)*gap)/columns);
        const float imageH=Px(ImMax(20.f,o.ImageHeight),t);
        const float footer=ImGui::GetTextLineHeight()+Px(14,t), inset=Px(4,t);
        if(!count) ImGui::TextDisabled("No images");
        for(int i=0;i<count;++i)
        {
            if(i%columns) ImGui::SameLine(0,gap);
            ImGui::PushID(i);
            if(ImGui::InvisibleButton("##tile",{tile,imageH+footer+2*inset},ImGuiButtonFlags_EnableNav)) *selected=i;
            if(ImGui::IsItemVisible())
            {
                const ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
                auto* d=ImGui::GetWindowDrawList();
                const bool active=*selected==i,hover=ImGui::IsItemHovered();
                Frame(d,r,active?Mix(t.Surface,t.Accent,.16f):hover?t.Hover:t.Surface,
                      active?t.Accent:t.Border,Px(t.Rounding,t),Px(active?2.f:t.BorderSize,t));
                const ImRect area(r.Min+ImVec2(inset,inset),{r.Max.x-inset,r.Min.y+inset+imageH});
                if(area.GetWidth()>1&&area.GetHeight()>1)
                {
                    d->AddRectFilled(area.Min,area.Max,Color(t.Window),Px(t.Rounding*.6f,t));
                    d->PushClipRect(area.Min,area.Max,true);
                    const auto& item=items[i];
                    if(item.Paint) item.Paint(d,area.Min,area.Max,i);
                    else if(TextureValid(item.Texture))
                    {
                        ImVec2 fit=area.GetSize();
                        if(std::isfinite(item.ImageSize.x)&&std::isfinite(item.ImageSize.y)&&item.ImageSize.x>0&&item.ImageSize.y>0)
                        {
                            const double ratio=double(item.ImageSize.x)/item.ImageSize.y;
                            if(ratio>double(fit.x)/fit.y) fit.y=float(fit.x/ratio);
                            else fit.x=float(fit.y*ratio);
                        }
                        if(fit.x>0&&fit.y>0)
                            d->AddImageRounded(item.Texture,area.GetCenter()-fit*.5f,area.GetCenter()+fit*.5f,item.UV0,item.UV1,
                                              ImGui::GetColorU32(ImVec4(1,1,1,1)),Px(t.Rounding*.6f,t));
                    }
                    else
                    {
                        const auto c=area.GetCenter();const float x=Px(15,t);
                        d->AddRect(c-ImVec2(x,x*.7f),c+ImVec2(x,x*.7f),Color(t.Muted),Px(3,t));
                        d->AddLine(c-ImVec2(x*.8f,-x*.5f),c+ImVec2(0,-x*.15f),Color(t.Muted),Px(1,t));
                        d->AddLine(c+ImVec2(0,-x*.15f),c+ImVec2(x*.8f,x*.5f),Color(t.Muted),Px(1,t));
                    }
                    d->PopClipRect();
                }
                Label(d,{{r.Min.x+inset,r.Min.y+imageH+inset},{r.Max.x-inset,r.Max.y}},items[i].Label,
                      active?t.Text:t.Muted,{.5f,.5f});
                FocusOutline(d,r,t);
                if(hover && items[i].Label) ImGui::SetTooltip("%s",items[i].Label);
            }
            ImGui::PopID();
        }
        ImGui::EndDisabled();
        ImGui::PopID();
        return initial!=*selected;
    }

    bool Pagination(const char* id,int* page,int count,const Theme& t)
    {
        if(!id||!page||ImGui::GetCurrentWindow()->SkipItems) return false;
        const int initial=*page;
        if(count<=0) { *page=-1; ImGui::TextDisabled("No pages"); return initial!=*page; }
        *page=ImClamp(*page,0,count-1);
        ImGui::PushID(id);
        const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x),gap=Px(4,t);
        const float unit=ImMax(Px(30,t),ImGui::CalcTextSize("999").x+Px(10,t));
        const int slots=ImClamp(int(ImMin(12.f,(width+gap)/(unit+gap))),1,12);
        const int current=*page;
        const float h=Px(30,t);
        ButtonOptions b; b.Size={unit/Scale(t),h/Scale(t)};
        if(slots<3)
        {
            b.Size.x=ImMax(1.f,(width-gap)*.5f)/Scale(t);
            b.Enabled=current>0; if(Button("<##prev",b,t)) --*page;
            if(width>gap+2) ImGui::SameLine(0,gap);
            b.Enabled=current<count-1; if(Button(">##next",b,t)) ++*page;
            ImGui::Text("%d / %d",*page+1,count);
        }
        else
        {
            b.Enabled=current>0; if(Button("<##prev",b,t)) *page=current-1;
            const int budget=slots-2;
            if(budget<5&&count>budget)
            {
                ImGui::SameLine(0,gap);
                char label[48]; std::snprintf(label,sizeof label,"%d / %d",current+1,count);
                ImGui::Dummy({(budget*unit+(budget-1)*gap),h});
                Label(ImGui::GetWindowDrawList(),{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},label,t.Text,{.5f,.5f});
            }
            else
            {
                auto drawPage=[&](int p)
                {
                    ImGui::SameLine(0,gap);
                    ImGui::PushID(p);
                    char n[32]; std::snprintf(n,sizeof n,"%d",p+1);
                    b.Enabled=true; b.Selected=p==current;
                    if(Button(n,b,t)) *page=p;
                    if(ImGui::IsItemHovered()) ImGui::SetTooltip("Page %d",p+1);
                    ImGui::PopID();
                };
                auto ellipsis=[&]()
                {
                    ImGui::SameLine(0,gap); ImGui::Dummy({unit,h});
                    Label(ImGui::GetWindowDrawList(),{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},"...",t.Muted,{.5f,.5f});
                };
                if(count<=budget) for(int p=0;p<count;++p) drawPage(p);
                else
                {
                    // Budget includes fixed first/last and up to two ellipses.
                    const int inner=ImMax(1,budget-4);
                    const int begin=ImClamp(current-inner/2,1,count-1-inner);
                    const int end=begin+inner-1;
                    drawPage(0);
                    if(begin>1) ellipsis();
                    for(int p=begin;p<=end;++p) drawPage(p);
                    if(end<count-2) ellipsis();
                    drawPage(count-1);
                }
            }
            ImGui::SameLine(0,gap); b.Enabled=current<count-1; b.Selected=false;
            if(Button(">##next",b,t)) *page=current+1;
        }
        ImGui::PopID();
        return initial!=*page;
    }

    bool FloatingActionButton(const char* id,const Icon& image,const FloatingActionOptions& o,const Theme& t)
    {
        auto* w=ImGui::GetCurrentWindow();
        if(!id||w->SkipItems||!std::isfinite(o.Diameter)||!std::isfinite(o.Margin)) return false;
        const auto clip=w->ClipRect;
        const float margin=Px(ImMax(0.f,o.Margin),t);
        const float side=ImMin(Px(ImMax(20.f,o.Diameter),t),ImMin(clip.GetWidth(),clip.GetHeight())-2*margin);
        if(side<1) return false;
        const ImRect r(clip.Max-ImVec2(margin+side,margin+side),clip.Max-ImVec2(margin,margin));
        const auto key=w->GetID(id);
        ImGui::BeginDisabled(!o.Enabled);
        bool pressed=false;
        if(ImGui::ItemAdd(r,key))
        {
            bool hovered=false,held=false;
            pressed=ImGui::ButtonBehavior(r,key,&hovered,&held);
            const float f=Animate(key,"fab",held?1.f:hovered?.55f:0.f,t,t.Animations.ButtonHover);
            auto* d=w->DrawList;
            const auto fill=Mix(t.Accent,held?t.Pressed:t.Handle,f*.22f);
            if(Vanguard(t)) AngularFrame(d,r,fill,t,1);
            else FloatingFrame(d,r,fill,t,side*.5f,1);
            if(image) DrawIcon(d,image,r.GetCenter()-ImVec2(side*.24f,side*.24f),side*.48f);
            else
            {
                const auto c=r.GetCenter();const float q=side*.19f;
                const auto color=Color(t.Window);
                d->AddLine(c-ImVec2(q,0),c+ImVec2(q,0),color,Px(2,t));
                d->AddLine(c-ImVec2(0,q),c+ImVec2(0,q),color,Px(2,t));
            }
            FocusOutline(d,r,t);
            if(hovered&&o.Tooltip) ImGui::SetTooltip("%s",o.Tooltip);
        }
        ImGui::EndDisabled();
        return pressed;
    }

    bool EditableList(const char* id,std::vector<std::string>& items,EditableListState& s,const EditableListOptions& o,const Theme& t)
    {
        if(!id||ImGui::GetCurrentWindow()->SkipItems) return false;
        if(s.Selected<0||static_cast<std::size_t>(s.Selected)>=items.size()) s.Selected=-1;
        s.Draft[sizeof s.Draft-1]=0;
        ImGui::PushID(id); ImGui::BeginDisabled(!o.Enabled);
        const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x);
        const float row=ImMax(Px(28,t),ImGui::GetTextLineHeight()+Px(9,t));
        if(items.empty()) ImGui::TextDisabled("No items");
        for(std::size_t i=0;i<items.size();++i)
        {
            ImGui::PushID(static_cast<int>(i));
            if(TextRow("##item",items[i].c_str(),{width,row},s.Selected==static_cast<int>(i),t))
            {
                s.Selected=static_cast<int>(i); CopyDraft(s,items[i]);
            }
            if(ImGui::IsItemHovered()) ImGui::SetTooltip("%s",items[i].c_str());
            ImGui::PopID();
        }
        TextBoxOptions input; input.ShowLabel=false;
        input.Placeholder=s.Selected>=0?"Edit selected item":"New item";
        input.Flags=ImGuiInputTextFlags_EnterReturnsTrue;
        const bool enter=TextBox("##edit",s.Draft,sizeof s.Draft,input,t);
        bool changed=false;
        const bool room=o.MaxItems>0&&items.size()<static_cast<std::size_t>(o.MaxItems);
        const bool selected=s.Selected>=0;
        ButtonOptions b; b.Size={0,29}; b.Enabled=room||selected; b.Accent=true;
        const bool commit=Button(selected?"Save##commit":"Add##commit",b,t);
        if(o.Enabled&&(enter||commit))
        {
            auto text=Trim(s.Draft);
            if(!text.empty())
            {
                if(selected)
                {
                    auto& target=items[s.Selected];
                    EditableListState snapshot;
                    CopyDraft(snapshot,target);
                    // A long existing row is displayed in full; clicking Save without
                    // editing its bounded draft must not silently truncate the source.
                    const bool unchangedLong=target.size()>=sizeof s.Draft&&std::strcmp(snapshot.Draft,s.Draft)==0;
                    if(!unchangedLong&&target!=text) { target=std::move(text);changed=true; }
                    CopyDraft(s,target);
                }
                else if(room)
                {
                    items.push_back(std::move(text)); s.Selected=static_cast<int>(items.size()-1);
                    CopyDraft(s,items.back());changed=true;
                }
            }
        }
        auto action=[&](const char* name,bool enabled)
        {
            const float need=ImGui::CalcTextSize(name,nullptr,true).x+Px(24,t)+ImGui::GetStyle().ItemSpacing.x;
            const float right=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x;
            if(ImGui::GetItemRectMax().x+need<=right) ImGui::SameLine();
            b.Accent=false;b.Enabled=enabled; return Button(name,b,t);
        };
        if(action("New",s.Selected>=0)) { s.Selected=-1; s.Draft[0]=0; }
        if(action("Up",s.Selected>0))
        { std::swap(items[s.Selected],items[s.Selected-1]);--s.Selected;changed=true; }
        if(action("Down",s.Selected>=0&&static_cast<std::size_t>(s.Selected+1)<items.size()))
        { std::swap(items[s.Selected],items[s.Selected+1]);++s.Selected;changed=true; }
        if(action("Delete",s.Selected>=0))
        { items.erase(items.begin()+s.Selected);s.Selected=-1;s.Draft[0]=0;changed=true; }
        ImGui::EndDisabled(); ImGui::PopID();
        return changed;
    }

    bool Rating(const char* label,int* value,int maximum,bool allowClear,const Theme& t)
    {
        if(!label||!value||maximum<1||maximum>10||ImGui::GetCurrentWindow()->SkipItems) return false;
        const int initial=*value;
        *value=ImClamp(*value,0,maximum);
        ImGui::PushID(label);
        if(ImGui::FindRenderedTextEnd(label)!=label) ImGui::TextUnformatted(label,ImGui::FindRenderedTextEnd(label));
        const float width=ImMax(1.f,ImGui::GetContentRegionAvail().x),gap=ImMin(Px(5,t),width/(maximum*3.f));
        const float side=ImMax(1.f,ImMin(Px(32,t),(width-(maximum-1)*gap)/maximum));
        ImRect rects[10]; bool focused[10]{}; int hover=0;
        for(int i=0;i<maximum;++i)
        {
            if(i) ImGui::SameLine(0,gap);
            ImGui::PushID(i);
            if(ImGui::InvisibleButton("##star",{side,side},ImGuiButtonFlags_EnableNav))
                *value=allowClear&&*value==i+1?0:i+1;
            rects[i]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
            focused[i]=ImGui::IsItemFocused();
            if(ImGui::IsItemHovered()) {hover=i+1;ImGui::SetTooltip("%d / %d",i+1,maximum);}
            ImGui::PopID();
        }
        const int display=hover?hover:*value;
        auto* d=ImGui::GetWindowDrawList();
        for(int i=0;i<maximum;++i)
        {
            const auto c=rects[i].GetCenter();
            const auto radius=side*.43f;
            ImVec2 points[10];
            for(int j=0;j<10;++j)
            {
                const float a=-IM_PI*.5f+j*IM_PI*.2f, r=radius*(j%2?.46f:1.f);
                points[j]=c+ImVec2(std::cos(a)*r,std::sin(a)*r);
            }
            if(i<display)
                d->AddConcavePolyFilled(points,10,Color(t.Accent));
            d->AddPolyline(points,10,Color(i<display?t.Accent:t.Muted),ImDrawFlags_Closed,Px(1.3f,t));
            if(focused[i]) d->AddRect(rects[i].Min,rects[i].Max,Color(t.Accent),Px(t.Rounding,t));
        }
        ImGui::PopID();
        return initial!=*value;
    }

    void Skeleton(const char* id,const SkeletonOptions& o,const Theme& t)
    {
        if(!id||ImGui::GetCurrentWindow()->SkipItems||!std::isfinite(o.Size.x)||!std::isfinite(o.Size.y)||o.Size.y<=0) return;
        const float width=ImMax(1.f,o.Size.x>0?Px(o.Size.x,t):ImGui::GetContentRegionAvail().x);
        ImGui::Dummy({width,Px(o.Size.y,t)});
        if(!ImGui::IsItemVisible()) return;
        const ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        auto* d=ImGui::GetWindowDrawList();
        const float radius=ImMin(Px(t.Rounding,t),r.GetHeight()*.5f);
        d->AddRectFilled(r.Min,r.Max,Color(Mix(t.Surface,t.Hover,.4f)),radius);
        if(!o.Animate||!AnimationsEnabled(t)) return;
        const float inset=ImMin(radius,r.GetWidth()*.5f), travel=r.GetWidth()+r.GetWidth()*.45f;
        const float phase=float(std::fmod(ImGui::GetTime()*.65+double(ImGui::GetID(id)%1000)*.0002,1.0));
        const float center=r.Min.x-r.GetWidth()*.225f+phase*travel, half=r.GetWidth()*.225f;
        const float left=r.Min.x+inset,right=r.Max.x-inset;
        if(right<=left||half<=0) return;
        auto color=t.Handle;color.w*=.13f;
        auto clear=color;clear.w=0;
        d->PushClipRect({left,r.Min.y},{right,r.Max.y},true);
        d->AddRectFilledMultiColor({center-half,r.Min.y},{center,r.Max.y},Color(clear),Color(color),Color(color),Color(clear));
        d->AddRectFilledMultiColor({center,r.Min.y},{center+half,r.Max.y},Color(color),Color(clear),Color(clear),Color(color));
        d->PopClipRect();
    }

    bool Scrollbar(const char* id,float* offset,float content,float viewport,const ScrollbarOptions& o,const Theme& t)
    {
        if(!id||!offset||ImGui::GetCurrentWindow()->SkipItems||!std::isfinite(content)||!std::isfinite(viewport)||
           !std::isfinite(o.Length)||!std::isfinite(o.Thickness)||!std::isfinite(o.MinimumThumb)||content<0||viewport<0) return false;
        const float initial=*offset, maximum=ImMax(0.f,content-viewport);
        *offset=std::isfinite(*offset)?ImClamp(*offset,0.f,maximum):0.f;
        const float length=ImMax(1.f,o.Length>0?Px(o.Length,t):(o.Vertical?ImGui::GetContentRegionAvail().y:ImGui::GetContentRegionAvail().x));
        const float thick=Px(ImMax(5.f,o.Thickness),t);
        const float thumb=ImClamp(content>0?length*ImSaturate(viewport/content):length,ImMin(length,Px(ImMax(6.f,o.MinimumThumb),t)),length);
        const float travel=length-thumb;
        ImGui::BeginDisabled(!o.Enabled||maximum<=0||travel<=0);
        ImGui::InvisibleButton(id,o.Vertical?ImVec2(thick,length):ImVec2(length,thick),ImGuiButtonFlags_EnableNav);
        const ImGuiID key=ImGui::GetItemID();
        const ImRect r(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
        const float pos=maximum>0?travel*(*offset/maximum):0;
        auto* storage=ImGui::GetStateStorage();
        const ImGuiID anchorKey=ImHashStr("drag-anchor",0,key);
        const float mouse=(o.Vertical?ImGui::GetIO().MousePos.y-r.Min.y:ImGui::GetIO().MousePos.x-r.Min.x);
        if(o.Enabled&&maximum>0&&travel>0&&ImGui::IsItemActive()&&ImGui::IsMouseDown(0))
        {
            if(ImGui::IsItemActivated())
                storage->SetFloat(anchorKey,mouse>=pos&&mouse<=pos+thumb?mouse-pos:thumb*.5f);
            const float f=ImSaturate((mouse-storage->GetFloat(anchorKey,thumb*.5f))/travel);
            *offset=f*maximum;
        }
        if(o.Enabled&&maximum>0&&ImGui::IsItemFocused())
        {
            const float step=ImMax(1.f,viewport*.1f);
            if(ImGui::IsKeyPressed(o.Vertical?ImGuiKey_UpArrow:ImGuiKey_LeftArrow)) *offset=ImMax(0.f,*offset-step);
            if(ImGui::IsKeyPressed(o.Vertical?ImGuiKey_DownArrow:ImGuiKey_RightArrow)) *offset=ImMin(maximum,*offset+step);
            if(ImGui::IsKeyPressed(ImGuiKey_PageUp)) *offset=ImMax(0.f,*offset-viewport);
            if(ImGui::IsKeyPressed(ImGuiKey_PageDown)) *offset=ImMin(maximum,*offset+viewport);
        }
        if(ImGui::IsItemVisible())
        {
            auto* d=ImGui::GetWindowDrawList();
            Frame(d,r,t.Window,t.Border,thick*.5f,Px(t.BorderSize,t));
            const float p=maximum>0?travel*(*offset/maximum):0;
            const ImRect grip=o.Vertical?ImRect(r.Min+ImVec2(0,p),{r.Max.x,r.Min.y+p+thumb}):
                                          ImRect(r.Min+ImVec2(p,0),{r.Min.x+p+thumb,r.Max.y});
            const float f=Animate(key,"scrollbar",ImGui::IsItemActive()?1.f:ImGui::IsItemHovered()?.65f:0.f,t,t.Animations.ButtonHover);
            d->AddRectFilled(grip.Min,grip.Max,Color(Mix(t.Muted,t.Accent,f)),thick*.5f);
            FocusOutline(d,r,t);
        }
        ImGui::EndDisabled();
        return !std::isfinite(initial)||initial!=*offset;
    }
}

namespace Nova
{
    namespace
    {
        // Unlike widget labels, file names may contain literal "##" or "###".
        void ListViewCell(ImDrawList* draw,ImVec2 min,ImVec2 max,const char* text,ImVec4 tint)
        {
            if(!text||!*text||max.x<=min.x||max.y<=min.y)return;
            ImGui::PushStyleColor(ImGuiCol_Text,tint);
            draw->PushClipRect(min,max,true);
            ImGui::RenderTextEllipsis(draw,min,max,max.x,text,text+std::strlen(text),nullptr);
            draw->PopClipRect();
            ImGui::PopStyleColor();
        }
    }

    ListViewResult ListView(const char* id,const ListViewColumn* columns,int columnCount,
                            const ListViewRow* rows,int rowCount,const char* selectedKey,
                            ListViewState& state,const ListViewOptions& o,const Theme& t)
    {
        ListViewResult result;
        if(!id||!columns||columnCount<1||columnCount>64||rowCount<0||(rowCount&&!rows)||
           ImGui::GetCurrentWindow()->SkipItems||!std::isfinite(o.Height)||
           !std::isfinite(o.RowHeight)||!std::isfinite(o.RowSpacing)||!std::isfinite(o.HeaderHeight)||
           !std::isfinite(o.Padding)||!std::isfinite(o.CellPadding)||!std::isfinite(o.IconSize)||
           !std::isfinite(t.Scale)||t.Scale<=0)return result;
        if(state.SortColumn<-1||state.SortColumn>=columnCount||
           (state.SortColumn>=0&&!columns[state.SortColumn].Sortable))
        {state.SortColumn=-1;state.Descending=false;}
        const float row=ImMax(ImGui::GetFontSize()+Px(6,t),Px(ImClamp(o.RowHeight,1.f,200.f),t));
        const float gap=Px(ImClamp(o.RowSpacing,0.f,32.f),t), inset=Px(ImClamp(o.Padding,0.f,32.f),t);
        const float cellPad=Px(ImClamp(o.CellPadding,0.f,32.f),t);
        const float header=o.ShowHeader?ImMax(ImGui::GetFontSize()+Px(6,t),Px(ImClamp(o.HeaderHeight,1.f,100.f),t)):0;
        const float rounding=Px(ImClamp(t.Rounding,0.f,16.f),t);
        const auto panel=Mix(t.Window,t.Surface,.45f);
        const float height=o.Height<=0?0:Px(ImClamp(o.Height,1.f,100000.f),t);
        ImGui::PushID(id);
        ImGui::BeginDisabled(!o.Enabled);
        ImGui::PushStyleColor(ImGuiCol_ChildBg,panel);
        ImGui::PushStyleColor(ImGuiCol_Border,Mix(t.Window,t.Border,.70f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize,Px(ImClamp(t.BorderSize,0.f,3.f),t));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{inset,inset});
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{0,gap});
        if(ImGui::BeginChild("panel",{0,height},ImGuiChildFlags_Borders|ImGuiChildFlags_AlwaysUseWindowPadding,
                             ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse))
        {
            const float available=ImGui::GetContentRegionAvail().x;
            const float bodyHeight=ImGui::GetContentRegionAvail().y-(o.ShowHeader?header+gap:0);
            if(available>1&&bodyHeight>1)
            {
                const bool scroll=double(rowCount)*(row+gap)-gap>bodyHeight;
                const float width=ImMax(1.f,available-(scroll?ImGui::GetStyle().ScrollbarSize:0.f));
                float widths[64]{},fixed=0;int stretch=0;
                for(int c=0;c<columnCount;++c)
                {
                    if(std::isfinite(columns[c].Width)&&columns[c].Width>0)
                    {widths[c]=Px(ImMin(columns[c].Width,100000.f),t);fixed+=widths[c];}
                    else ++stretch;
                }
                // Stretch columns retain some space even when fixed widths exceed the panel.
                const float reserve=stretch?ImMin(width*.65f,Px(64.f,t)*stretch):0;
                const float factor=fixed>0?ImMin(1.f,(width-reserve)/fixed):1;
                const float flex=stretch?(width-fixed*factor)/stretch:0;
                for(int c=0;c<columnCount;++c)widths[c]=widths[c]>0?widths[c]*factor:flex;
                if(!stretch)widths[0]+=ImMax(0.f,width-fixed*factor);
                if(o.ShowHeader)
                {
                    const auto h=ImGui::GetCursorScreenPos();float x=h.x;
                    for(int c=0;c<columnCount;++c)
                    {
                        if(widths[c]<1){x+=widths[c];continue;}
                        ImGui::SetCursorScreenPos({x,h.y});ImGui::PushID(c);
                        ImGui::BeginDisabled(!columns[c].Sortable);
                        if(ImGui::InvisibleButton("sort",{widths[c],header},ImGuiButtonFlags_EnableNav))
                        {
                            if(state.SortColumn==c)state.Descending=!state.Descending;
                            else {state.SortColumn=c;state.Descending=false;}
                            result.SortChanged=true;
                        }
                        auto* d=ImGui::GetWindowDrawList();
                        if(ImGui::IsItemHovered())d->AddRectFilled({x,h.y},{x+widths[c],h.y+header},Color(t.Hover),rounding);
                        const float pad=ImMin(cellPad,widths[c]*.2f);
                        const float ty=h.y+(header-ImGui::GetFontSize())*.5f;
                        const bool sorted=state.SortColumn==c;
                        const float arrow=sorted&&widths[c]>Px(28,t)?Px(12,t):0;
                        ListViewCell(d,{x+pad,ty},{x+widths[c]-pad-arrow,h.y+header},columns[c].Label,sorted?t.Text:t.Muted);
                        if(arrow>0)
                        {
                            const float ax=x+widths[c]-pad-Px(4,t),ay=h.y+header*.5f,r=Px(3,t);
                            const float sign=state.Descending?-1.f:1.f;
                            d->AddTriangleFilled({ax-r,ay+sign*r},{ax+r,ay+sign*r},{ax,ay-sign*r},Color(t.Muted));
                        }
                        ImGui::EndDisabled();ImGui::PopID();x+=widths[c];
                    }
                    ImGui::SetCursorScreenPos({h.x,h.y+header+gap});
                    ImGui::GetWindowDrawList()->AddLine({h.x,h.y+header},{h.x+width,h.y+header},Color(Mix(t.Window,t.Border,.7f)));
                }
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
                if(ImGui::BeginChild("rows",{0,0},ImGuiChildFlags_None,ImGuiWindowFlags_NoBackground))
                {
                    const ImGuiID keySeed=ImGui::GetID("list-row");
                    ImGuiListClipper clipper;clipper.Begin(rowCount,row+gap);
                    while(clipper.Step())for(int i=clipper.DisplayStart;i<clipper.DisplayEnd;++i)
                    {
                        const auto& item=rows[i];
                        // Hash bytes rather than ImGui label syntax so ### is literal in keys.
                        ImGui::PushOverrideID(item.Key?ImHashData(item.Key,std::strlen(item.Key),keySeed):ImHashData(&i,sizeof i,keySeed));
                        ImGui::BeginDisabled(!item.Enabled||!item.Key);
                        const auto p=ImGui::GetCursorScreenPos();
                        const bool clicked=ImGui::InvisibleButton("row",{width,row},ImGuiButtonFlags_EnableNav);
                        const bool hovered=ImGui::IsItemHovered();
                        const bool twice=hovered&&ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
                        const bool enter=!IsDisabled()&&ImGui::IsItemFocused()&&ImGui::IsKeyPressed(ImGuiKey_Enter,false);
                        if(clicked||twice||enter)result.Clicked=i;
                        if(twice||enter)result.Activated=i;
                        const bool selected=item.Key&&selectedKey&&std::strcmp(item.Key,selectedKey)==0;
                        if(ImGui::IsItemVisible())
                        {
                            auto* d=ImGui::GetWindowDrawList();
                            const ImVec2 end=p+ImVec2(width,row);
                            if(selected||hovered)
                            {
                                const auto fill=selected?Mix(t.Surface,t.Accent,.25f):Mix(panel,t.Hover,.72f);
                                d->AddRectFilled(p,end,Color(fill),rounding);
                                if(selected&&t.BorderSize>0)d->AddRect(p,end,Color(Mix(fill,t.Accent,.45f)),rounding,0,Px(t.BorderSize,t));
                            }
                            if(ImGui::IsItemFocused()&&!IsDisabled())
                                d->AddRect(p,end,Color(t.Accent),rounding,0,Px(1,t));
                            const float ty=p.y+(row-ImGui::GetFontSize())*.5f;
                            float x=p.x;
                            for(int c=0;c<columnCount;++c)
                            {
                                const float pad=ImMin(cellPad,widths[c]*.2f);
                                float left=x+pad;const float right=x+widths[c]-pad;
                                if(c==0&&(item.Image||o.ReserveIconSpace))
                                {
                                    const float icon=ImMin(Px(ImClamp(o.IconSize,0.f,100.f),t),ImMin(row-Px(4,t),ImMax(0.f,right-left)));
                                    if(item.Image&&icon>0)
                                        DrawIcon(d,item.Image,{left,p.y+(row-icon)*.5f},icon);
                                    left+=icon+(icon>0?Px(9,t):0);
                                }
                                const char* text=item.Cells&&c<item.CellCount?item.Cells[c]:nullptr;
                                ListViewCell(d,{left,ty},{right,p.y+row},text,c==0?t.Text:selected?Mix(t.Muted,t.Text,.65f):t.Muted);
                                if(hovered&&text&&ImGui::CalcTextSize(text,nullptr,false).x>right-left&&
                                   ImGui::GetIO().MousePos.x>=x&&ImGui::GetIO().MousePos.x<x+widths[c])
                                    ImGui::SetTooltip("%s",text);
                                x+=widths[c];
                            }
                        }
                        ImGui::EndDisabled();ImGui::PopID();
                    }
                    if(!rowCount&&o.EmptyText)ImGui::TextDisabled("%s",o.EmptyText);
                }
                ImGui::EndChild();ImGui::PopStyleVar();
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleVar(4);ImGui::PopStyleColor(2);
        ImGui::EndDisabled();ImGui::PopID();
        return result;
    }
}
