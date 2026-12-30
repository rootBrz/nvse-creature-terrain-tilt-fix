#pragma once

#include <cstddef>
#include <cstdint>

namespace game {

template <typename Result = void, typename... Args>
Result ThisCall(uintptr_t function, void* self, Args... args) {
    return reinterpret_cast<Result(__thiscall*)(void*, Args...)>(function)(self, args...);
}

template <typename Result = void, typename... Args>
Result CdeclCall(uintptr_t function, Args... args) {
    return reinterpret_cast<Result(__cdecl*)(Args...)>(function)(args...);
}

template <typename T>
T& At(uintptr_t address) {
    return *reinterpret_cast<T*>(address);
}

} // namespace game
