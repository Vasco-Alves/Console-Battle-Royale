#pragma once

#include <functional>

#include "core/GameTypes.hpp"
#include "items/Consumable.hpp"

class HealthPotion : public Consumable {
public:
	explicit HealthPotion(int healAmount) : Consumable("Health Potion"), m_healAmount(healAmount) {}

	void Use(Character& target) override;

	// Se bebe al recogerla si falta vida
	bool UseOnPickup(const Character& picker) const override;

	int GetHealAmount() const {
		return m_healAmount;
	}

private:
	int m_healAmount;
};

class TeleportScroll : public Consumable {
public:
	// El juego decide el destino (una casilla libre), ya que el pergamino no conoce el mapa
	using DestinationPicker = std::function<Position()>;

	explicit TeleportScroll(DestinationPicker pickDestination);

	void Use(Character& target) override;

private:
	DestinationPicker m_pickDestination;
};
