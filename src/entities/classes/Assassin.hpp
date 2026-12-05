#pragma once

#include <string>

#include "entities/Character.hpp"

// Mucho daño y poca defensa. Habilidades: Viper Strike (veneno), Armor Piercer.
class Assassin : public Character {
public:
	Assassin(const std::string& name, Position pos, char sprite);

	PlayerClass GetClass() const override {
		return PlayerClass::ASSASSIN;
	}
};
