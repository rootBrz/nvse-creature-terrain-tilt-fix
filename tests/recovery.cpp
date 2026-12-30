// Loads the plugin against a stand-in for the engine, at shifted addresses. Build and run: tests/recovery.sh
#include "nvse/PluginAPI.h"

#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <cstring>

extern "C" bool NVSEPlugin_Load(NVSEInterface* nvse);

void CheckHooks();

namespace {

struct alignas(16) Vec4 { float x, y, z, w; };
struct Contact { int16_t parent, child; int pad[3]; Vec4 point, normal; };
struct Contacts { Contact* data; int size; uint32_t capacity; };

constexpr int kBones = 4;
constexpr int kUnmappedBone = 2;
constexpr float kFlat = 0.001f;

alignas(16) uint8_t bodies[3][0x220];
uint8_t island[0x68];
uint8_t* bodyList[3] = {bodies[0], bodies[1], bodies[2]};
int boneMap[kBones] = {0, 1, -1, 2};
int boneStates[kBones];
uint32_t ragdoll[12];
uint32_t entry[9];
uint32_t entryList[1];
uint32_t util[12];
uint32_t detector[10];
uint32_t utilVtable[2];
uint32_t router[8];
alignas(16) uint8_t controller[0x600];
alignas(16) Contact firstContact[1];

NVSEMessagingInterface::EventCallback listener;
Vec4 surfacePoint;
Vec4 surfaceNormal;
bool twoSided;
bool surfaceHit;
int detections;
int failures;

template <typename T>
uint32_t Pointer(T* pointer) {
    return reinterpret_cast<uint32_t>(pointer);
}

Contacts& ContactList() {
    return *reinterpret_cast<Contacts*>(&entry[5]);
}

Vec4& CentreOfMass(int body) {
    return *reinterpret_cast<Vec4*>(bodies[body] + 0x140);
}

float HeightAbove(const Vec4& p) {
    return (p.x - surfacePoint.x) * surfaceNormal.x + (p.y - surfacePoint.y) * surfaceNormal.y +
           (p.z - surfacePoint.z) * surfaceNormal.z;
}

bool CastOneWay(const Vec4& from, const Vec4& to, Vec4* point, Vec4* normal) {
    const float start = HeightAbove(from);
    const float end = HeightAbove(to);
    if (start * end >= 0 || (start < 0 && !twoSided))
        return false;
    const float t = start / (start - end);
    const float sign = start > 0 ? 1.0f : -1.0f;
    *point = {from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t, from.z + (to.z - from.z) * t, 0};
    *normal = {surfaceNormal.x * sign, surfaceNormal.y * sign, surfaceNormal.z * sign, 0};
    return true;
}

// As bhkRagdollPenetrationUtil::castRay: from the parent, then back from the child.
uint8_t* __fastcall CastRay(void*, void*, uint8_t* hit, void*, const Vec4* from, const Vec4* to, Vec4* point,
                            Vec4* normal) {
    *hit = CastOneWay(*from, *to, point, normal) || CastOneWay(*to, *from, point, normal);
    return hit;
}

uint8_t* __fastcall Detect(void*, void*, uint8_t* found, void*, Contacts* contacts) {
    ++detections;
    Contact contact{};
    contact.child = 1;
    *found = 0;
    if (surfaceHit)
        CastRay(nullptr, nullptr, found, nullptr, &CentreOfMass(0), &CentreOfMass(1), &contact.point, &contact.normal);
    memset(boneStates, 0, sizeof(boneStates));
    contacts->size = *found;
    if (*found) {
        boneStates[0] = 1;
        contacts->data[0] = contact;
    }
    return found;
}

void* __cdecl GetRouter() {
    return router;
}

void __cdecl Reserve(void*, Contacts* contacts, int count, int size) {
    void* data = _aligned_malloc(count * size, 16);
    memcpy(data, contacts->data, contacts->size * size);
    contacts->data = static_cast<Contact*>(data);
    contacts->capacity = count;
}

alignas(16) uint8_t phantom[0x100];
uint32_t phantomHolder[3];

void __fastcall GetFeetPosition(void*, void*, Vec4* position) {
    *position = {100, 200, 0, 0};
}

void FacePhantom(float heading, float pitch) {
    phantomHolder[2] = Pointer(phantom);
    *reinterpret_cast<uint32_t*>(controller + 0x594) = Pointer(phantomHolder);
    const float level = std::cos(pitch);
    *reinterpret_cast<Vec4*>(phantom + 0xC0) = {std::sin(heading) * level, std::cos(heading) * level, -std::sin(pitch),
                                                0};
}

float ground[4];
float usedDivisor;

// As the engine: the ray ends 25 below the probe, and ground above its start is missed.
void __fastcall FindSupportPoint(void*, void*, int probe, Vec4* point) {
    *point = reinterpret_cast<Vec4*>(controller + 0x5B0)[probe];
    const float start = point->z;
    const bool hit = ground[probe] <= start && ground[probe] > start - 25;
    point->z = hit ? ground[probe] : start - 25;
}

void __fastcall CalculateTilt(void*, void*) {
    usedDivisor = *reinterpret_cast<float*>(controller + 0x5F4);
}

float frameSeconds = 0.05f;

float __fastcall GetFrameSeconds(void*, void*) {
    return frameSeconds;
}

float appliedPitch;
float appliedRoll;

void __fastcall ApplyTilt(void*, void*, const Vec4*) {
    appliedPitch = *reinterpret_cast<float*>(controller + 0x550);
    appliedRoll = *reinterpret_cast<float*>(controller + 0x554);
}

float navMeshHeight;
float landHeight;
bool onNavMesh;
bool onLand;

bool __cdecl GetNavMeshHeight(const float*, void*, void*, float* height) {
    *height = navMeshHeight;
    return onNavMesh;
}

bool __fastcall GetLandHeight(void*, void*, const float*, float* height) {
    *height = landHeight;
    return onLand;
}

void PutBranch(uint32_t address, uint8_t opcode, uint32_t target) {
    *reinterpret_cast<uint8_t*>(address) = opcode;
    *reinterpret_cast<uint32_t*>(address + 1) = target - address - 5;
}

template <typename Fn>
Fn CallTarget(uint32_t address) {
    return reinterpret_cast<Fn>(address + 5 + *reinterpret_cast<uint32_t*>(address + 1));
}

void Expect(bool ok, const char* name) {
    if (ok)
        return;
    printf("FAILED %s\n", name);
    ++failures;
}

bool RunDetection() {
    uint8_t found = 7;
    CallTarget<decltype(&Detect)>(0x20CA175E)(detector, nullptr, &found, nullptr, &ContactList());
    return found;
}

void SetUpRagdoll() {
    for (uint8_t* body : bodyList)
        *reinterpret_cast<uint32_t*>(body + 0xCC) = Pointer(island);
    ragdoll[2] = Pointer(bodyList), ragdoll[3] = 3;
    ragdoll[8] = Pointer(boneMap), ragdoll[9] = kBones;
    entry[1] = Pointer(ragdoll), entry[4] = Pointer(detector);
    entryList[0] = Pointer(entry);
    utilVtable[1] = Pointer(CastRay);
    util[0] = Pointer(utilVtable), util[2] = Pointer(entryList), util[3] = 1;
    detector[3] = Pointer(util), detector[6] = Pointer(boneStates), detector[7] = kBones;
}

void Reset(bool awake, bool crossing) {
    island[0x26] = awake ? 0x04 : 0;
    entry[8] = crossing;
    ContactList() = {firstContact, 0, 1};
    detections = 0;
}

void SetSurface(bool isTwoSided, Vec4 normal, Vec4 parent, Vec4 child, Vec4 rest) {
    twoSided = isTwoSided;
    surfaceHit = true;
    surfacePoint = {0, 0, 0, 0};
    surfaceNormal = normal;
    CentreOfMass(0) = parent;
    CentreOfMass(1) = child;
    CentreOfMass(2) = rest;
    Reset(true, true);
}

void ExpectPush(const char* name, float x, float z) {
    Expect(RunDetection(), name);
    Expect(ContactList().size == 3, name);
    for (int i = 0; i < ContactList().size; ++i) {
        const Vec4& normal = ContactList().data[i].normal;
        const bool matches = std::fabs(normal.x - x) < kFlat && std::fabs(normal.z - z) < kFlat;
        if (!matches)
            printf("%s: pushed along %d%%, %d%%\n", name, int(normal.x * 100), int(normal.z * 100));
        Expect(matches, name);
    }
}

void TestDirections() {
    SetSurface(false, {0, 0, 1, 0}, {0, 0, -1, 0}, {0, 0, 1, 0}, {0, 0, -2, 0});
    ExpectPush("terrain, root buried", 0, 1);
    SetSurface(false, {0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, -1, 0}, {0, 0, 2, 0});
    ExpectPush("terrain, limb buried", 0, 1);
    SetSurface(false, {0, 0, -1, 0}, {0, 0, -1, 0}, {0, 0, 1, 0}, {0, 0, -2, 0});
    ExpectPush("limb in the underside of a solid shape", 0, -1);
    SetSurface(true, {0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, -1, 0}, {0, 0, 2, 0});
    ExpectPush("mesh floor, limb buried", 0, 1);
    SetSurface(true, {1, 0, 0, 0}, {1, 0, 0, 0}, {-1, 0, 0, 0}, {2, 0, 0, 0});
    ExpectPush("mesh wall, limb inside", 1, 0);
    SetSurface(true, {0, 0, 1, 0}, {0, 0, -1, 0}, {0, 0, 1, 0}, {0, 0, -2, 0});
    ExpectPush("mesh floor, root buried", 0, 1);
    SetSurface(true, {1, 0, 0, 0}, {-1, 0, 0, 0}, {1, 0, 0, 0}, {5, 0, 0, 0});
    ExpectPush("mesh wall, parent bone inside", 1, 0);
    SetSurface(true, {0, 0, 1, 0}, {0, 0, -1, 0}, {0, 0, 1, 0}, {0, 0, -30, 0});
    ExpectPush("mesh ceiling, head inside", 0, -1);
    SetSurface(true, {0.6f, 0, 0.8f, 0}, {-0.6f, 0, -0.8f, 0}, {0.6f, 0, 0.8f, 0}, {-1, 0, -1, 0});
    ExpectPush("mesh slope, root buried", 0.6f, 0.8f);
}

void TestWholeRagdoll() {
    SetSurface(false, {0, 0, 1, 0}, {0, 0, -1, 0}, {0, 0, 1, 0}, {3, 4, -2, 0});
    Expect(RunDetection(), "crossing is reported");
    const Contacts& contacts = ContactList();
    for (int i = 0; i < contacts.size; ++i) {
        const int bone = contacts.data[i].parent;
        Expect(bone != kUnmappedBone && boneStates[bone] == 1, "every bone with a body is crossing");
        Expect(!memcmp(&contacts.data[i].point, &CentreOfMass(boneMap[bone]), 12), "pushed at the centre of mass");
    }
    Expect(boneStates[kUnmappedBone] == 0, "a bone without a body is left alone");
    Expect(*reinterpret_cast<int64_t*>(&util[10]) == INT64_MAX, "no time limit");
}

void TestSleep() {
    Reset(false, false);
    Expect(!RunDetection() && detections == 0, "asleep and clear: no raycasts");
    Reset(false, true);
    Expect(RunDetection() && detections == 1, "asleep after loading: checked");
    Reset(true, false);
    Expect(RunDetection() && detections == 1, "awake: checked");

    uint8_t limbIsland[0x68] = {};
    limbIsland[0x26] = 0x04;
    uint32_t& limb = *reinterpret_cast<uint32_t*>(bodies[2] + 0xCC);
    limb = Pointer(limbIsland);
    Reset(false, false);
    Expect(RunDetection() && detections == 1, "a severed limb is awake: checked");
    limb = Pointer(island);
    uint8_t* firstBody = bodyList[0];
    bodyList[0] = nullptr;
    Reset(false, false);
    Expect(!RunDetection() && detections == 0, "a missing body is skipped");
    bodyList[0] = firstBody;
    ragdoll[3] = 0;
    Reset(false, false);
    Expect(!RunDetection(), "a ragdoll without bodies is skipped");
    ragdoll[3] = 3;

    surfaceHit = false;
    Reset(true, true);
    Expect(!RunDetection() && ContactList().size == 0, "clear stays clear");
}

void SetGround(float front, float back, float left, float right) {
    const float heights[4] = {front, back, left, right};
    memcpy(ground, heights, sizeof(ground));
}

void ExpectTilt(uint32_t site, float divisor, const char* name) {
    float* heights = reinterpret_cast<float*>(controller + 0x460);
    float& length = *reinterpret_cast<float*>(controller + 0x5F4);
    for (int i = 0; i < 4; ++i)
        heights[i] = 77;
    length = 10;
    usedDivisor = 0;
    CallTarget<decltype(&CalculateTilt)>(site)(controller, nullptr);
    if (std::fabs(usedDivisor - divisor) >= kFlat)
        printf("%s: divided by %d%%\n", name, int(usedDivisor * 100));
    Expect(std::fabs(usedDivisor - divisor) < kFlat, name);
    Expect(length == 10 && heights[0] == 77 && heights[3] == 77, "the controller is left as it was");
}

void ExpectProbes(float pitch, const char* name) {
    SetGround(0, 0, 0, 0);
    FacePhantom(1.5707963f, pitch);
    CallTarget<decltype(&CalculateTilt)>(0x2092FBD5)(controller, nullptr);
    const Vec4 expected[4] = {{102, 200, 5, 0}, {98, 200, 5, 0}, {100, 202, 5, 0}, {100, 198, 5, 0}};
    for (int i = 0; i < 4; ++i) {
        const Vec4& probe = reinterpret_cast<Vec4*>(controller + 0x5B0)[i];
        const bool matches = std::fabs(probe.x - expected[i].x) < kFlat && std::fabs(probe.y - expected[i].y) < kFlat &&
                             std::fabs(probe.z - expected[i].z) < kFlat;
        Expect(matches, name);
    }
}

void TestTilt() {
    FacePhantom(0, 0);
    uint32_t& flags = *reinterpret_cast<uint32_t*>(controller + 0x414);
    *reinterpret_cast<float*>(controller + 0x530) = 5;
    *reinterpret_cast<float*>(controller + 0x5F0) = 3;
    const uint32_t sites[2] = {0x2092FBD5, 0x20C73E08};
    for (uint32_t site : sites) {
        flags = 2;
        SetGround(0, 0, 0, 0);
        ExpectTilt(site, 10, "other controllers are left alone");
        flags = 0x40001;
        ExpectTilt(site, 10, "faded creatures are left alone");
        flags = 1;
        ExpectTilt(site, 4, "flat ground");
        SetGround(-1, 1, 2, -2);
        ExpectTilt(site, 4, "a slope is divided by the probe distance");
        SetGround(0, 1, 0, 0);
        ExpectTilt(site, 6, "a small bump tilts a little less");
        SetGround(0, 4, 0, 0);
        ExpectTilt(site, 10, "a rock edge tilts as in the game");
        SetGround(3.5f, 0, 2, 1.5f);
        ExpectTilt(site, 4, "uphill ground is still found");
        SetGround(0, -40, 0, 0);
        ExpectTilt(site, 0, "no ground: the last tilt is kept");
        ExpectProbes(0, "a level body");
        ExpectProbes(0.6f, "a leaning body has the same probes");
    }
}

void ExpectTurn(uint32_t site, float turn, float pitch, float roll, const char* name) {
    constexpr float kOldHeading = 0.7f;
    FacePhantom(kOldHeading, 0.4f);
    *reinterpret_cast<float*>(controller + 0x550) = 0.4f;
    *reinterpret_cast<float*>(controller + 0x554) = 0;
    const float half = (kOldHeading + turn) / 2;
    alignas(16) const Vec4 heading = {0, 0, -std::sin(half), std::cos(half)};
    CallTarget<decltype(&ApplyTilt)>(site)(controller, nullptr, &heading);
    Expect(std::fabs(appliedPitch - pitch) < kFlat && std::fabs(appliedRoll - roll) < kFlat, name);
}

void TestTurn() {
    constexpr float kQuarter = 1.5707963f;
    uint32_t& flags = *reinterpret_cast<uint32_t*>(controller + 0x414);
    const uint32_t sites[2] = {0x2092FC20, 0x20C736B4};
    for (uint32_t site : sites) {
        flags = 0x6000001;
        ExpectTurn(site, 0, 0.4f, 0, "no turn keeps the tilt");
        ExpectTurn(site, kQuarter, 0, 0.4f, "a quarter turn turns pitch into roll");
        ExpectTurn(site, -kQuarter, 0, -0.4f, "and the other way");
        ExpectTurn(site, 2 * kQuarter, -0.4f, 0, "a turn back faces down the slope");
        flags = 0x2000001;
        ExpectTurn(site, kQuarter, 0.4f, 0, "pitch-only creatures are left alone");
    }

    float& blend = *reinterpret_cast<float*>(controller + 0x558);
    blend = 1;
    CallTarget<decltype(&CalculateTilt)>(0x20C73E08)(controller, nullptr);
    Expect(blend == 1, "near creatures keep the game's easing");
    CallTarget<decltype(&CalculateTilt)>(0x2092FBD5)(controller, nullptr);
    Expect(std::fabs(blend - 0.3f) < kFlat, "distant creatures ease into a slope");
}

void StartFrame(float seconds) {
    *reinterpret_cast<uint32_t*>(0x211F6398) += 1;
    frameSeconds = seconds;
}

void ReachMainLoop() {
    NVSEMessagingInterface::Message message{};
    message.type = NVSEMessagingInterface::kMessage_MainGameLoop;
    listener(&message);
}

void ExpectSpeed(uint32_t site, float expected, const char* name) {
    Vec4& velocity = *reinterpret_cast<Vec4*>(controller + 0x510);
    velocity = {100, -200, 0, 0};
    alignas(16) const Vec4 heading = {0, 0, 0, 1};
    CallTarget<decltype(&ApplyTilt)>(site)(controller, nullptr, &heading);
    const bool matches = std::fabs(velocity.x - expected) < 0.01f && std::fabs(velocity.y + 2 * expected) < 0.01f;
    Expect(matches, name);
}

void TestStutter() {
    constexpr uint32_t kNear = 0x20C736B4;
    constexpr uint32_t kDistant = 0x2092FC20;
    StartFrame(0.02f);
    ExpectSpeed(kNear, 100, "no earlier frame known: speed is kept");
    ReachMainLoop();
    StartFrame(0.2f);
    ExpectSpeed(kNear, 1000, "the stutter itself, moving before the main loop message");
    ReachMainLoop();
    ExpectSpeed(kNear, 1000, "the stutter itself, moving after it");
    ReachMainLoop();
    ExpectSpeed(kNear, 1000, "a second message in the same frame changes nothing");
    StartFrame(0.02f);
    ExpectSpeed(kNear, 10, "after the stutter, before the message");
    ReachMainLoop();
    ExpectSpeed(kNear, 10, "after the stutter, after the message");
    ExpectSpeed(kDistant, 100, "distant creatures have no such speed");
    StartFrame(0.02f);
    ReachMainLoop();
    ExpectSpeed(kNear, 100, "even frames keep the speed");
    frameSeconds = 0.05f;
}

float DistantHeight(float navMesh, float land, void* cell) {
    navMeshHeight = navMesh;
    landHeight = land;
    const float position[3] = {};
    float height = 0;
    const bool found = CallTarget<decltype(&GetNavMeshHeight)>(0x2092F9B7)(position, cell, nullptr, &height);
    Expect(found == onNavMesh, "the navmesh result is kept");
    return height;
}

void TestHeight() {
    uint32_t cell[0x14] = {};
    onNavMesh = onLand = true;
    Expect(DistantHeight(100, 120, cell) == 100, "a cell without land");
    cell[0x13] = 1;
    Expect(DistantHeight(100, 120, cell) == 120, "feet are lifted to the land");
    Expect(DistantHeight(100, 80, cell) == 100, "feet stay on a bridge");
    Expect(DistantHeight(100, 120, nullptr) == 100, "no cell");
    onLand = false;
    Expect(DistantHeight(100, 120, cell) == 100, "outside the cell's land");
    onLand = true;
    onNavMesh = false;
    Expect(DistantHeight(100, 120, cell) == 100, "off the navmesh nothing changes");
}

bool RegisterListener(PluginHandle, const char*, NVSEMessagingInterface::EventCallback handler) {
    listener = handler;
    return true;
}

void* QueryInterface(uint32_t) {
    static NVSEMessagingInterface messaging{1, RegisterListener, nullptr};
    return &messaging;
}

PluginHandle GetPluginHandle() {
    return 1;
}

int CountInLog(const char* text) {
    static char log[8192];
    FILE* file = fopen("logs\\CreatureTerrainTiltFix.log", "r");
    log[fread(log, 1, sizeof(log) - 1, file)] = 0;
    fclose(file);
    int count = 0;
    for (const char* found = log; (found = strstr(found, text)); ++found)
        ++count;
    return count;
}

void TestHookReport() {
    constexpr uint32_t kTiltCall = 0x2092FBD5;
    const uint32_t ourHook = Pointer(CallTarget<void*>(kTiltCall));
    Expect(CountInLog("Corpse fix shares its hook") == 1, "an earlier hook is logged");
    Expect(CountInLog("Tilt fix (distant) shares its hook") == 0, "the stock call is not");

    NVSEMessagingInterface::Message message{};
    message.type = NVSEMessagingInterface::kMessage_DeferredInit;
    listener(&message);
    Expect(CountInLog("still in place") == 0, "not checked before the first frame");
    message.type = NVSEMessagingInterface::kMessage_MainGameLoop;
    listener(&message);
    listener(&message);
    Expect(CountInLog("still in place") == 6, "all checked once");

    auto* stub = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    PutBranch(kTiltCall, 0xE8, Pointer(stub));
    CheckHooks();
    Expect(CountInLog("Tilt fix (distant) is OFF") == 1 && CountInLog("outside any DLL") == 1, "a replaced hook is logged");
    PutBranch(Pointer(stub), 0xE9, ourHook);
    CheckHooks();
    Expect(CountInLog("Tilt fix (distant) hooked again") == 1, "a hook that calls on to ours is logged");
    memset(reinterpret_cast<void*>(kTiltCall), 0x90, 5);
    CheckHooks();
    Expect(CountInLog("Tilt fix (distant) is OFF") == 2 && CountInLog("90 90 90 90 90") == 1, "removed code is logged");
}

} // namespace

