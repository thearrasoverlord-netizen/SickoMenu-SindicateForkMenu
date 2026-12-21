#pragma once

#include "game.h"

namespace PetPlayer {
    extern float OffsetX;
    extern float OffsetY;
    bool IsActiveFor(PlayerControl* target);
    void Toggle(PlayerControl* target);
    void Stop();
    void Update(PlayerPhysics* physics);
}
