#pragma once
struct SDL_Window;
#include <algorithm>
#include <cmath>
#include <vector>
namespace Nova
{

// Horizontal scanline spans for a rounded client-area mask.
struct RoundedSpan { int x, y, width, height; };
inline std::vector<RoundedSpan> RoundedSpans(int width, int height, int radius)
{
    std::vector<RoundedSpan> spans;
    if (width <= 0 || height <= 0) return spans;
    radius = std::clamp(radius, 0, std::min(width,height)/2);
    for (int y=0; y<height; ++y)
    {
        const double dy = std::max(0.0, radius - 0.5 - std::min(y,height-1-y));
        const int inset = radius ? std::clamp(static_cast<int>(std::ceil(radius-0.5-std::sqrt(std::max(0.0,radius*double(radius)-dy*dy)))),0,radius) : 0;
        if (width <= 2*inset) continue;
        if (!spans.empty() && spans.back().x == inset && spans.back().y + spans.back().height == y)
            ++spans.back().height;
        else spans.push_back({inset,y,width-2*inset,1});
    }
    return spans;
}

class RoundedWindow
{
public:
    void Update(SDL_Window* window, int radius);
private:
    SDL_Window* window_=nullptr;
    int width_=-1, height_=-1, radius_=-1;
};
}
