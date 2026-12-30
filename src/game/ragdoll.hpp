#pragma once

#include "game/vector.hpp"

#include <cstddef>
#include <cstdint>

namespace game {

template <typename T>
struct HavokArray {
    static constexpr uint32_t kCapacityMask = 0x3FFFFFFF;

    T* data;
    int size;
    uint32_t capacityAndFlags;

    int Capacity() const { return static_cast<int>(capacityAndFlags & kCapacityMask); }
};
static_assert(sizeof(HavokArray<int>) == 0x0C);

struct SimulationIsland {
    static constexpr uint8_t kActiveMask = 0x0C;

    uint8_t pad00[0x26];
    uint8_t flags;
    uint8_t pad27[0x41];
};
static_assert(offsetof(SimulationIsland, flags) == 0x26);
static_assert(sizeof(SimulationIsland) == 0x68);

struct RigidBody {
    uint8_t pad000[0xCC];
    SimulationIsland* island;
    uint8_t pad0D0[0x70];
    Vector centreOfMass;
    uint8_t pad150[0xD0];
};
static_assert(offsetof(RigidBody, island) == 0xCC);
static_assert(offsetof(RigidBody, centreOfMass) == 0x140);
static_assert(sizeof(RigidBody) == 0x220);

struct Ragdoll {
    uint8_t pad00[0x08];
    HavokArray<RigidBody*> bodies;
    uint8_t pad14[0x0C];
    HavokArray<int> boneToBody;
    void* skeleton;
};
static_assert(offsetof(Ragdoll, bodies) == 0x08);
static_assert(offsetof(Ragdoll, boneToBody) == 0x20);
static_assert(sizeof(Ragdoll) == 0x30);

struct Contact {
    int16_t bone;
    int16_t childBone;
    uint8_t pad04[0x0C];
    Vector point;
    Vector normal;
};
static_assert(offsetof(Contact, point) == 0x10);
static_assert(offsetof(Contact, normal) == 0x20);
static_assert(sizeof(Contact) == 0x30);

struct PenetrationUtilVtable {
    uintptr_t destructor;
    uintptr_t castRay;
};
static_assert(offsetof(PenetrationUtilVtable, castRay) == 0x04);

struct PenetrationUtil {
    const PenetrationUtilVtable* vtable;
    uint8_t pad04[0x1C];
    int64_t detectionStart;
    int64_t detectionLength;
};
static_assert(offsetof(PenetrationUtil, detectionLength) == 0x28);
static_assert(sizeof(PenetrationUtil) == 0x30);

enum class BoneState : int {
    kClear = 0,
    kCrossing = 1,
    kBelowCrossing = 2,
};

struct PenetrationDetector {
    uint8_t pad00[0x0C];
    PenetrationUtil* util;
    void* nearbyObjects;
    uint8_t pad14[0x04];
    HavokArray<BoneState> boneStates;
    uint8_t pad24[0x04];
};
static_assert(offsetof(PenetrationDetector, util) == 0x0C);
static_assert(offsetof(PenetrationDetector, nearbyObjects) == 0x10);
static_assert(offsetof(PenetrationDetector, boneStates) == 0x18);
static_assert(sizeof(PenetrationDetector) == 0x28);

struct RagdollEntry {
    void* rootNode;
    Ragdoll* ragdoll;
    uint8_t pad08[0x0C];
    HavokArray<Contact> contacts;
    bool wasCrossing;
    uint8_t pad21[0x03];
};
static_assert(offsetof(RagdollEntry, ragdoll) == 0x04);
static_assert(offsetof(RagdollEntry, contacts) == 0x14);
static_assert(offsetof(RagdollEntry, wasCrossing) == 0x20);
static_assert(sizeof(RagdollEntry) == 0x24);

using DetectPenetration = bool*(__fastcall*)(PenetrationDetector* detector, void* unusedEdx, bool* crossing, void* pose,
                                             HavokArray<Contact>* contacts);

RagdollEntry& EntryOf(HavokArray<Contact>& contacts);
RigidBody* BodyOfBone(const Ragdoll& ragdoll, int bone);
Vector CentreOf(const Ragdoll& ragdoll);
bool IsAwake(const Ragdoll& ragdoll);

// Tries from start to end, then from end to start. The normal is only written on a hit.
bool CastRay(const PenetrationDetector& detector, const Vector& start, const Vector& end, Vector& normal);

void ReserveContacts(HavokArray<Contact>& contacts, int count);

} // namespace game
