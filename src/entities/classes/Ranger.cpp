#include "entities/classes/Ranger.hpp"

#include <memory>

#include "core/GameConfig.hpp"
#include "items/abilities/ClassAbilities.hpp"

Ranger::Ranger(const std::string& name, Position pos, char sprite)
	: Character(name, sprite, pos,
		GameConfig::Ranger::MAX_HP,
		GameConfig::Ranger::BASE_ATK,
		GameConfig::Ranger::BASE_DEF,
		GameConfig::Ranger::BASE_RANGE) {

	AddAbility(std::make_unique<MultiShot>());
	AddAbility(std::make_unique<Snipe>());
}
