#include "stutter_fix.hpp"

namespace {

struct Frame {
    uint32_t timestamp;
    float seconds;
};
Frame gLatest;
Frame gBeforeLatest;

// Creatures can move before or after RememberFrameTime in the same frame.
float PreviousFrameSeconds() {
    const bool latestIsThisFrame = gLatest.timestamp == game::GetFrameTimestamp();
    return latestIsThisFrame ? gBeforeLatest.seconds : gLatest.seconds;
}

} // namespace

void RememberFrameTime() {
    const uint32_t timestamp = game::GetFrameTimestamp();
    if (timestamp == gLatest.timestamp)
        return;
    gBeforeLatest = gLatest;
    gLatest = {timestamp, game::GetFrameSeconds()};
}

// The game divides the movement of the last frame by the time of this one. After a stutter that is ten times too fast.
void CorrectSpeed(game::CharacterController& controller) {
    const float previous = PreviousFrameSeconds();
    const float current = game::GetFrameSeconds();
    if (previous <= 0 || current <= 0)
        return;
    controller.desiredVelocity = controller.desiredVelocity * (current / previous);
}
