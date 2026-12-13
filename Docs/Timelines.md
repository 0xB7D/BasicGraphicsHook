# Animation timelines

Timelines work with NovaUI and standard ImGui. Include GraphicsHook.hpp with
ENABLE_IMGUI enabled. Each track stores values. One timeline supplies a shared
playhead and does not hold pointers to tracks or widgets.

## Example

Inside GraphicsHooks::App, keep the tracks alive between frames. Replace
the corresponding callbacks in a copy of Src/App.cpp.

```cpp
namespace A = GraphicsHooks::Animation;
static A::ScalarTrack radius{6.f};
static A::VectorTrack center{ImVec2(40,100)};
static A::Timeline motion{0,A::Loop::PingPong};

void OnInitialize()
{
    radius = A::ScalarTrack{6.f};
    center = A::VectorTrack{ImVec2(40,100)};
    radius.Then(.25,14.f).Delay(.5).Then(.25,6.f);
    center.Delay(.25).Then(.75,{240,100},A::Curve::InOutSine);
    motion.Fit(radius,center);
    motion.Restart();
}

void OnRender()
{
    A::Update(motion);
    Draw::Foreground().FilledCircle(motion.Sample(center),
        motion.Sample(radius),Colors::Blue);
}
```

OnRender advances while the menu is hidden or minimized. For menu-only
playback, move the update into OnMenu instead. Update a clock once per frame,
then sample as many tracks as necessary. No extra windows appear automatically.

## Tracks

- ScalarTrack, VectorTrack and ColorTrack interpolate float, ImVec2 and ImVec4.
- Then(seconds, target, curve) appends a transition. Delay(seconds) holds the previous value. Nonpositive relative durations are ignored.
- At(seconds, target, curve) uses absolute time. Times must be nondecreasing. Equal times replace the most recent key. At zero changes the starting value on an empty track.
- Curves apply to the segment ending at that key. Choose Linear, InCubic, OutCubic, InOutCubic or InOutSine. InOutCubic is the default.
- Sample(seconds) clamps outside the track. Shorter tracks hold their final value. Re-run Fit after changing track lengths. Tracks allocate while adding keys. Sampling uses binary search.

## Playback

| Call | Behavior |
|---|---|
| Fit(tracks...) | Use the longest track to set duration |
| SetDuration(seconds) | Set an explicit length and clamp the playhead |
| Play(), Pause() | Start or resume, or pause at the current time |
| Restart() | Start at zero moving forward |
| Reverse() | Change direction without moving the playhead or changing pause state |
| Seek(seconds) | Move without changing playback state |
| SetSpeed(rate) | Positive multiplier, 1 is real time |
| SetLoop(mode) | Once stops at the endpoint, Repeat wraps, PingPong alternates direction |
| Finish() | Jump to the endpoint in the current direction and stop |
| Time(), Progress(), Duration() | Seconds, normalized progress and total seconds |

Animation::Update uses ImGui delta time. Turning off framework animations
finishes playing timelines on the next update, including loops. Paused tracks
remain available to scrub. Call Play or Restart to resume after re-enabling.
For explicit timing, Advance(deltaSeconds) bypasses the UI animation preference.
See Examples/TimelineStudio.cpp for playback controls and synchronized tracks.
