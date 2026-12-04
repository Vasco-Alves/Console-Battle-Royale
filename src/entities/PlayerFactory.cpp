#include "entities/PlayerFactory.hpp"

#include "entities/classes/Assassin.hpp"
#include "entities/classes/Ranger.hpp"
#include "entities/classes/Warrior.hpp"

std::unique_ptr<Character> PlayerFactory::Create(PlayerClass playerClass, const std::string& name, Position pos, char sprite) {
	switch (playerClass) {
	case PlayerClass::WARRIOR:	return std::make_unique<Warrior>(name, pos, sprite);
	case PlayerClass::ASSASSIN:	return std::make_unique<Assassin>(name, pos, sprite);
	case PlayerClass::RANGER:	return std::make_unique<Ranger>(name, pos, sprite);
	}
	return nullptr;
}
