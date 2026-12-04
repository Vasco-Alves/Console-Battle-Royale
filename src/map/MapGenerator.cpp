#include "map/MapGenerator.hpp"

#include "core/GameConfig.hpp"
#include "core/GameTypes.hpp"

void MapGenerator::GenerateMap(Map& map, std::mt19937& rng) {
	Scatter(map, rng, GameConfig::MapGen::WALL_DENSITY_PERCENT, TileType::WALL);
	Scatter(map, rng, GameConfig::MapGen::LOOT_DENSITY_PERCENT, TileType::LOOT);
}

void MapGenerator::Scatter(Map& map, std::mt19937& rng, int densityPercent, char tileType) {
	int w = map.GetWidth();
	int h = map.GetHeight();
	int numTiles = (w * h * densityPercent) / 100;

	std::uniform_int_distribution<int> distX(0, w - 1);
	std::uniform_int_distribution<int> distY(0, h - 1);

	int placed = 0;
	int maxAttempts = numTiles * 10;

	for (int attempts = 0; placed < numTiles && attempts < maxAttempts; ++attempts) {
		int x = distX(rng);
		int y = distY(rng);

		if (map.At(x, y).GetSprite() == TileType::FLOOR) {
			map.At(x, y).SetSprite(tileType);
			++placed;
		}
	}
}
