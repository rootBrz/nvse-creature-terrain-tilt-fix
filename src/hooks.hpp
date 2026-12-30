#pragma once

#include <cstdint>

struct CallSite {
    const char* fixName;
    uintptr_t address;
    uintptr_t stockTarget;
};

// Keeps the previous target in original, so an earlier plugin's hook still runs.
bool HookCall(const CallSite& site, uintptr_t hook, uintptr_t& original);

template <typename Function>
bool HookCall(const CallSite& site, Function hook, Function& original) {
    uintptr_t previous = 0;
    const bool installed = HookCall(site, reinterpret_cast<uintptr_t>(hook), previous);
    original = reinterpret_cast<Function>(previous);
    return installed;
}

// Logs whether another plugin has changed our hooks since they were installed.
void CheckHooks();
