#include "game/ragdoll.hpp"

#include "game/addresses.hpp"
#include "game/memory.hpp"

namespace game {

namespace {

struct MemoryRouter {
    uint8_t pad00[0x10];
    void* heap;
};
static_assert(offsetof(MemoryRouter, heap) == 0x10);

} // namespace

RagdollEntry& EntryOf(HavokArray<Contact>& contacts) {
    const uintptr_t address = reinterpret_cast<uintptr_t>(&contacts);
    return At<RagdollEntry>(address - offsetof(RagdollEntry, contacts));
}

RigidBody* BodyOfBone(const Ragdoll& ragdoll, int bone) {
    const int body = ragdoll.boneToBody.data[bone];
    return body >= 0 ? ragdoll.bodies.data[body] : nullptr;
}

Vector CentreOf(const Ragdoll& ragdoll) {
    Vector sum = {};
    int count = 0;
    for (int i = 0; i < ragdoll.bodies.size; ++i) {
        const RigidBody* body = ragdoll.bodies.data[i];
        if (!body)
            continue;
        sum = sum + body->centreOfMass;
        ++count;
    }
    return count ? sum * (1.0f / count) : sum;
}

// Every body, not just the first: a severed limb can move while the rest is asleep.
bool IsAwake(const Ragdoll& ragdoll) {
    for (int i = 0; i < ragdoll.bodies.size; ++i) {
        const RigidBody* body = ragdoll.bodies.data[i];
        const bool isAwake = body && body->island && (body->island->flags & SimulationIsland::kActiveMask);
        if (isAwake)
            return true;
    }
    return false;
}

bool CastRay(const PenetrationDetector& detector, const Vector& start, const Vector& end, Vector& normal) {
    bool hit = false;
    Vector hitPoint;
    ThisCall<bool*>(detector.util->vtable->castRay, detector.util, &hit, detector.nearbyObjects, &start, &end,
                    &hitPoint, &normal);
    return hit;
}

void ReserveContacts(HavokArray<Contact>& contacts, int count) {
    if (contacts.Capacity() >= count)
        return;
    const auto* router = CdeclCall<MemoryRouter*>(addr::kGetMemoryRouter);
    CdeclCall(addr::kReserveArray, router->heap, &contacts, count, static_cast<int>(sizeof(Contact)));
}

} // namespace game
