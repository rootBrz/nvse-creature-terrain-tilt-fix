#include "tilt_fix.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "game/addresses.hpp"
#include "game/character_controller.hpp"
#include "hooks.hpp"
#include "stutter_fix.hpp"

namespace {

using game::CharacterController;

using CalculateTilt = void(__fastcall*)(CharacterController* controller, void* unusedEdx);
CalculateTilt gCalculateNear;
CalculateTilt gCalculateDistant;

using ApplyTilt = void(__fastcall*)(CharacterController* controller, void* unusedEdx, const game::Vector* heading);
ApplyTilt gApplyNear;
ApplyTilt gApplyDistant;

// Per second. Chosen: a new slope is mostly reached in a quarter of a second.
constexpr float kDistantEasing = 6;

// shortcut: chosen, not measured; raise it if creatures still twitch on rocks, lower it if they lie too flat.
constexpr float kUnevenGroundWeight = 4;

float ProbeDistance(const CharacterController& controller) {
    return controller.length - 2 * controller.radius;
}

bool HasPhantom(const CharacterController& controller) {
    return controller.phantomHolder && controller.phantomHolder->phantom;
}

float HeadingOf(const CharacterController& controller) {
    const game::Vector& forward = controller.phantomHolder->phantom->forward;
    return std::atan2(forward.x, forward.y);
}

bool UpdatesTilt(const CharacterController& controller) {
    const bool usesProbes = controller.flags & CharacterController::kUsesGroundProbes;
    const bool isFarAway = controller.flags & CharacterController::kFarAway;
    const bool hasDistance = ProbeDistance(controller) > controller.length / 10;
    return usesProbes && !isFarAway && controller.tiltTimer > 0 && hasDistance && HasPhantom(controller);
}

// Must not depend on the tilt they are used to compute: that feeds back, and the body locks at an angle or swings.
void PlaceProbes(CharacterController& controller) {
    const float heading = HeadingOf(controller);
    const float reach = ProbeDistance(controller) / 2;
    const game::Vector forward = {std::sin(heading) * reach, std::cos(heading) * reach, 0, 0};
    const game::Vector right = {forward.y, -forward.x, 0, 0};
    const game::Vector aboveFeet = {0, 0, controller.length / 2, 0};
    const game::Vector middle = game::GetFeetPosition(controller) + aboveFeet;
    controller.probes[0] = middle + forward;
    controller.probes[1] = middle - forward;
    controller.probes[2] = middle - right;
    controller.probes[3] = middle + right;
}

bool SampleGround(CharacterController& controller) {
    for (int i = 0; i < 4; ++i) {
        if (!game::FindGround(controller, i, controller.supportHeights[i]))
            return false;
    }
    return true;
}

// The game divides by the full length, so the body lies flatter than the slope. On a plane both pairs of probes have
// the same middle; at a rock edge they don't, and the full length keeps the body from jerking.
float TiltDivisor(const CharacterController& controller) {
    const float* heights = controller.supportHeights;
    const float unevenness = std::fabs((heights[0] + heights[1]) - (heights[2] + heights[3])) / 2;
    return std::min(controller.length, ProbeDistance(controller) + kUnevenGroundWeight * unevenness);
}

void UpdateTilt(CharacterController& controller, CalculateTilt calculate) {
    if (!UpdatesTilt(controller)) {
        calculate(&controller, nullptr);
        return;
    }

    float heights[4];
    memcpy(heights, controller.supportHeights, sizeof(heights));
    const float length = controller.length;

    PlaceProbes(controller);
    // Without ground under a probe, the last tilt is better than the 47 degrees the game would use.
    if (SampleGround(controller)) {
        controller.length = TiltDivisor(controller);
        calculate(&controller, nullptr);
    }
    controller.length = length;
    memcpy(controller.supportHeights, heights, sizeof(heights));
}

void __fastcall OnNearTilt(CharacterController* controller, void*) {
    UpdateTilt(*controller, gCalculateNear);
}

void __fastcall OnDistantTilt(CharacterController* controller, void*) {
    // The game only sets this for near creatures; distant ones snap to every new slope.
    controller->tiltBlend = std::min(1.0f, game::GetFrameSeconds() * kDistantEasing);
    UpdateTilt(*controller, gCalculateDistant);
}

// Pitch and roll were measured for the old heading. Without this, a turn on a slope tilts the body the wrong way.
void TurnTilt(CharacterController& controller, float turn) {
    const float right = -std::sin(controller.roll);
    const float forward = std::sin(controller.pitch) * std::cos(controller.roll);
    const float up = std::cos(controller.pitch) * std::cos(controller.roll);
    const float newRight = right * std::cos(turn) - forward * std::sin(turn);
    const float newForward = right * std::sin(turn) + forward * std::cos(turn);
    controller.roll = -std::asin(std::clamp(newRight, -1.0f, 1.0f));
    controller.pitch = std::atan2(newForward, up);
}

void KeepTiltInWorld(CharacterController& controller, const game::Vector& heading) {
    constexpr uint32_t kBothAxes = CharacterController::kCanPitch | CharacterController::kCanRoll;
    const bool tiltsBothWays = (controller.flags & kBothAxes) == kBothAxes;
    if (!tiltsBothWays || !HasPhantom(controller))
        return;
    const float newHeading = -2 * std::atan2(heading.z, heading.w);
    TurnTilt(controller, newHeading - HeadingOf(controller));
}

void __fastcall OnNearApply(CharacterController* controller, void*, const game::Vector* heading) {
    CorrectSpeed(*controller);
    KeepTiltInWorld(*controller, *heading);
    gApplyNear(controller, nullptr, heading);
}

void __fastcall OnDistantApply(CharacterController* controller, void*, const game::Vector* heading) {
    KeepTiltInWorld(*controller, *heading);
    gApplyDistant(controller, nullptr, heading);
}

} // namespace

bool InstallTiltFix() {
    const CallSite nearSite = {"Tilt fix (near)", addr::kNearCalculateTiltCall, addr::kCalculateTilt};
    const CallSite distantSite = {"Tilt fix (distant)", addr::kDistantCalculateTiltCall, addr::kCalculateTilt};
    const bool nearInstalled = HookCall(nearSite, OnNearTilt, gCalculateNear);
    const bool distantInstalled = HookCall(distantSite, OnDistantTilt, gCalculateDistant);

    const CallSite nearTurnSite = {"Turn fix (near)", addr::kNearApplyTiltCall, addr::kApplyTilt};
    const CallSite distantTurnSite = {"Turn fix (distant)", addr::kDistantApplyTiltCall, addr::kApplyTilt};
    const bool nearTurnInstalled = HookCall(nearTurnSite, OnNearApply, gApplyNear);
    const bool distantTurnInstalled = HookCall(distantTurnSite, OnDistantApply, gApplyDistant);
    return nearInstalled || distantInstalled || nearTurnInstalled || distantTurnInstalled;
}
