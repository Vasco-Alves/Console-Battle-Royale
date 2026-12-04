#include "map/Map.hpp"

#include <cstddef>

Map::Map(int w, int h)
	: m_width(w),
	m_height(h),
	m_mapData(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), GameObject(TileType::FLOOR, { 0, 0 })) {

	for (int y = 0; y < m_height; ++y)
		for (int x = 0; x < m_width; ++x)
			At(x, y).SetPosition({ x, y });
}

GameObject& Map::At(int x, int y) {
	if (!IsInsideMap(x, y)) {
		m_nullObj = GameObject(TileType::WALL, { -1, -1 });
		return m_nullObj;
	}
	return m_mapData[static_cast<std::size_t>(y) * m_width + x];
}

const GameObject& Map::At(int x, int y) const {
	if (!IsInsideMap(x, y)) {
		m_nullObj = GameObject(TileType::WALL, { -1, -1 });
		return m_nullObj;
	}
	return m_mapData[static_cast<std::size_t>(y) * m_width + x];
}

bool Map::IsObstacle(int x, int y) const {
	if (!IsInsideMap(x, y))
		return true;
	return At(x, y).GetSprite() == TileType::WALL;
}
