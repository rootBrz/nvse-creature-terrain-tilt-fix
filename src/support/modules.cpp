#include "support/modules.hpp"

#include <cstring>

namespace {

HMODULE ModuleAt(uintptr_t address) {
    HMODULE module = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(address), &module);
    return module;
}

bool IsReadable(const MEMORY_BASIC_INFORMATION& info) {
    const DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                           PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    return info.State == MEM_COMMIT && (info.Protect & readable) && !(info.Protect & PAGE_GUARD);
}

bool RefersAt(const uint8_t* p, const uint8_t* end, uintptr_t target) {
    uint32_t value;
    if (p + 4 > end)
        return false;
    memcpy(&value, p, 4);
    if (value == target)
        return true;
    const bool callOrJump = *p == 0xE8 || *p == 0xE9;
    if (!callOrJump || p + 5 > end)
        return false;
    memcpy(&value, p + 1, 4);
    return reinterpret_cast<uintptr_t>(p) + 5 + value == target;
}

} // namespace

bool ModuleNameAt(uintptr_t address, char* name, uint32_t size) {
    char path[MAX_PATH];
    const HMODULE module = ModuleAt(address);
    if (!module || !GetModuleFileNameA(module, path, sizeof(path)))
        return false;
    const char* slash = strrchr(path, '\\');
    lstrcpynA(name, slash ? slash + 1 : path, size);
    return true;
}

bool RefersTo(uintptr_t code, uintptr_t target) {
    MEMORY_BASIC_INFORMATION info;
    if (!VirtualQuery(reinterpret_cast<const void*>(code), &info, sizeof(info)) || info.State == MEM_FREE)
        return false;
    // A DLL is one allocation made of several regions.
    const void* allocation = info.AllocationBase;
    auto* region = static_cast<const uint8_t*>(allocation);
    while (VirtualQuery(region, &info, sizeof(info)) && info.AllocationBase == allocation) {
        const uint8_t* end = region + info.RegionSize;
        if (IsReadable(info))
            for (const uint8_t* p = region; p < end; ++p)
                if (RefersAt(p, end, target))
                    return true;
        region = end;
    }
    return false;
}
