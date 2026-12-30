#include "hooks.hpp"

#include "game/memory.hpp"
#include "support/log.hpp"
#include "support/modules.hpp"

namespace {

constexpr uint8_t kCall = 0xE8;
constexpr uint8_t kJump = 0xE9;
constexpr uintptr_t kInstructionSize = 5;

struct InstalledHook {
    CallSite site;
    uintptr_t hook;
};

InstalledHook gHooks[6];
int gHookCount;

uintptr_t TargetAt(uintptr_t address) {
    const uint8_t opcode = game::At<uint8_t>(address);
    if (opcode != kCall && opcode != kJump)
        return 0;
    return address + kInstructionSize + game::At<int32_t>(address + 1);
}

bool WriteCallTarget(uintptr_t address, uintptr_t target) {
    int32_t& offset = game::At<int32_t>(address + 1);
    DWORD oldProtection;
    if (!VirtualProtect(&offset, sizeof(offset), PAGE_EXECUTE_READWRITE, &oldProtection))
        return false;
    offset = static_cast<int32_t>(target - (address + kInstructionSize));
    VirtualProtect(&offset, sizeof(offset), oldProtection, &oldProtection);
    return true;
}

void LogChange(const CallSite& site, const char* what) {
    const uintptr_t target = TargetAt(site.address);
    char owner[MAX_PATH] = "unknown";
    if (target && !ModuleNameAt(target, owner, sizeof(owner)))
        wsprintfA(owner, "code at 0x%08X, outside any DLL", target);

    const uint8_t* code = &game::At<uint8_t>(site.address);
    Log("%s %s\n  Changed by: %s\n  Code at 0x%08X: %02X %02X %02X %02X %02X\n", site.fixName, what, owner,
        site.address, code[0], code[1], code[2], code[3], code[4]);
}

// shortcut: a plugin that keeps our hook's address but never calls it isn't detected; count hook calls if one does.
void CheckHook(const InstalledHook& installed) {
    const uintptr_t target = TargetAt(installed.site.address);
    const bool isCall = game::At<uint8_t>(installed.site.address) == kCall;
    if (isCall && target == installed.hook)
        Log("%s still in place.\n", installed.site.fixName);
    else if (target && RefersTo(target, installed.hook))
        LogChange(installed.site, "hooked again by another plugin, which keeps ours to call on to.");
    else
        LogChange(installed.site, "is OFF: another plugin replaced its hook.");
}

} // namespace

bool HookCall(const CallSite& site, uintptr_t hook, uintptr_t& original) {
    if (game::At<uint8_t>(site.address) != kCall) {
        LogChange(site, "NOT installed: another plugin already changed the game code it hooks.");
        return false;
    }

    original = TargetAt(site.address);
    if (original != site.stockTarget)
        LogChange(site, "shares its hook: another plugin was there first and still runs.");
    if (!WriteCallTarget(site.address, hook)) {
        Log("%s NOT installed: the game code can't be written.\n", site.fixName);
        return false;
    }
    gHooks[gHookCount++] = {site, hook};
    Log("%s installed.\n", site.fixName);
    return true;
}

void CheckHooks() {
    Log("Checking the hooks after all plugins have loaded:\n");
    for (int i = 0; i < gHookCount; ++i)
        CheckHook(gHooks[i]);
}
