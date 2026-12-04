#pragma once

#include <string>

#include "entities/Character.hpp"

// Ataque a distancia. Habilidades: Snipe, MultiShot.
class Ranger : public Character {
public:
	Ranger(const std::string& name, Position pos, char sprite);

	PlayerClass GetClass() const override {
		return PlayerClass::RANGER;
	}
};
