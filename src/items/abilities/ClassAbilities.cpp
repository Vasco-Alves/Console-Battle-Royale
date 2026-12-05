#include "items/abilities/ClassAbilities.hpp"

#include "entities/Character.hpp"

namespace {
	int Scaled(int attack, float multiplier) {
		return static_cast<int>(static_cast<float>(attack) * multiplier);
	}
}

// --- Warrior ---

std::string HeavyStrike::Execute(Character& user, Character* target) {
	if (!target)
		return "No target!";

	int dealt = target->TakeDamage(Scaled(user.GetAttack(), 1.5f));
	return user.GetName() + " crushes " + target->GetName() + " for " + std::to_string(dealt) + " damage!";
}

std::string BattleCry::Execute(Character& user, Character* /*target*/) {
	user.AddEffect({ EffectType::ATTACK_BOOST, 3, 3, "Rage" });
	user.AddEffect({ EffectType::DEFENSE_BOOST, 3, 3, "Stone Skin" });

	return user.GetName() + " roars! Attack and defense increased!";
}

// --- Assassin ---

std::string ViperStrike::Execute(Character& user, Character* target) {
	if (!target)
		return "No target!";

	int dealt = target->TakeDamage(user.GetAttack());
	target->AddEffect({ EffectType::POISON, 3, 5, "Poison" });

	return user.GetName() + " poisons " + target->GetName() + " for " + std::to_string(dealt) + " damage!";
}

std::string ArmorPiercer::Execute(Character& user, Character* target) {
	if (!target)
		return "No target!";

	const int dmg = 15;
	target->TakeDirectDamage(dmg);

	return user.GetName() + " pierces the armor of " + target->GetName() + " for " + std::to_string(dmg) + " true damage!";
}

// --- Ranger ---

std::string Snipe::Execute(Character& user, Character* target) {
	if (!target)
		return "No target!";

	int dealt = target->TakeDamage(Scaled(user.GetAttack(), 1.5f));
	return user.GetName() + " snipes " + target->GetName() + " for " + std::to_string(dealt) + " damage!";
}

std::string MultiShot::Execute(Character& user, Character* target) {
	if (!target)
		return "No target!";

	int arrow = Scaled(user.GetAttack(), 0.7f);
	int dealt = target->TakeDamage(arrow);
	dealt += target->TakeDamage(arrow);

	return user.GetName() + " shoots twice at " + target->GetName() + " for " + std::to_string(dealt) + " damage!";
}
