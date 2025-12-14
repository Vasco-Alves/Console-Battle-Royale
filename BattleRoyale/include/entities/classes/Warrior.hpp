#pragma once

#include "../../core/GameTypes.hpp"
#include "../Character.hpp"
#include "../../items/abilities/ClassAbilities.hpp"

class Warrior : public Character {
public:
	static int s_count;

	Warrior(const std::string& name, Position& pos, char sprite)
		: Character(name, sprite, pos,
			GameConfig::Warrior::MAX_HP,
			GameConfig::Warrior::BASE_ATK,
			GameConfig::Warrior::BASE_DEF,
			GameConfig::Warrior::BASE_RANGE) {

		++s_count;

		m_abilities.push_back(std::make_unique<HeavyStrike>());
		m_abilities.push_back(std::make_unique<BattleCry>());
	}

	~Warrior() override {
		--s_count;
	}

	std::string GetClassName() const override {
		return "Warrior";
	}
};