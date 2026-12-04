#include "entities/classes/Assassin.hpp"

#include <memory>

#include "core/GameConfig.hpp"
#include "items/abilities/ClassAbilities.hpp"

Assassin::Assassin(const std::string& name, Position pos, char sprite)
	: Character(name, sprite, pos,
		GameConfig::Assassin::MAX_HP,
		GameConfig::Assassin::BASE_ATK,
		GameConfig::Assassin::BASE_DEF,
		GameConfig::Assassin::BASE_RANGE) {

	AddAbility(std::make_unique<ViperStrike>());
	AddAbility(std::make_unique<ArmorPiercer>());
}
