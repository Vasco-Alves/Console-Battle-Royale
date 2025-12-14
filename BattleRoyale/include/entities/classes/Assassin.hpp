#pragma once

#include "../../core/GameTypes.hpp"
#include "../Character.hpp"
#include "../../items/abilities/ClassAbilities.hpp"

class Assassin : public Character {
public:
	static int s_count;

	Assassin(const std::string& name, Position& pos, char sprite)
		: Character(name, sprite, pos,
			GameConfig::Assassin::MAX_HP,
			GameConfig::Assassin::BASE_ATK,
			GameConfig::Assassin::BASE_DEF,
			GameConfig::Assassin::BASE_RANGE) {

		++s_count;

		m_abilities.push_back(std::make_unique<ViperStrike>());
		m_abilities.push_back(std::make_unique<ArmorPiercer>());
	}

	~Assassin() override {
		--s_count;
	}

	std::string GetClassName() const override {
		return "Assassin";
	}
};