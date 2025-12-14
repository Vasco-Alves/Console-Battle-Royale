#pragma once

#include <random>
#include <algorithm>

#include "../core/GameTypes.hpp"
#include "Map.hpp"

class MapGenerator {
public:
	static void GenerateMap(Map& map, std::mt19937& rng) {
		Generate(map, rng, 10, TileType::WALL); // 10% del mapa con paredes
		Generate(map, rng, 1, TileType::LOOT);  // 1% del mapa con loot
	}

private:
	static void Generate(Map& map, std::mt19937& rng, int densityPercent, char tileType) {
		int w = map.GetWidth();
		int h = map.GetHeight();

		int area = w * h;
		int numTiles = (area * densityPercent) / 100;

		std::uniform_int_distribution<int> distX(0, w - 1);
		std::uniform_int_distribution<int> distY(0, h - 1);

		int placed = 0;
		int attempts = 0;
		int maxAttempts = numTiles * 10;

		while (placed < numTiles && attempts < maxAttempts) {
			++attempts;
			int x = distX(rng);
			int y = distY(rng);

			if (map.At(x, y).GetSprite() == TileType::FLOOR) {
				map.At(x, y).SetSprite(tileType);
				++placed;
			}
		}
	}
};