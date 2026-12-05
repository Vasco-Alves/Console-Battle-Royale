#pragma once

#include <random>

#include "core/GameTypes.hpp"

// Tiradas de loot. Las probabilidades están en GameConfig::Loot.
class LootGenerator {
public:
	static LootType GetRandomLootType(std::mt19937& rng);

	// Los Rangers encuentran arcos; el resto, espadas
	static WeaponType GetRandomWeaponType(std::mt19937& rng, PlayerClass playerClass);
	static ArmorType GetRandomArmorType(std::mt19937& rng);
	static ConsumableType GetRandomConsumableType(std::mt19937& rng);

private:
	static WeaponType GetRandomSwordType(std::mt19937& rng);
	static WeaponType GetRandomBowType(std::mt19937& rng);
	static int RollPercent(std::mt19937& rng);
};
