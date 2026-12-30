#pragma once

#include "game/character_controller.hpp"

// Call once per frame.
void RememberFrameTime();

void CorrectSpeed(game::CharacterController& controller);
