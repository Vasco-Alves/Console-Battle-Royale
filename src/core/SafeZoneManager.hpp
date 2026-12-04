#pragma once

#include "core/GameTypes.hpp"

class Character;

// Zona segura que se reduce con las rondas; fuera de ella la tormenta hace daño
class SafeZoneManager {
public:
	SafeZoneManager(int w, int h);

	// Devuelve true si la zona se ha reducido en esta ronda
	bool Update(int currentRound);

	// Aplica el daño de la tormenta si el personaje está fuera; devuelve el daño causado
	int ApplyDamage(Character& ch) const;

	bool IsInside(const Position& p) const {
		return m_zone.Contains(p);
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

	bool Shrink();
};
