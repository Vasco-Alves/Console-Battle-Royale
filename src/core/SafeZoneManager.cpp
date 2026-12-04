#include "core/SafeZoneManager.hpp"

#include "core/GameConfig.hpp"
#include "entities/Character.hpp"

SafeZoneManager::SafeZoneManager(int w, int h)
	: m_zone{ 0, 0, w - 1, h - 1 },
	m_damage(GameConfig::Storm::DAMAGE),
	m_startRound(GameConfig::Storm::START_ROUND),
	m_roundsPerShrink(GameConfig::Storm::ROUNDS_PER_SHRINK) {
}

bool SafeZoneManager::Update(int currentRound) {
	if (currentRound < m_startRound)
		return false;

	if (currentRound % m_roundsPerShrink != 0)
		return false;

	return Shrink();
}

int SafeZoneManager::ApplyDamage(Character& ch) const {
	if (IsInside(ch.GetPosition()))
		return 0;

	// La tormenta ignora la armadura
	ch.TakeDirectDamage(m_damage);
	return m_damage;
}

bool SafeZoneManager::Shrink() {
	SafeZone before = m_zone;

	if (m_zone.minX < m_zone.maxX) m_zone.minX++;
	if (m_zone.minY < m_zone.maxY) m_zone.minY++;
	if (m_zone.maxX > m_zone.minX) m_zone.maxX--;
	if (m_zone.maxY > m_zone.minY) m_zone.maxY--;

	return before.minX != m_zone.minX || before.minY != m_zone.minY
		|| before.maxX != m_zone.maxX || before.maxY != m_zone.maxY;
}
