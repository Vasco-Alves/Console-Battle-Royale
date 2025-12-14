#pragma once

#include <iostream>

#include "../Ability.hpp"
#include "../../entities/Character.hpp"

// --- Warrior ---
class HeavyStrike : public Ability {
public:
	HeavyStrike() : Ability("Heavy Strike", 4) {}
protected:
	const float DAMAGE_MULTIPLIER = 1.5f;

	std::string Execute(Character& user, Character* target) override {
		if (!target)
			return "No target!";

		int dmg = (int)(user.GetAttack() * DAMAGE_MULTIPLIER);
		target->TakeDamage(dmg);

		return user.GetName() + " crushes " + target->GetName() + " for " + std::to_string(dmg) + " DMG!";
	}
};

class BattleCry : public Ability {
public:
	BattleCry() : Ability("Battle Cry", 5) {}

	bool RequiresTarget() const override {
		return false;
	}

protected:
	std::string Execute(Character& user, Character* target) override {
		user.AddEffect({ EffectType::ATTACK_BOOST, 3, 3, "Rage" });			// Buff de Ataque (+3) por 3 turnos
		user.AddEffect({ EffectType::DEFENSE_BOOST, 3, 3, "Stone Skin" }); // Buff de Defensa (+3) por 3 turnos

		return user.GetName() + " roars! Atk/Def increased!";
	}
};

// --- Assassin ---
class ViperStrike : public Ability {
public:
	ViperStrike() : Ability("Viper Strike", 4) {}
protected:
	std::string Execute(Character& user, Character* target) override {
		if (!target) return "No target!";
		int dmg = user.GetAttack();
		target->TakeDamage(dmg);
		// Aplica Veneno: 5 daño por 3 turnos
		target->AddEffect({ EffectType::POISON, 3, 5, "Poison" });

		return user.GetName() + " poisons " + target->GetName() + "!";
	}
};

class ArmorPiercer : public Ability {
public:
	ArmorPiercer() : Ability("Armor Piercer", 4) {}
protected:
	std::string Execute(Character& user, Character* target) override {
		if (!target)
			return "No target!";

		// Daño directo a HP, ignorando defensa
		int dmg = 15; // Daño fijo alto
		target->TakeDirectDamage(dmg);

		return user.GetName() + " pierces armor of " + target->GetName() + " for " + std::to_string(dmg) + " true damage!";
	}
};

// --- Ranger ---
class Snipe : public Ability {
public:
	Snipe() : Ability("Headshot", 7) {}

	int GetRangeBonus() const override {
		return 3;
	}

protected:
	std::string Execute(Character& user, Character* target) override {
		if (!target)
			return "No target!";

		int dmg = (int)(user.GetAttack() * 1.5); // 150% daño
		target->TakeDamage(dmg);

		return user.GetName() + " snipes " + target->GetName() + "!";
	}
};

class MultiShot : public Ability {
public:
	MultiShot() : Ability("Double Shot", 3) {}

protected:
	// TODO: cambiar a atacar multiples objetivos en vez de dos veces al mismo
	std::string Execute(Character& user, Character* target) override {
		if (!target)
			return "No target!";

		int dmg = (int)(user.GetAttack() * 0.7); // 70% daño cada flecha
		target->TakeDamage(dmg);
		target->TakeDamage(dmg);

		return user.GetName() + " shoots twice at " + target->GetName() + "!";
	}
};