#pragma once

#include <string>

#include "entities/Character.hpp"

// Tanque: mucha vida y defensa. Habilidades: Heavy Strike, Battle Cry.
class Warrior : public Character {
public:
	Warrior(const std::string& name, Position pos, char sprite);

	PlayerClass GetClass() const override {
		return PlayerClass::WARRIOR;
	}
};
