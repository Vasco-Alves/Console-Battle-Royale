#include "items/factories/ConsumableFactory.hpp"

#include <utility>

#include "core/GameConfig.hpp"

std::unique_ptr<Consumable> ConsumableFactory::CreateConsumable(ConsumableType type, TeleportScroll::DestinationPicker pickDestination) {
	switch (type) {
	case ConsumableType::HEALTH_POTION:		return std::make_unique<HealthPotion>(GameConfig::Items::HEALTH_POTION_HEAL);
	case ConsumableType::TELEPORT_SCROLL:	return std::make_unique<TeleportScroll>(std::move(pickDestination));
	}
	return nullptr;
}
