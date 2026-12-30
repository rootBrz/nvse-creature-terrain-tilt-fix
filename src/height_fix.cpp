#include "height_fix.hpp"

#include "game/addresses.hpp"
#include "game/land.hpp"
#include "hooks.hpp"

namespace {

using GetNavMeshHeight = bool(__cdecl*)(const game::Position* position, game::Cell* cell, void* worldSpace,
                                        float* height);
GetNavMeshHeight gGetNavMeshHeight;

// The navmesh is coarser than the land, so on slopes it can run below it.
bool __cdecl OnDistantHeight(const game::Position* position, game::Cell* cell, void* worldSpace, float* height) {
    if (!gGetNavMeshHeight(position, cell, worldSpace, height))
        return false;
    float landHeight;
    const bool isUnderLand = cell && game::GetLandHeight(*cell, *position, landHeight) && landHeight > *height;
    if (isUnderLand)
        *height = landHeight;
    return true;
}

} // namespace

bool InstallHeightFix() {
    const CallSite site = {"Height fix", addr::kDistantNavMeshHeightCall, addr::kGetNavMeshHeight};
    return HookCall(site, OnDistantHeight, gGetNavMeshHeight);
}
