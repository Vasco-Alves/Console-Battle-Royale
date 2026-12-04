#pragma once

#include <memory>
#include <string>

#include "core/GameTypes.hpp"
#include "entities/Character.hpp"

class PlayerFactory {
public:
	static std::unique_ptr<Character> Create(PlayerClass playerClass, const std::string& name, Position pos, char sprite);
};