int main() {
    if (!VirtualAlloc(reinterpret_cast<void*>(0x20500000), 0x00800000, MEM_RESERVE | MEM_COMMIT,
                      PAGE_EXECUTE_READWRITE))
        return 1;
    if (!VirtualAlloc(reinterpret_cast<void*>(0x211F0000), 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))
        return 1;
    PutBranch(0x20C85750, 0xE9, Pointer(GetRouter));
    PutBranch(0x20C908C0, 0xE9, Pointer(Reserve));
    PutBranch(0x20CA175E, 0xE8, Pointer(Detect));

    PutBranch(0x20C6E300, 0xE9, Pointer(GetFeetPosition));
    PutBranch(0x20C6E680, 0xE9, Pointer(FindSupportPoint));
    PutBranch(0x20C70060, 0xE9, Pointer(CalculateTilt));
    PutBranch(0x20C73E08, 0xE8, 0x20C70060);
    PutBranch(0x20C6E420, 0xE9, Pointer(ApplyTilt));
    PutBranch(0x2084D030, 0xE9, Pointer(GetFrameSeconds));
    PutBranch(0x20C736B4, 0xE8, 0x20C6E420);
    PutBranch(0x2092FC20, 0xE8, 0x20C6E420);
    PutBranch(0x206D97B0, 0xE9, Pointer(GetNavMeshHeight));
    PutBranch(0x2053F180, 0xE9, Pointer(GetLandHeight));
    PutBranch(0x2092F9B7, 0xE8, 0x206D97B0);

    NVSEInterface nvse{};
    nvse.QueryInterface = QueryInterface;
    nvse.GetPluginHandle = GetPluginHandle;
    const bool tiltSiteTaken = strstr(GetCommandLineA(), "one-fix");
    if (tiltSiteTaken) {
        Expect(NVSEPlugin_Load(&nvse), "the other fixes still install");
        Expect(CountInLog("Tilt fix (distant) NOT installed") == 1, "a taken site is logged");
        Expect(CountInLog("Corpse fix installed") == 1, "the other fix is logged");
        printf("one fix: %s\n", failures ? "FAILED" : "PASS");
        return failures != 0;
    }
    PutBranch(0x2092FBD5, 0xE8, 0x20C70060);
    Expect(NVSEPlugin_Load(&nvse), "all fixes install");

    SetUpRagdoll();
    TestDirections();
    TestWholeRagdoll();
    TestSleep();
    TestTilt();
    TestTurn();
    TestHeight();
    TestHookReport();
    TestStutter();
    printf("recovery: %s\n", failures ? "FAILED" : "PASS");
    return failures != 0;
}
