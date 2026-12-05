#pragma once

#include <string>

#include "items/Ability.hpp"

// --- Warrior ---

// Golpe al 150% del ataque
class HeavyStrike : public Ability {
public:
	HeavyStrike() : Ability("Heavy Strike", 4) {}

protected:
	std::string Execute(Character& user, Character* target) override;
};

// +3 ataque y +3 defensa durante 3 turnos
class BattleCry : public Ability {
public:
	BattleCry() : Ability("Battle Cry", 5) {}

	bool RequiresTarget() const override {
		return false;
	}

protected:
	std::string Execute(Character& user, Character* target) override;
};

// --- Assassin ---

// Ataque normal que además envenena (5 de daño durante 3 turnos)
class ViperStrike : public Ability {
public:
	ViperStrike() : Ability("Viper Strike", 4) {}

protected:
	std::string Execute(Character& user, Character* target) override;
};

// 15 de daño directo, ignorando la defensa
class ArmorPiercer : public Ability {
public:
	ArmorPiercer() : Ability("Armor Piercer", 4) {}

protected:
	std::string Execute(Character& user, Character* target) override;
};

// --- Ranger ---

// Disparo al 150% del ataque con +3 de alcance
class Snipe : public Ability {
public:
	Snipe() : Ability("Headshot", 7) {}

	int GetRangeBonus() const override {
		return 3;
	}

protected:
	std::string Execute(Character& user, Character* target) override;
};

// Dos flechas al 70% del ataque
// TODO: cambiar a atacar múltiples objetivos en vez de dos veces al mismo
class MultiShot : public Ability {
public:
	MultiShot() : Ability("Double Shot", 3) {}

protected:
	std::string Execute(Character& user, Character* target) override;
};
