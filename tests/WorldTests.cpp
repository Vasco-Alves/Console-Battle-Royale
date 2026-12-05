#include <doctest/doctest.h>

#include <random>
#include <set>

#include "TestHelpers.hpp"
#include "core/GameConfig.hpp"
#include "core/SafeZoneManager.hpp"
#include "items/factories/ArmorFactory.hpp"
#include "map/LootGenerator.hpp"
#include "map/Map.hpp"
#include "map/MapGenerator.hpp"

using namespace TestHelpers;

namespace {
	bool SameZone(const SafeZone& z, int minX, int minY, int maxX, int maxY) {
		return z.minX == minX && z.minY == minY && z.maxX == maxX && z.maxY == maxY;
	}

	bool IsBow(WeaponType type) {
		return type == WeaponType::OLDBOW || type == WeaponType::RECURVEBOW || type == WeaponType::GREATBOW;
	}
}

TEST_SUITE("SafeZoneManager") {
	TEST_CASE("the safe zone starts as the whole map") {
		SafeZoneManager zone(25, 20);
		CHECK(SameZone(zone.GetZone(), 0, 0, 24, 19));
		CHECK(zone.IsInside({ 0, 0 }));
		CHECK(zone.IsInside({ 24, 19 }));
		CHECK_FALSE(zone.IsInside({ 25, 0 }));
		CHECK(zone.GetStartRound() == GameConfig::Storm::START_ROUND);
	}

	TEST_CASE("the zone shrinks one tile per side every 5 rounds from round 20") {
		SafeZoneManager zone(25, 20);

		bool shrankEarly = false;
		for (int round = 1; round < 20; ++round)
			shrankEarly |= zone.Update(round);
		CHECK_FALSE(shrankEarly);

		CHECK(zone.Update(20));
		CHECK(SameZone(zone.GetZone(), 1, 1, 23, 18));

		for (int round = 21; round < 25; ++round) {
			CAPTURE(round);
			CHECK_FALSE(zone.Update(round));
		}

		CHECK(zone.Update(25));
		CHECK(SameZone(zone.GetZone(), 2, 2, 22, 17));
	}

	TEST_CASE("the zone never turns inside out and ends as a single tile") {
		SafeZoneManager zone(25, 20);

		bool valid = true;
		for (int round = 1; round <= 1000; ++round) {
			zone.Update(round);
			const SafeZone& z = zone.GetZone();
			valid &= z.minX <= z.maxX && z.minY <= z.maxY;
		}
		CHECK(valid);

		const SafeZone& z = zone.GetZone();
		CHECK(z.minX == z.maxX);
		CHECK(z.minY == z.maxY);
		CHECK_FALSE(zone.Update(1005));
	}

	TEST_CASE("the next shrink round counts from the storm start, every 5 rounds") {
		SafeZoneManager zone(25, 20);
		CHECK(zone.GetNextShrinkRound(1) == 20);
		CHECK(zone.GetNextShrinkRound(19) == 20);
		CHECK(zone.GetNextShrinkRound(20) == 25);
		CHECK(zone.GetNextShrinkRound(23) == 25);
		CHECK(zone.GetNextShrinkRound(25) == 30);
	}

	TEST_CASE("previewing a shrink does not change the zone") {
		SafeZoneManager zone(25, 20);
		CHECK(SameZone(zone.PreviewShrink(), 1, 1, 23, 18));
		CHECK(SameZone(zone.GetZone(), 0, 0, 24, 19));

		zone.Update(20);
		CHECK(zone.GetZone() == SafeZone{ 1, 1, 23, 18 });
		CHECK(SameZone(zone.PreviewShrink(), 2, 2, 22, 17));
	}

	TEST_CASE("a zone that cannot shrink any further has no next shrink") {
		SafeZoneManager zone(3, 3);
		zone.Update(20);	// 3x3 -> la casilla central
		CHECK(SameZone(zone.GetZone(), 1, 1, 1, 1));
		CHECK(zone.PreviewShrink() == zone.GetZone());
		CHECK(zone.GetNextShrinkRound(20) == -1);
	}

	TEST_CASE("storm damage only applies outside the zone and ignores armor") {
		SafeZoneManager zone(25, 20);
		zone.Update(GameConfig::Storm::START_ROUND);	// (0,0) queda fuera

		auto inside = MakeCharacter(PlayerClass::WARRIOR, { 5, 5 });
		auto outside = MakeCharacter(PlayerClass::WARRIOR, { 0, 0 });
		outside->EquipArmor(ArmorFactory::CreateArmor(ArmorType::PLATE));

		CHECK(zone.ApplyDamage(*inside) == 0);
		CHECK(inside->GetHP() == 100);
		CHECK(zone.ApplyDamage(*outside) == GameConfig::Storm::DAMAGE);
		CHECK(outside->GetHP() == 100 - GameConfig::Storm::DAMAGE);
	}
}

