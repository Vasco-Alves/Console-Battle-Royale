#pragma once

#include <random>

#include "../core/GameTypes.hpp"

class LootGenerator {
public:
	static LootType GetRandomLootType(std::mt19937& rng) {
		std::uniform_int_distribution<int> dist(1, 100);
		int roll = dist(rng);

		if (roll <= GameConfig::LootProbabilities::CONSUMABLE_CHANCE)	return LootType::CONSUMABLE; // 0-40 -> 40%
		if (roll <= GameConfig::LootProbabilities::ARMOR_CHANCE)		return LootType::ARMOR;    // 41-70 -> 30%

		return LootType::WEAPON; // 71-100 -> 30%
	}

	static WeaponType GetRandomWeaponType(std::mt19937& rng, const std::string& className) {
		if (className == "Ranger") return GetRandomBowType(rng);
		return GetRandomSwordType(rng);
	}

	static WeaponType GetRandomSwordType(std::mt19937& rng) {
		std::uniform_int_distribution<int> dist(1, 100);
		int roll = dist(rng);

		if (roll <= 50)	return WeaponType::WOODSWORD; // 0-50 -> 50%
		if (roll <= 80)	return WeaponType::IRONSWORD; // 51-80 -> 30%

		return WeaponType::STEELSWORD; // 81-100 -> 20%
	}

	static WeaponType GetRandomBowType(std::mt19937& rng) {
		std::uniform_int_distribution<int> dist(1, 100);
		int roll = dist(rng);

		if (roll <= 50)	return WeaponType::OLDBOW;
		if (roll <= 80)	return WeaponType::RECURVEBOW;

		return WeaponType::GREATBOW;
	}

	static ArmorType GetRandomArmorType(std::mt19937& rng) {
		std::uniform_int_distribution<int> dist(1, 100);
		int roll = dist(rng);

		if (roll <= 50)	return ArmorType::LEATHER;
		if (roll <= 80)	return ArmorType::CHAINMAIL;

		return ArmorType::PLATE;
	}

	static ConsumableType GetRandomConsumableType(std::mt19937& rng) {
		std::uniform_int_distribution<int> dist(0, 100);

		if (dist(rng) < 30) return ConsumableType::TELEPORT_SCROLL;

		return ConsumableType::HEALTH_POTION;
	}
};
