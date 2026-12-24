#pragma once
#include "core.h"
// The strikes, in seconds of the clock. `score.STRIKES` has the same ones, with the
// thunder that follows. The first was always there; the last is inside the bottle.
struct Strike {float at,power;};
constexpr Strike STORM[]={{3.65f,.62f},{6.75f,.45f},{7.5f,.70f},{9,1.15f},{37.5f,.30f},{38.25f,.22f},{39.75f,.14f},{57,.10f},{75.75f,.35f}};
