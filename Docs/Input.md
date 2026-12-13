# Input and interaction

This optional API runs on the ImGui callback thread in both UI modes. Include
GraphicsHook.hpp and use the helpers in GraphicsHooks::App. The framework feeds
ImGui while the menu is visible. Shortcuts are scoped to that menu. They do
not monitor desktop input. OnRender drawing remains independent of visibility.

## Bindings

```cpp
// Keep one state per action between frames.
static Input::Binding commands[] = {
    {{ImGuiKey_K, ImGuiMod_Ctrl | ImGuiMod_Shift}, Input::Mode::Toggle},
    {{ImGuiKey_MouseX1}, Input::Mode::Hold},
    {{ImGuiKey_MouseWheelY, 0, -1}, Input::Mode::Press},
    {{ImGuiKey_F8}, Input::Mode::Release}
};

// In OnMenu, submit editors before evaluating the actions.
if (Input::Edit("Grid", commands, 0) == Input::EditResult::Conflict)
    Notify(Toast::Warning, "Shortcut already assigned");
if (commands[0].Update()) ImGui::TextUnformatted("Grid enabled");
```

Call Update each frame while an action is relevant. The first call per frame
samples it. Match modifiers exactly and press them before the main key. Press
fires once, Hold stays active until the chord breaks, Release fires when the
held chord breaks, and Toggle flips on each press. A wheel direction produces
a pulse per matching frame. Release for a wheel fires when the pulse ends.
Direction is +1 for up or left and -1 for down or right. Use zero for keys
and mouse buttons. Text input, rebinding and hidden menus suppress actions.
Toggle state survives suppression. Call Reset to clear state on a restart.

Edit uses the existing capture state. Escape cancels and Backspace clears.
Modifiers alone are ignored. Binding names are for display. Conflict returns
the index of an exact match in the supplied group or -1. Edit refuses duplicates
inside that group. Reserve the framework menu key (Insert by default) yourself.
To display a key use Input::Name(commands[0].shortcut).

## Interaction

- Call Input::KeyboardNavigation() and Input::DoubleClickTiming(.32f, 6.f) in OnInitialize. The arguments are seconds and screen pixels. Settings are restored on renderer shutdown. Native ImGui controls support navigation. Custom mouse-only controls keep their existing behavior.
- Combine ImGui::IsItemHovered() with Input::DoubleClicked() for a specific item. Input Lab also supports Enter on a track.
- Input::CaptureNextFrame(mouse, keyboard) requests ImGui capture for one frame. Automatic leaves normal behavior in place. Always requests capture and Never requests pass-through. Repeat while needed. These flags affect messages handled by the framework, not separate raw input or polling in the host.
- For drag and drop, obtain one stable list ID before the loop. Call Input::ReorderItem after each row. When it returns a source index, save it and the destination, then call Input::Move on the contiguous rows after the loop. Keep the order stable during a drag. See Examples/InputLab.cpp.
