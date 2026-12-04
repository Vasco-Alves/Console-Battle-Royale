#include "map/LootGenerator.hpp"

#include "core/GameConfig.hpp"

int LootGenerator::RollPercent(std::mt19937& rng) {
	std::uniform_int_distribution<int> dist(1, 100);
	return dist(rng);
}

LootType LootGenerator::GetRandomLootType(std::mt19937& rng) {
	int roll = RollPercent(rng);

	if (roll <= GameConfig::Loot::CONSUMABLE_CHANCE)	return LootType::CONSUMABLE;
	if (roll <= GameConfig::Loot::ARMOR_CHANCE)			return LootType::ARMOR;
	return LootType::WEAPON;
}

WeaponType LootGenerator::GetRandomWeaponType(std::mt19937& rng, PlayerClass playerClass) {
	if (playerClass == PlayerClass::RANGER)
		return GetRandomBowType(rng);
	return GetRandomSwordType(rng);
}

// Calidad común 50%, media 30%, alta 20%
WeaponType LootGenerator::GetRandomSwordType(std::mt19937& rng) {
	int roll = RollPercent(rng);

	if (roll <= 50)	return WeaponType::WOODSWORD;
	if (roll <= 80)	return WeaponType::IRONSWORD;
	return WeaponType::STEELSWORD;
}

WeaponType LootGenerator::GetRandomBowType(std::mt19937& rng) {
	int roll = RollPercent(rng);

	if (roll <= 50)	return WeaponType::OLDBOW;
	if (roll <= 80)	return WeaponType::RECURVEBOW;
	return WeaponType::GREATBOW;
}

ArmorType LootGenerator::GetRandomArmorType(std::mt19937& rng) {
	int roll = RollPercent(rng);

	if (roll <= 50)	return ArmorType::LEATHER;
	if (roll <= 80)	return ArmorType::CHAINMAIL;
	return ArmorType::PLATE;
}

ConsumableType LootGenerator::GetRandomConsumableType(std::mt19937& rng) {
	if (RollPercent(rng) <= GameConfig::Loot::TELEPORT_CHANCE)
		return ConsumableType::TELEPORT_SCROLL;
	return ConsumableType::HEALTH_POTION;
}
