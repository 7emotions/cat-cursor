#pragma once

#include "maths.h"
#include "toys.h"

#include <optional>
#include <QString>

namespace cat {

enum class Act { idle, walk, run, sit, loading, sleep, wake, leftPaw, rightPaw, bothPaws, drag, fall, purr, stretch, meow, roll, play };
enum class EyeMode { open = 0, happy = 1, closed = 2, dizzy = 3 };

QString actName(Act a);
QString actLabel(Act a);
std::optional<float> actDuration(Act a);

struct Pose {
    V3 hip, chest, head, fl, fr, hl, hr, tailBase;
    float headYaw = 0, headPitch = 0, headRoll = 0, earBack = 0, tailUp = 0, tailCurl = 0, tailSide = 0, tailSideCurl = 0;
    float rollX = 0, rollY = 0, lift = 0, hipR = 0, chestR = 0, eyeOpen = 0, mouth = 0, tuck = 0, squash = 0, tailWave = 0;
};

static_assert(sizeof(Pose) == 42 * sizeof(float));

Pose restPose();
void springPose(Pose &a, Pose &v, const Pose &goal, float rate, float dt);

class Animator
{
public:
    Act act = Act::idle;
    float t = 0, time = 0;
    Pose pose;
    Pose motion{};
    float turnRate = 0, push = 0;
    float heading = -2.3f;
    float phase = 0;
    float gait = 1.3f;
    bool held = false;
    float rollAngle = 0, rollSpeed = 5, loudness = 0.7f;
    float blinkAt = 2, twitchAt = 3;
    Plaything toys = Plaything::yarn, toy = Plaything::yarn;
    float toyTime = 0, toyShow = 0;

    Animator();

    bool finished() const;
    void play(Act a, bool restart = false);
    void seek(float x);
    void step(float dt);
    EyeMode eyes() const;
    float spin() const;

private:
    float viewSide() const;
    V3 foot(float p, float amp, float lift) const;
    Pose target() const;
    void walk(Pose &p) const;
    void run(Pose &p) const;
    void sit(Pose &p) const;
    void loaf(Pose &p) const;
    void bow(Pose &p) const;
};

}
