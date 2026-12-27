#pragma once

#include "pose.h"
#include "style.h"

#include <vector>

namespace cat {

enum class Part { body = 0, neck, head, foreleg, forelow, hindleg, hindlow, paw, ear, tail, acc, white, muzzle };

struct Prim {
    V4 a, b, sh, up, info;
};

struct Uniforms {
    V4 view, headC, headF, headL, headU, fur, fur2, eye, pupil, outline, lineC, inner, acc, p1, p2, p3;
};

struct RigFrame {
    std::vector<Prim> prims;
    Uniforms u{};
    V2 head, earTop, paw;
    std::vector<std::vector<V2>> bones;
};

class Rig {
public:
    static constexpr float CanvasW = 240, CanvasH = 220, OriginX = 120, OriginY = 58;
    static V2 projectGround(float x, float y) { return {x, y * 0.42f}; }
    static RigFrame build(const Pose &pose, const Style &s, float heading, EyeMode eyes, float spinner, float time, float shadow = 1);
};

}
