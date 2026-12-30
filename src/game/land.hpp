#pragma once

#include "game/addresses.hpp"
#include "game/memory.hpp"

namespace game {

struct Position {
    float x;
    float y;
    float z;
};
static_assert(sizeof(Position) == 0xC);

struct Land;

// The full size is not needed: only the start is declared.
struct Cell {
    uint8_t pad00[0x4C];
    Land* land;
};
static_assert(offsetof(Cell, land) == 0x4C);
static_assert(sizeof(Cell) == 0x50);

// False if the cell has no land or the position is outside it.
inline bool GetLandHeight(const Cell& cell, const Position& position, float& height) {
    return cell.land && ThisCall<bool>(addr::kGetLandHeight, cell.land, &position, &height);
}

} // namespace game
