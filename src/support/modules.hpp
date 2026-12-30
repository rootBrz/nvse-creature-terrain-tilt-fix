// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <cstdint>

// False outside any DLL.
bool ModuleNameAt(uintptr_t address, char* name, uint32_t size);

// Whether the DLL or memory block around code holds target's address, or a call or jump to it.
bool RefersTo(uintptr_t code, uintptr_t target);
