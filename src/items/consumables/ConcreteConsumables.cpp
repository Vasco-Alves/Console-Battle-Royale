#include "items/consumables/ConcreteConsumables.hpp"

#include <utility>

#include "entities/Character.hpp"

void HealthPotion::Use(Character& target) {
	target.Heal(m_healAmount);
}

bool HealthPotion::UseOnPickup(const Character& picker) const {
	return picker.GetHP() < picker.GetMaxHP();
}

TeleportScroll::TeleportScroll(DestinationPicker pickDestination)
	: Consumable("Teleport Scroll"), m_pickDestination(std::move(pickDestination)) {}

void TeleportScroll::Use(Character& target) {
	if (m_pickDestination)
		target.SetPosition(m_pickDestination());
}
