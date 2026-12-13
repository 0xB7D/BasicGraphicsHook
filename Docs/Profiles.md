# Configuration profiles

Include Profiles.hpp only where you need it. Nothing registers automatically.
The existing appearance.ini continues to use its own global settings.
Profile files are written only by Save or Reset. Use these synchronous calls
on explicit actions, outside the per-frame drawing loop when possible.

## Minimal example

```cpp
#include "Profiles.hpp"
using namespace GraphicsHooks;

struct Settings
{
    bool showLabel = true;
    float scale = 1.f;
    std::string label = "Status";

    void Fields(Profiles::Archive& ar)
    {
        ar.Field("label.visible", showLabel);
        ar.Field("label.scale", scale, .5f, 3.f);
        ar.Field("label.text", label, 80);
    }
};

Settings settings;
Profiles::Store store("MyApp");
```

Use these operations independently. Each returns a Profiles::Result.
Compare with Profiles::Result::Ok and use Profiles::Message(result) for errors.

| Operation | Effect |
|---|---|
| store.Save("Work", settings) | Create or replace Work using the current settings |
| store.Load("Work", settings) | Apply a validated copy, leaving live values intact on error |
| store.Reset("Work", settings) | Write default-constructed values and apply them if the write succeeds |
| store.List(names) | Fill a std::vector<std::string> with sorted profile names |
| Profiles::Archive::Encode(settings, text) | Serialize to a std::string without writing a file |
| Profiles::Archive::Decode(text, settings) | Parse from memory and apply on success |

Use settings = Settings{} to reset only the in-memory values.
Use a default-constructible, copyable value type with nonthrowing move assignment.
Field names must be unique and stable. Register bool, bounded int or float,
and strings with a byte limit. ImGui builds also support normalized ImVec4
colors and Input::Binding. Only the shortcut and activation mode persist.
Use ar.Require(low <= high) after registering related values for cross-field
rules. For a binding array, use Input::Conflict to check duplicates in your schema.

## Storage

The Windows default folder is
`%LOCALAPPDATA%\BasicGraphicsHook\Profiles\app-MyApp\`.
An optional second Store argument supplies an absolute base directory.
Use 1–48 ASCII letters, numbers, underscores, hyphens or internal spaces for
application and profile names. Names follow the filesystem's case rules.
A save stages the complete text in the same folder and renames it over the
destination. Concurrent edits are not merged. No backup history is kept.

The versioned plain-text format stores escaped key/value lines up to 256 KiB.
Do not store secrets. New fields missing from an older profile take their
defaults. Unknown keys are ignored and omitted on the next save. A profile
must contain at least one recognized key. Partial RGBA colors and partial shortcut records are rejected. Duplicate keys, invalid ranges,
malformed numbers, unsupported versions and missing end markers fail to load.
Input key numbers follow the bundled ImGui version. Migrate those values if
changing to an incompatible key enumeration.

## Profile Studio

Examples/ProfileStudio.cpp works with NovaUI and standard ImGui. Type a name
and press Save. Select another name in Saved profiles and press Load to apply
it. Reset asks before replacing that name with the defaults. Ctrl+M toggles
the display while the menu is visible. Rebind it on the Style and input tab.
