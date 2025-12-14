#pragma once

#include <vector>

#include "../core/GameObject.hpp"
#include "../core/GameTypes.hpp"

class Map {
public:
	Map(int w, int h) : m_width(w), m_height(h), m_mapData(w* h, GameObject(TileType::FLOOR, { 0, 0 })) {
		for (int y = 0; y < m_height; ++y)
			for (int x = 0; x < m_width; ++x)
				At(x, y).SetPosition({ x, y });
	}

	~Map() = default;

	int GetWidth() const {
		return m_width;
	}

	int GetHeight() const {
		return m_height;
	}

	GameObject& At(int x, int y) {
		if (!IsInsideMap(x, y)) {
			m_nullObj = GameObject(TileType::WALL, { -1, -1 });
			return m_nullObj;
		}
		return m_mapData[y * m_width + x];
	}

	const GameObject& At(int x, int y) const {
		if (!IsInsideMap(x, y)) {
			m_nullObj = GameObject(TileType::WALL, { -1, -1 });
			return m_nullObj;
		}
		return m_mapData[y * m_width + x];
	}

	bool IsInsideMap(int x, int y) const {
		return x >= 0 && x < m_width && y >= 0 && y < m_height;
	}

	bool IsObstacle(int x, int y) const {
		if (!IsInsideMap(x, y)) return true;
		return At(x, y).GetSprite() == TileType::WALL;
	}

	void ClearTile(int x, int y) {
		if (IsInsideMap(x, y)) At(x, y).SetSprite(TileType::FLOOR);
	}

private:
	int m_width;
	int m_height;
	std::vector<GameObject> m_mapData;

	// Objeto nulo para accesos fuera de rango
	mutable GameObject m_nullObj{ TileType::WALL, {-1,-1} };
};