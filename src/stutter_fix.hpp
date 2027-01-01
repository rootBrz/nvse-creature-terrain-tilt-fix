#pragma once

#include "game/character_controller.hpp"

// Call once per frame, before the game updates its timer.
void RememberFrameTime();

void CorrectSpeed(game::CharacterController& controller);
