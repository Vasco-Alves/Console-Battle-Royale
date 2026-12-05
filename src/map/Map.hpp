#pragma once

#include <vector>

#include "core/GameObject.hpp"
#include "core/GameTypes.hpp"

// Cuadrícula de casillas (suelo, muro o loot)
class Map {
public:
	Map(int w, int h);

	int GetWidth() const {
		return m_width;
	}

	int GetHeight() const {
		return m_height;
	}

	// Fuera del mapa devuelve un muro ficticio
	GameObject& At(int x, int y);
	const GameObject& At(int x, int y) const;

	bool IsInsideMap(int x, int y) const {
		return x >= 0 && x < m_width && y >= 0 && y < m_height;
	}

	bool IsObstacle(int x, int y) const;

private:
	int m_width;
	int m_height;
	std::vector<GameObject> m_mapData;

	// Objeto nulo para accesos fuera de rango
	mutable GameObject m_nullObj{ TileType::WALL, { -1, -1 } };
};
