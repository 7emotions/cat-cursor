#pragma once

#include "pose.h"
#include "rig.h"

#include <optional>
#include <utility>
#include <vector>

namespace cat {

struct P2 {
    double x = 0, y = 0;
    P2() = default;
    P2(double x, double y) : x(x), y(y) {}
};

struct MouseSample {
    P2 p;
    bool left = false, right = false, other = false;
    int leftClicks = 0, rightClicks = 0, otherClicks = 0;
    double scroll = 0;
    std::optional<float> volume;
    bool busy = false, small = false, typed = false;
};

class Follower
{
public:
    Animator anim;
    P2 pos{400, 400};
    double size = 1;
    bool allowSleep = true;
    Plaything toy = Plaything::none;
    double calm = 0;
    double calmPlayFrom = 12, calmPlayFor = 15;
    double shrink = 1, idle = 0, gap = 0;
    std::optional<Act> cue;

    void step(double dt, const MouseSample &m);
    void jump(P2 p);

private:
    P2 last, trail, downAt;
    bool hasLast = false, hasTrail = false, hasDownAt = false;
    double velocity = 0, scrollIdle = 9, dirX = 0, runX = 0, runStart = 0, clock = 0, cooldown = 0, nextStretch = 14;
    float wanted = -2.3f;
    bool dragging = false;
    std::vector<std::pair<double, double>> reversals;
};

}
