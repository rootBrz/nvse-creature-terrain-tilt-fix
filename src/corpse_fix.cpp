#include "corpse_fix.hpp"

#include "game/addresses.hpp"
#include "game/ragdoll.hpp"
#include "hooks.hpp"

namespace {

using game::BoneState;
using game::Contact;
using game::HavokArray;
using game::PenetrationDetector;
using game::Ragdoll;
using game::RagdollEntry;
using game::Vector;

constexpr Vector kUp = {0, 0, 1, 0};

game::DetectPenetration gDetectPenetration;

void RemoveTimeLimit(PenetrationDetector& detector) {
    detector.util->detectionLength = INT64_MAX;
}

// Solid shapes and terrain are only hit from outside. A mesh triangle is hit from both sides.
bool CanBeHitFromBehind(const PenetrationDetector& detector, const Contact& contact) {
    constexpr float kProbeLength = 0.1f;
    const Vector offset = contact.normal * kProbeLength;
    const Vector behind = contact.point - offset;
    const Vector inFront = contact.point + offset;
    Vector normal;
    return game::CastRay(detector, behind, inFront, normal) && Dot(normal, contact.normal) < 0;
}

// A corpse just under a floor belongs on top of it; one hanging far below is stuck in a ceiling.
bool IsJustUnderFloor(const Vector& towardsCorpse, float corpseDistance) {
    constexpr float kFloorSteepness = 0.5f; // up to 60 degrees
    constexpr float kLyingCorpseDepth = 5.0f; // Havok units, 35 game units
    const bool corpseIsBelow = towardsCorpse.z < -kFloorSteepness;
    return corpseIsBelow && corpseDistance < kLyingCorpseDepth;
}

// The engine turns a mesh normal towards the parent bone, even when that is the buried one.
Vector WayOut(const PenetrationDetector& detector, const Contact& contact, const Vector& corpseCentre) {
    if (!CanBeHitFromBehind(detector, contact))
        return contact.normal;

    const float corpseSide = Dot(corpseCentre - contact.point, contact.normal);
    const Vector towardsCorpse = corpseSide < 0 ? -contact.normal : contact.normal;
    const float corpseDistance = std::fabs(corpseSide);
    if (IsJustUnderFloor(towardsCorpse, corpseDistance))
        return -towardsCorpse;
    return towardsCorpse;
}

Vector PushDirection(const PenetrationDetector& detector, const Ragdoll& ragdoll,
                     const HavokArray<Contact>& contacts) {
    constexpr float kNormalsCancelOut = 0.1f;
    const Vector corpseCentre = game::CentreOf(ragdoll);
    Vector sum = {};
    for (int i = 0; i < contacts.size; ++i)
        sum = sum + WayOut(detector, contacts.data[i], corpseCentre);

    const float length = Length(sum);
    if (length < kNormalsCancelOut)
        return kUp;
    return sum * (1 / length);
}

// The engine pushes each crossing bone along its contact; at the centre of mass that adds no spin.
void PushWholeRagdoll(PenetrationDetector& detector, const Ragdoll& ragdoll, HavokArray<Contact>& contacts) {
    HavokArray<BoneState>& boneStates = detector.boneStates;
    const Vector direction = PushDirection(detector, ragdoll, contacts);
    game::ReserveContacts(contacts, boneStates.size);
    contacts.size = 0;
    for (int bone = 0; bone < boneStates.size; ++bone) {
        const game::RigidBody* body = game::BodyOfBone(ragdoll, bone);
        if (!body)
            continue;

        Contact contact = {};
        contact.bone = static_cast<int16_t>(bone);
        contact.childBone = contact.bone;
        contact.point = body->centreOfMass;
        contact.normal = direction;
        contacts.data[contacts.size++] = contact;
        boneStates.data[bone] = BoneState::kCrossing;
    }
}

bool* __fastcall OnDetectPenetration(PenetrationDetector* detector, void*, bool* crossing, void* pose,
                                     HavokArray<Contact>* contacts) {
    const RagdollEntry& entry = game::EntryOf(*contacts);
    const Ragdoll& ragdoll = *entry.ragdoll;
    RemoveTimeLimit(*detector);

    const bool restingClear = !entry.wasCrossing && !game::IsAwake(ragdoll);
    if (restingClear) {
        contacts->size = 0;
        *crossing = false;
        return crossing;
    }

    gDetectPenetration(detector, nullptr, crossing, pose, contacts);
    if (*crossing)
        PushWholeRagdoll(*detector, ragdoll, *contacts);
    return crossing;
}

} // namespace

bool InstallCorpseFix() {
    const CallSite site = {"Corpse fix", addr::kDetectPenetrationCall, addr::kDetectPenetration};
    return HookCall(site, OnDetectPenetration, gDetectPenetration);
}
