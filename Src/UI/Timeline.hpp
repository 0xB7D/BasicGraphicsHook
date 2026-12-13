#pragma once
#include "Animation.hpp"
#include <vector>

namespace GraphicsHooks::Animation
{
    // Tracks own values, never references to widgets or application variables.
    template<class T> class Track
    {
        struct Key { double time; T value; Curve curve; };
        T initial{};
        std::vector<Key> keys;

    public:
        explicit Track(T start = {}) { if (Detail::Valid(start)) initial=start; }
        double Duration() const { return keys.empty() ? 0.0 : keys.back().time; }

        // Times must be nondecreasing. Equal timestamps replace the last key.
        Track& At(double seconds,T target,Curve curve = Curve::InOutCubic)
        {
            if (!std::isfinite(seconds) || seconds<Duration() || !Detail::Valid(target)) return *this;
            if (seconds==0) initial=target;
            else if (seconds==Duration()) keys.back()={seconds,target,curve};
            else keys.push_back({seconds,target,curve});
            return *this;
        }

        Track& Then(double seconds,T target,Curve curve = Curve::InOutCubic)
        {
            const double end=Duration()+seconds;
            if (end>Duration()) At(end,target,curve);
            return *this;
        }

        Track& Delay(double seconds)
        {
            return Then(seconds,keys.empty() ? initial : keys.back().value,Curve::Linear);
        }

        T Sample(double seconds) const
        {
            if (keys.empty() || !(seconds>0)) return initial;
            if (seconds>=Duration()) return keys.back().value;
            const auto next=std::lower_bound(keys.begin(),keys.end(),seconds,
                [](const Key& k,double t){ return k.time<t; });
            if (next->time==seconds) return next->value;
            const bool first=next==keys.begin();
            const auto start=first ? 0.0 : (next-1)->time;
            const auto& from=first ? initial : (next-1)->value;
            if (Detail::Equal(from,next->value)) return from;
            const float t=static_cast<float>((seconds-start)/(next->time-start));
            return Detail::Mix(from,next->value,Ease(t,next->curve));
        }
    };

    using ScalarTrack = Track<float>;
    using VectorTrack = Track<ImVec2>;
    using ColorTrack = Track<ImVec4>;
    enum class Loop { Once, Repeat, PingPong };

    class Timeline
    {
        double duration=0, time=0;
        float speed=1;
        Loop loop=Loop::Once;
        bool playing=false, backward=false;

    public:
        explicit Timeline(double seconds=0,Loop mode=Loop::Once) : loop(mode)
        {
            SetDuration(seconds);
        }
        void SetDuration(double seconds)
        {
            if (!std::isfinite(seconds) || seconds<0 || !std::isfinite(seconds*2)) return;
            duration=seconds;
            if (time>duration) time=duration;
            if (duration==0) playing=false;
        }
        template<class First,class... Rest>
        void Fit(const First& first,const Rest&... rest)
        {
            SetDuration((std::max)({first.Duration(),rest.Duration()...}));
        }
        double Duration() const { return duration; }
        double Time() const { return time; }
        float Progress() const { return duration>0 ? static_cast<float>(time/duration) : 0.f; }
        bool Playing() const { return playing; }
        bool Backward() const { return backward; }
        void SetLoop(Loop mode) { loop=mode; }
        void SetSpeed(float rate) { if (rate>0 && std::isfinite(rate)) speed=rate; }
        void Seek(double seconds)
        {
            if (std::isfinite(seconds)) time=std::clamp(seconds,0.0,duration);
        }
        void Pause() { playing=false; }
        void Play()
        {
            if (duration==0) return;
            if (loop==Loop::Once && time==(backward ? 0.0 : duration))
                time=backward ? duration : 0.0;
            playing=true;
        }
        void Restart() { backward=false; time=0; playing=duration>0; }
        void Reverse() { backward=!backward; }
        void Finish() { time=backward ? 0.0 : duration; playing=false; }

        // One clock tick per frame. A long frame can cross any number of loops.
        void Advance(double deltaSeconds)
        {
            if (!playing || !(deltaSeconds>0)) return;
            const double step=deltaSeconds*speed;
            if (!std::isfinite(step)) return;
            // Stay on the current leg without evaluating wrap logic.
            if (step<(backward ? time : duration-time))
            {
                time+=backward ? -step : step;
                return;
            }
            if (loop==Loop::Once) { Finish(); return; }
            const double period=loop==Loop::PingPong ? duration*2 : duration;
            double phase=backward ? period-time : time;
            const double offset=step<period ? step : std::fmod(step,period);
            if (phase>=period-offset) phase-=period-offset;
            else phase+=offset;
            if (loop==Loop::PingPong)
            {
                backward=phase>=duration;
                time=backward ? period-phase : phase;
            }
            else time=backward ? duration-phase : phase;
            time=std::clamp(time,0.0,duration);
        }

        template<class T> T Sample(const Track<T>& track) const { return track.Sample(time); }
    };
}
