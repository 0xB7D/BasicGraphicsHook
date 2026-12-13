#pragma once
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace GraphicsHooks::Animation
{
    enum class Curve { Linear, InCubic, OutCubic, InOutCubic, InOutSine };

    inline float Ease(float t, Curve curve)
    {
        t = std::isfinite(t) ? std::clamp(t,0.f,1.f) : 0.f;
        const float u = 1.f-t;
        switch (curve)
        {
        case Curve::InCubic: return t*t*t;
        case Curve::OutCubic: return 1.f-u*u*u;
        case Curve::InOutCubic: return t < .5f ? 4*t*t*t : 1.f-4*u*u*u;
        case Curve::InOutSine: return .5f-.5f*std::cos(3.14159265f*t);
        default: return t;
        }
    }

    namespace Detail
    {
        inline bool Equal(float a,float b) { return a==b; }
        inline bool Equal(ImVec2 a,ImVec2 b) { return a.x==b.x && a.y==b.y; }
        inline bool Equal(ImVec4 a,ImVec4 b) { return a.x==b.x && a.y==b.y && a.z==b.z && a.w==b.w; }
        inline bool Valid(float a) { return std::isfinite(a); }
        inline bool Valid(ImVec2 a) { return Valid(a.x) && Valid(a.y); }
        inline bool Valid(ImVec4 a) { return Valid(a.x) && Valid(a.y) && Valid(a.z) && Valid(a.w); }
        inline float Mix(float a,float b,float t) { return std::lerp(a,b,t); }
        inline ImVec2 Mix(ImVec2 a,ImVec2 b,float t)
        {
            return {Mix(a.x,b.x,t),Mix(a.y,b.y,t)};
        }
        inline ImVec4 Mix(ImVec4 a,ImVec4 b,float t)
        {
            return {Mix(a.x,b.x,t),Mix(a.y,b.y,t),Mix(a.z,b.z,t),Mix(a.w,b.w,t)};
        }
    }

    // One instance per animated property. Keep it alive between frames.
    template<class T> class Tween
    {
        T from{}, value{}, target{};
        float elapsed = 0;
    public:
        explicit Tween(T initial = {}) { Reset(initial); }
        void Reset(T next)
        {
            if (!Detail::Valid(next)) return;
            from = value = target = next;
            elapsed = 0;
        }
        T Value() const { return value; }
        bool Running() const { return !Detail::Equal(value,target); }
        void Finish() { Reset(target); }

        T Advance(T next, float deltaSeconds, float seconds, Curve curve = Curve::InOutCubic)
        {
            if (!Detail::Valid(next)) return value;
            if (!(seconds > 0) || !std::isfinite(seconds))
            {
                Reset(next);
                return value;
            }
            if (!Detail::Equal(next,target))
            {
                from = value;
                target = next;
                elapsed = 0;
            }
            if (!Running() || !(deltaSeconds > 0) || !std::isfinite(deltaSeconds)) return value;
            elapsed += deltaSeconds;
            if (elapsed >= seconds) Finish();
            else value = Detail::Mix(from,target,Ease(elapsed/seconds,curve));
            return value;
        }
    };
    using Scalar = Tween<float>;
    using Vector = Tween<ImVec2>;
    using Color = Tween<ImVec4>;
}
