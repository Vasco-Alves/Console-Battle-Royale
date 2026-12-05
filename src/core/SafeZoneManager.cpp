#include "core/SafeZoneManager.hpp"

#include <algorithm>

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

	SafeZone shrunk = Shrunk(m_zone);
	if (shrunk == m_zone)
		return false;

	m_zone = shrunk;
	return true;
}

int SafeZoneManager::GetNextShrinkRound(int currentRound) const {
	if (Shrunk(m_zone) == m_zone)
		return -1;

	// Primer múltiplo de m_roundsPerShrink que sea posterior a currentRound y no anterior al inicio
	int round = std::max(currentRound + 1, m_startRound);
	return ((round + m_roundsPerShrink - 1) / m_roundsPerShrink) * m_roundsPerShrink;
}

int SafeZoneManager::ApplyDamage(Character& ch) const {
	if (IsInside(ch.GetPosition()))
		return 0;

	// La tormenta ignora la armadura
	ch.TakeDirectDamage(m_damage);
	return m_damage;
}

SafeZone SafeZoneManager::Shrunk(SafeZone zone) {
	if (zone.minX < zone.maxX) zone.minX++;
	if (zone.minY < zone.maxY) zone.minY++;
	if (zone.maxX > zone.minX) zone.maxX--;
	if (zone.maxY > zone.minY) zone.maxY--;
	return zone;
}
