#pragma once
#include "elements.hpp"
#include <algorithm>
#include <span>
#include <cstring>

namespace Nova::Input
{
    inline bool uiVisible = true;
    inline void SetVisible(bool visible) { uiVisible = visible; if (!visible) Elements::state.capture = 0; }
    enum class Mode { Press, Hold, Release, Toggle };
    enum class Capture { Automatic, Always, Never };

    struct Shortcut
    {
        ImGuiKey key = ImGuiKey_None;
        ImGuiKeyChord mods = 0;
        int direction = 0; // +1 or -1 for a wheel axis

        bool Wheel() const { return key==ImGuiKey_MouseWheelX || key==ImGuiKey_MouseWheelY; }
        bool Valid() const
        {
            if (mods & ~ImGuiMod_Mask_) return false;
            if (Wheel()) return direction==1 || direction==-1;
            return direction==0 && ((key>=ImGuiKey_Tab && key<ImGuiKey_GamepadStart &&
                !(key>=ImGuiKey_LeftCtrl && key<=ImGuiKey_RightSuper)) ||
                (key>=ImGuiKey_MouseLeft && key<=ImGuiKey_MouseX2));
        }
        bool operator==(const Shortcut&) const = default;
    };

    namespace Detail
    {
        struct Settings
        {
            bool navSaved=false, previousNav=false, timingSaved=false;
            float seconds=0, distance=0;
            int blockedFrame=-1;
        };
        inline Settings settings;

        inline void Restore()
        {
            auto& state=settings;
            if (ImGui::GetCurrentContext())
            {
                auto& io=ImGui::GetIO();
                if (state.navSaved)
                {
                    if (state.previousNav) io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
                    else io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
                }
                if (state.timingSaved)
                {
                    io.MouseDoubleClickTime=state.seconds;
                    io.MouseDoubleClickMaxDist=state.distance;
                }
            }
            state={};
        }
        inline bool Suppressed()
        {
            return !uiVisible || IsBindingKey() || ImGui::GetIO().AppFocusLost ||
                ImGui::GetIO().WantTextInput || settings.blockedFrame==ImGui::GetFrameCount();
        }
    }

    inline void KeyboardNavigation(bool enabled=true)
    {
        auto& flags=ImGui::GetIO().ConfigFlags;
        auto& state=Detail::settings;
        if (!state.navSaved)
        {
            state.previousNav=(flags & ImGuiConfigFlags_NavEnableKeyboard)!=0;
            state.navSaved=true;
        }
        if (enabled) flags |= ImGuiConfigFlags_NavEnableKeyboard;
        else flags &= ~ImGuiConfigFlags_NavEnableKeyboard;
    }

    inline void DoubleClickTiming(float seconds, float distance=6.f)
    {
        if (!std::isfinite(seconds) || seconds<=0 || !std::isfinite(distance) || distance<=0) return;
        auto& io=ImGui::GetIO();
        auto& state=Detail::settings;
        if (!state.timingSaved)
        {
            state.seconds=io.MouseDoubleClickTime;
            state.distance=io.MouseDoubleClickMaxDist;
            state.timingSaved=true;
        }
        io.MouseDoubleClickTime=seconds;
        io.MouseDoubleClickMaxDist=distance;
    }

    inline bool DoubleClicked(int button=ImGuiMouseButton_Left)
    {
        return button>=0 && button<ImGuiMouseButton_COUNT && !Detail::Suppressed() &&
               ImGui::IsMouseDoubleClicked(button);
    }

    // Request for the next ImGui frame only. Omit for normal ImGui capture.
    inline void CaptureNextFrame(Capture mouse=Capture::Automatic, Capture keyboard=Capture::Automatic)
    {
        if (!uiVisible) return;
        if (mouse!=Capture::Automatic) ImGui::SetNextFrameWantCaptureMouse(mouse==Capture::Always);
        if (keyboard!=Capture::Automatic) ImGui::SetNextFrameWantCaptureKeyboard(keyboard==Capture::Always);
    }

    struct Binding
    {
        Shortcut shortcut{};
        Mode mode=Mode::Press;
        bool toggled=false;

        // Transient state belongs to this binding, never to a global key listener.
        bool held=false, result=false;
        int frame=-1;
        Shortcut previous{};
        Mode previousMode=Mode::Press;
        void Reset()
        {
            toggled=held=result=false;
            frame=-1;
        }
        bool Update()
        {
            auto& io=ImGui::GetIO();
            const int now=ImGui::GetFrameCount();
            if (previous!=shortcut || previousMode!=mode)
            {
                Reset();
                previous=shortcut;
                previousMode=mode;
            }
            // An editor can take focus between two reads in the same frame.
            if (!shortcut.Valid() || Detail::Suppressed())
            {
                frame=now;
                result=held=false;
                return false;
            }
            if (frame==now) return result;
            if (frame!=now-1) held=false;
            frame=now;
            result=false;
            const bool match=io.KeyMods==shortcut.mods;
            bool press=false, release=false;
            if (shortcut.Wheel())
            {
                const float delta=shortcut.key==ImGuiKey_MouseWheelY ? io.MouseWheel : io.MouseWheelH;
                press=match && delta*shortcut.direction>0;
                release=held && !press;
                held=press;
            }
            else
            {
                press=match && ImGui::IsKeyPressed(shortcut.key,false);
                const bool down=match && ImGui::IsKeyDown(shortcut.key);
                release=held && !down;
                held=down && (press || held);
            }
            switch (mode)
            {
            case Mode::Press: result=press; break;
            case Mode::Hold: result=held; break;
            case Mode::Release: result=release; break;
            case Mode::Toggle:
                if (press) toggled=!toggled;
                result=toggled;
                break;
            }
            return result;
        }
    };

