#pragma once

#include <random>

#include "../../core/GameTypes.hpp"
#include "../consumables/ConcreteConsumables.hpp"

class ConsumableFactory {
public:
	static std::unique_ptr<Consumable> CreateConsumable(ConsumableType type, int mapW, int mapH) {
		switch (type) {
		case ConsumableType::HEALTH_POTION:		return std::make_unique<HealthPotion>(30);
		case ConsumableType::TELEPORT_SCROLL:	return std::make_unique<TeleportScroll>(mapW, mapH);
		default:								return nullptr;
		}
	}
};
