#include "entities/classes/Warrior.hpp"

#include <memory>

#include "core/GameConfig.hpp"
#include "items/abilities/ClassAbilities.hpp"

Warrior::Warrior(const std::string& name, Position pos, char sprite)
	: Character(name, sprite, pos,
		GameConfig::Warrior::MAX_HP,
		GameConfig::Warrior::BASE_ATK,
		GameConfig::Warrior::BASE_DEF,
		GameConfig::Warrior::BASE_RANGE) {

	AddAbility(std::make_unique<HeavyStrike>());
	AddAbility(std::make_unique<BattleCry>());
}
