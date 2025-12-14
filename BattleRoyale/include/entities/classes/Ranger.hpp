#pragma once

#include "../../core/GameTypes.hpp"
#include "../Character.hpp"
#include "../../items/abilities/ClassAbilities.hpp"

class Ranger : public Character {
public:
	static int s_count;
	Ranger(const std::string& name, Position& pos, char sprite)
		: Character(name, sprite, pos,
			GameConfig::Ranger::MAX_HP,
			GameConfig::Ranger::BASE_ATK,
			GameConfig::Ranger::BASE_DEF,
			GameConfig::Ranger::BASE_RANGE) {

		++s_count;

		m_abilities.push_back(std::make_unique<MultiShot>());
		m_abilities.push_back(std::make_unique<Snipe>());
	}

	~Ranger() override {
		--s_count;
	}

	std::string GetClassName() const override {
		return "Ranger";
	}
};