    inline int Conflict(std::span<const Binding> bindings, Shortcut candidate, int exclude=-1)
    {
        if (!candidate.Valid()) return -1;
        for (int i=0;i<static_cast<int>(bindings.size());++i)
            if (i!=exclude && bindings[i].shortcut==candidate) return i;
        return -1;
    }

    namespace Detail
    {
        inline void FormatName(char (&out)[96],Shortcut s)
        {
            if (!s.Valid()) { std::memcpy(out,"Unbound",8); return; }
            const char* key=ImGui::GetKeyName(s.key);
            if (s.key==ImGuiKey_MouseWheelY) key=s.direction>0 ? "Wheel up" : "Wheel down";
            if (s.key==ImGuiKey_MouseWheelX) key=s.direction>0 ? "Wheel left" : "Wheel right";
            std::snprintf(out,sizeof out,"%s%s%s%s%s",
                (s.mods & ImGuiMod_Ctrl) ? "Ctrl+" : "",
                (s.mods & ImGuiMod_Shift) ? "Shift+" : "",
                (s.mods & ImGuiMod_Alt) ? "Alt+" : "",
                (s.mods & ImGuiMod_Super) ? "Super+" : "",key);
        }
    }

    inline std::string Name(Shortcut s)
    {
        char text[96];
        Detail::FormatName(text,s);
        return text;
    }

    enum class EditResult { Idle, Listening, Changed, Conflict, Cancelled };
    inline EditResult Edit(const char* label, std::span<Binding> bindings, int index)
    {
        if (index<0 || index>=static_cast<int>(bindings.size())) return EditResult::Idle;
        auto& state=Elements::state;
        auto& entry=bindings[index];
        ImGui::PushID(label);
        const auto id=ImGui::GetID("###shortcut");
        const bool armed=state.capture==id;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine();
        char text[96],caption[112];
        if (!armed) Detail::FormatName(text,entry.shortcut);
        std::snprintf(caption,sizeof caption,"%s###shortcut",armed ? "Listening..." : text);
        ImGui::BeginDisabled(armed);
        const bool clicked=ImGui::Button(caption);
        ImGui::EndDisabled();
        ImGui::PopID();
        if (clicked && !armed)
        {
            state.capture=id;
            Detail::settings.blockedFrame=ImGui::GetFrameCount();
        }
        if (state.capture!=id) return EditResult::Idle;
        state.lastFrame=ImGui::GetFrameCount();
        Detail::settings.blockedFrame=state.lastFrame;
        auto& io=ImGui::GetIO();
        if (io.AppFocusLost || ImGui::IsKeyPressed(ImGuiKey_Escape,false))
        {
            state.capture=0;
            return EditResult::Cancelled;
        }
        if (armed)
        {
            Shortcut next{ImGuiKey_None,io.KeyMods};
            const bool clear=ImGui::IsKeyPressed(ImGuiKey_Backspace,false);
            if (!clear)
            {
                for (int code=ImGuiKey_Tab;code<ImGuiKey_GamepadStart;++code)
                {
                    auto key=static_cast<ImGuiKey>(code);
                    if (key>=ImGuiKey_LeftCtrl && key<=ImGuiKey_RightSuper) continue;
                    if (ImGui::IsKeyPressed(key,false)) { next.key=key; break; }
                }
                if (!next.Valid())
                    for (int button=0;button<5;++button)
                        if (ImGui::IsMouseClicked(button))
                        {
                            next.key=static_cast<ImGuiKey>(ImGuiKey_MouseLeft+button);
                            break;
                        }
                if (!next.Valid() && (io.MouseWheel || io.MouseWheelH))
                {
                    next.key=io.MouseWheel ? ImGuiKey_MouseWheelY : ImGuiKey_MouseWheelX;
                    next.direction=(io.MouseWheel ? io.MouseWheel : io.MouseWheelH)>0 ? 1 : -1;
                }
            }
            if (clear || next.Valid())
            {
                state.capture=0;
                if (clear) next={};
                if (Conflict(bindings,next,index)>=0) return EditResult::Conflict;
                entry.shortcut=next;
                entry.Reset();
                return EditResult::Changed;
            }
        }
        CaptureNextFrame(Capture::Always,Capture::Always);
        ImGui::SetItemTooltip("Press a key, mouse button or wheel. Esc cancels. Backspace clears.");
        return EditResult::Listening;
    }

    // Each list uses a stable, unique ID shared by all rows. Invoke after the row item.
    inline int ReorderItem(ImGuiID list, int index, int count, const char* preview)
    {
        struct Row { ImGuiID list; int from; };
        constexpr auto type="NOVA_REORDER";
        if (!list || index<0 || index>=count || IsBindingKey()) return -1;
        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
        {
            Row row{list,index};
            ImGui::SetDragDropPayload(type,&row,sizeof row,ImGuiCond_Once);
            ImGui::TextUnformatted(preview);
            ImGui::EndDragDropSource();
        }
        int source=-1;
        if (ImGui::BeginDragDropTarget())
        {
            if (auto* data=ImGui::AcceptDragDropPayload(type);data && data->DataSize==sizeof(Row))
            {
                Row row{};
                std::memcpy(&row,data->Data,sizeof row);
                if (row.list==list && row.from>=0 && row.from<count && row.from!=index) source=row.from;
            }
            ImGui::EndDragDropTarget();
        }
        return source;
    }

    template<class T> bool Move(std::span<T> rows,int from,int to)
    {
        if (from<0 || to<0 || from==to || from>=static_cast<int>(rows.size()) || to>=static_cast<int>(rows.size())) return false;
        auto first=rows.begin();
        if (from<to) std::rotate(first+from,first+from+1,first+to+1);
        else std::rotate(first+to,first+from,first+from+1);
        return true;
    }
}
