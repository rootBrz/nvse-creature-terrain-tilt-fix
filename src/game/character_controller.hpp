#pragma once

#include <cstddef>
#include <cstdint>

#include "game/addresses.hpp"
#include "game/memory.hpp"
#include "game/vector.hpp"

namespace game {

struct ShapePhantom {
    uint8_t pad00[0xB0];
    Vector right;
    Vector forward;
    Vector up;
};
static_assert(offsetof(ShapePhantom, right) == 0xB0);

struct PhantomHolder {
    uint8_t pad00[8];
    ShapePhantom* phantom;
};
static_assert(offsetof(PhantomHolder, phantom) == 8);

// The full size is unknown: only the start is declared.
struct CharacterController {
    static constexpr uint32_t kUsesGroundProbes = 1;
    static constexpr uint32_t kFarAway = 0x40000;
    static constexpr uint32_t kCanPitch = 0x2000000;
    static constexpr uint32_t kCanRoll = 0x4000000;

    uint8_t pad000[0x414];
    uint32_t flags;
    uint8_t pad418[0x48];
    float supportHeights[4];
    uint8_t pad470[0xA0];
    Vector desiredVelocity;
    uint8_t pad520[0x10];
    float tiltTimer;
    uint8_t pad534[0x1C];
    float pitch;
    float roll;
    float tiltBlend;
    uint8_t pad55C[0x38];
    PhantomHolder* phantomHolder;
    uint8_t pad598[0x18];
    Vector probes[4]; // front, back, left, right
    float radius;
    float length;
    uint8_t pad5F8[8];
};
static_assert(offsetof(CharacterController, flags) == 0x414);
static_assert(offsetof(CharacterController, supportHeights) == 0x460);
static_assert(offsetof(CharacterController, desiredVelocity) == 0x510);
static_assert(offsetof(CharacterController, tiltTimer) == 0x530);
static_assert(offsetof(CharacterController, pitch) == 0x550);
static_assert(offsetof(CharacterController, tiltBlend) == 0x558);
static_assert(offsetof(CharacterController, phantomHolder) == 0x594);
static_assert(offsetof(CharacterController, probes) == 0x5B0);
static_assert(offsetof(CharacterController, radius) == 0x5F0);
static_assert(offsetof(CharacterController, length) == 0x5F4);
static_assert(sizeof(CharacterController) == 0x600);

struct FrameTimer {
    uint8_t pad00[4];
    uint32_t milliseconds;
};
static_assert(offsetof(FrameTimer, milliseconds) == 4);

inline float GetFrameSeconds() {
    return ThisCall<float>(addr::kGetFrameSeconds, &At<FrameTimer>(addr::kFrameTimer));
}

// Different in every frame, and stands still while the game is paused.
inline uint32_t GetFrameTimestamp() {
    return At<FrameTimer>(addr::kFrameTimer).milliseconds;
}

inline Vector GetFeetPosition(CharacterController& controller) {
    Vector position;
    ThisCall(addr::kGetFeetPosition, &controller, &position);
    return position;
}

// Casts a ray down from a probe. False if there is no ground within its reach.
inline bool FindGround(CharacterController& controller, int probe, float& height) {
    constexpr float kReach = 25;
    Vector point;
    ThisCall(addr::kFindSupportPoint, &controller, probe, &point);
    height = point.z;
    return point.z > controller.probes[probe].z - kReach + 0.01f;
}

} // namespace game
