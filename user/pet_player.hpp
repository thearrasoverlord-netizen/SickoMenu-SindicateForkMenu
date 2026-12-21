#pragma once

#include "game.h"

namespace PetPlayer {
    bool IsActiveFor(PlayerControl* target);
    void Toggle(PlayerControl* target);
    void Stop();
    void Update(PlayerPhysics* physics);
}
