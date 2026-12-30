// Fallout NV 1.4.0.525. What each one is: docs/FINDINGS.md, sections 6, 15 and 16.
#pragma once

#include <cstdint>

namespace addr {

constexpr uintptr_t kNearCalculateTiltCall = 0x00C73E08;
constexpr uintptr_t kDistantCalculateTiltCall = 0x0092FBD5;
constexpr uintptr_t kNearApplyTiltCall = 0x00C736B4;
constexpr uintptr_t kDistantApplyTiltCall = 0x0092FC20;
constexpr uintptr_t kDistantNavMeshHeightCall = 0x0092F9B7;
constexpr uintptr_t kDetectPenetrationCall = 0x00CA175E;

constexpr uintptr_t kGetFeetPosition = 0x00C6E300;
constexpr uintptr_t kFindSupportPoint = 0x00C6E680;
constexpr uintptr_t kCalculateTilt = 0x00C70060;
constexpr uintptr_t kApplyTilt = 0x00C6E420;
constexpr uintptr_t kFrameTimer = 0x011F6394;
constexpr uintptr_t kGetFrameSeconds = 0x0084D030;
constexpr uintptr_t kGetNavMeshHeight = 0x006D97B0;
constexpr uintptr_t kGetLandHeight = 0x0053F180;
constexpr uintptr_t kDetectPenetration = 0x00D1FB00;
constexpr uintptr_t kGetMemoryRouter = 0x00C85750;
constexpr uintptr_t kReserveArray = 0x00C908C0;

} // namespace addr
