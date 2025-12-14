#pragma once

#include "GameTypes.hpp"

#include "../entities/Character.hpp"

class SafeZoneManager {
public:
	SafeZoneManager(int w, int h, int numPlayers)
		: m_zone{ 0, 0, w - 1, h - 1 },
		m_damage(5),
		m_startRound(20),
		m_roundsPerShrink(5) {
	}

	void Update(int currentRound) {
		if (currentRound < m_startRound) return;

		if (currentRound % m_roundsPerShrink == 0) {
			Shrink();
		}
	}

	void ApplyDamage(Character& ch) const {
		Position pos = ch.GetPosition();
		if (!IsInside(pos))
			ch.TakeDamage(m_damage);
	}

	bool IsInside(const Position& p) const {
		return p.x >= m_zone.minX && p.x <= m_zone.maxX &&
			p.y >= m_zone.minY && p.y <= m_zone.maxY;
	}

	Position GetCenter() const {
		return { (m_zone.minX + m_zone.maxX) / 2, (m_zone.minY + m_zone.maxY) / 2 };
	}

	const SafeZone& GetZone() const {
		return m_zone;
	}

	int GetStartRound() const {
		return m_startRound;
	}

private:
	SafeZone m_zone;
	int m_damage;
	int m_startRound;
	int m_roundsPerShrink;

	void Shrink() {
		if (m_zone.minX < m_zone.maxX) m_zone.minX++;
		if (m_zone.minY < m_zone.maxY) m_zone.minY++;
		if (m_zone.maxX > m_zone.minX) m_zone.maxX--;
		if (m_zone.maxY > m_zone.minY) m_zone.maxY--;
	}
};