TEST_SUITE("Map") {
	TEST_CASE("a new map is all floor and each tile knows its position") {
		Map map(6, 4);
		CHECK(map.GetWidth() == 6);
		CHECK(map.GetHeight() == 4);
		CHECK(CountTiles(map, TileType::FLOOR) == 24);
		CHECK(map.At(5, 3).GetPosition() == Position{ 5, 3 });
	}

	TEST_CASE("outside the map counts as a wall") {
		Map map(6, 4);
		CHECK_FALSE(map.IsInsideMap(-1, 0));
		CHECK_FALSE(map.IsInsideMap(6, 0));
		CHECK_FALSE(map.IsInsideMap(0, 4));
		CHECK(map.IsObstacle(-1, 0));
		CHECK(map.IsObstacle(6, 3));
		CHECK(map.At(-1, -1).GetSprite() == TileType::WALL);
	}

	TEST_CASE("only walls block movement") {
		Map map(6, 4);
		map.At(1, 1).SetSprite(TileType::WALL);
		map.At(2, 2).SetSprite(TileType::LOOT);
		CHECK(map.IsObstacle(1, 1));
		CHECK_FALSE(map.IsObstacle(2, 2));
		CHECK_FALSE(map.IsObstacle(3, 3));
	}

	TEST_CASE("generation scatters walls and loot at the configured density") {
		Map map(25, 20);
		std::mt19937 rng(42);
		MapGenerator::GenerateMap(map, rng);

		CHECK(CountTiles(map, TileType::WALL) == 25 * 20 * GameConfig::MapGen::WALL_DENSITY_PERCENT / 100);
		CHECK(CountTiles(map, TileType::LOOT) == 25 * 20 * GameConfig::MapGen::LOOT_DENSITY_PERCENT / 100);
	}

	TEST_CASE("generation is reproducible with the same seed") {
		Map a(25, 20);
		Map b(25, 20);
		std::mt19937 rngA(7);
		std::mt19937 rngB(7);
		MapGenerator::GenerateMap(a, rngA);
		MapGenerator::GenerateMap(b, rngB);

		bool same = true;
		for (int y = 0; y < 20; ++y)
			for (int x = 0; x < 25; ++x)
				same &= a.At(x, y).GetSprite() == b.At(x, y).GetSprite();
		CHECK(same);
	}
}

TEST_SUITE("LootGenerator") {
	TEST_CASE("Rangers only find bows and the other classes only swords") {
		std::mt19937 rng(7);
		int wrong = 0;
		for (int i = 0; i < 200; ++i) {
			if (!IsBow(LootGenerator::GetRandomWeaponType(rng, PlayerClass::RANGER)))
				++wrong;
			if (IsBow(LootGenerator::GetRandomWeaponType(rng, PlayerClass::WARRIOR)))
				++wrong;
			if (IsBow(LootGenerator::GetRandomWeaponType(rng, PlayerClass::ASSASSIN)))
				++wrong;
		}
		CHECK(wrong == 0);
	}

	TEST_CASE("every kind of loot can drop") {
		std::mt19937 rng(7);
		std::set<LootType> lootTypes;
		std::set<ConsumableType> consumableTypes;
		std::set<ArmorType> armorTypes;
		for (int i = 0; i < 1000; ++i) {
			lootTypes.insert(LootGenerator::GetRandomLootType(rng));
			consumableTypes.insert(LootGenerator::GetRandomConsumableType(rng));
			armorTypes.insert(LootGenerator::GetRandomArmorType(rng));
		}
		CHECK(lootTypes.size() == 3);
		CHECK(consumableTypes.size() == 2);
		CHECK(armorTypes.size() == 3);
	}
}
