#include "stutter_fix.hpp"

namespace {

float gPreviousSeconds;

} // namespace

// The main loop message comes before the game updates the timer, so this is still the previous frame's time.
void RememberFrameTime() {
    const float seconds = game::GetFrameSeconds();
    if (seconds > 0)
        gPreviousSeconds = seconds;
}

// The game divides the movement of the last frame by the time of this one. After a stutter that is ten times too fast.
void CorrectSpeed(game::CharacterController& controller) {
    const float current = game::GetFrameSeconds();
    if (gPreviousSeconds <= 0 || current <= 0)
        return;
    controller.desiredVelocity = controller.desiredVelocity * (current / gPreviousSeconds);
}
