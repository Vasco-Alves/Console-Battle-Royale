#pragma once

#include <memory>

#include "core/GameTypes.hpp"
#include "items/consumables/ConcreteConsumables.hpp"

class ConsumableFactory {
public:
	// pickDestination solo se usa para los pergaminos de teletransporte
	static std::unique_ptr<Consumable> CreateConsumable(ConsumableType type, TeleportScroll::DestinationPicker pickDestination);
};
