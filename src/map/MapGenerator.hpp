#pragma once

#include <random>

#include "map/Map.hpp"

// Generación procedural: muros y loot repartidos uniformemente sobre casillas de suelo
class MapGenerator {
public:
	static void GenerateMap(Map& map, std::mt19937& rng);

private:
	static void Scatter(Map& map, std::mt19937& rng, int densityPercent, char tileType);
};
