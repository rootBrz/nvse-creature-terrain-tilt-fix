// Creature Terrain Tilt Fix - refresh distant terrain support data and keep corpses out of the ground.
// Copyright (C) 2026 Creature Terrain Tilt Fix contributors.
// SPDX-License-Identifier: GPL-3.0-only

#include "corpse_fix.hpp"
#include "height_fix.hpp"
#include "hooks.hpp"
#include "nvse/PluginAPI.h"
#include "stutter_fix.hpp"
#include "support/log.hpp"
#include "tilt_fix.hpp"

namespace {

constexpr char kPluginName[] = "Creature Terrain Tilt Fix";
constexpr uint32_t kPluginVersion = 310;
constexpr uint32_t kRuntime_1_4_0_525 = 0x040020D0;

// On the first frame, not in DeferredInit: other plugins may still patch there.
void OnMessage(NVSEMessagingInterface::Message* message) {
    static bool hooksChecked = false;
    if (message->type != NVSEMessagingInterface::kMessage_MainGameLoop)
        return;
    RememberFrameTime();
    if (hooksChecked)
        return;
    hooksChecked = true;
    CheckHooks();
}

bool ListenToGame(const NVSEInterface& nvse) {
    auto* messaging = static_cast<NVSEMessagingInterface*>(nvse.QueryInterface(kInterface_Messaging));
    return messaging && messaging->RegisterListener(nvse.GetPluginHandle(), "NVSE", OnMessage);
}

} // namespace

EXTERN_DLL_EXPORT bool NVSEPlugin_Query(const NVSEInterface* nvse, PluginInfo* info) {
    info->infoVersion = PluginInfo::kInfoVersion;
    info->name = kPluginName;
    info->version = kPluginVersion;
    return !nvse->isEditor && nvse->runtimeVersion == kRuntime_1_4_0_525;
}

EXTERN_DLL_EXPORT bool NVSEPlugin_Load(NVSEInterface* nvse) {
    OpenLog();
    Log("%s %u.%u, runtime 0x%08X\n", kPluginName, kPluginVersion / 100, kPluginVersion / 10 % 10,
        nvse->runtimeVersion);
    const bool tiltFixInstalled = InstallTiltFix();
    const bool heightFixInstalled = InstallHeightFix();
    const bool corpseFixInstalled = InstallCorpseFix();
    if (!tiltFixInstalled && !heightFixInstalled && !corpseFixInstalled)
        return false;
    if (!ListenToGame(*nvse))
        Log("No NVSE messaging: no stutter fix, and the hooks won't be checked after other plugins load.\n");
    return true;
}

BOOL WINAPI DllMain(HANDLE, DWORD, LPVOID) {
    return TRUE;
}
