#include "items/Ability.hpp"

#include <utility>

Ability::Ability(std::string name, int cooldown) : m_name(std::move(name)), m_maxCooldown(cooldown) {}

void Ability::UpdateCooldown() {
	if (m_currentCooldown > 0)
		m_currentCooldown--;
}

std::string Ability::TryUse(Character& user, Character* target) {
	if (!IsReady())
		return m_name + " is on cooldown (" + std::to_string(m_currentCooldown) + " turns left).";

	std::string msg = Execute(user, target);
	m_currentCooldown = m_maxCooldown;
	return msg;
}
