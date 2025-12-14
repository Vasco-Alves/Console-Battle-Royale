#pragma once

#include "Character.hpp"
#include "classes/Warrior.hpp"
#include "classes/Assassin.hpp"
#include "classes/Ranger.hpp"

class PlayerFactory {
public:
	static std::unique_ptr<Character> Create(PlayerClass classId, const std::string& name, Position& pos, char sprite) {
		switch (classId) {
		case PlayerClass::WARRIOR:  return std::make_unique<Warrior>(name, pos, sprite);
		case PlayerClass::ASSASSIN: return std::make_unique<Assassin>(name, pos, sprite);
		case PlayerClass::RANGER:   return std::make_unique<Ranger>(name, pos, sprite);
		default: return nullptr;
		}
	}
};