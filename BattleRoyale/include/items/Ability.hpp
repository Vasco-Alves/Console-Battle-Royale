#pragma once

#include <string>

class Character;

class Ability {
public:
	Ability(const std::string& name, int cooldown) : m_name(name), m_maxCooldown(cooldown), m_currentCooldown(0) {}

	virtual ~Ability() = default;

	void UpdateCooldown() {
		if (m_currentCooldown > 0)
			m_currentCooldown--;
	}

	std::string TryUse(Character& user, Character* target) {
		if (!IsReady())
			return m_name + " is on cooldown (" + std::to_string(m_currentCooldown) + " turns left).";

		std::string msg = Execute(user, target);
		m_currentCooldown = m_maxCooldown;

		return msg;
	}

	std::string GetName() const {
		return m_name;
	}

	int GetCooldown() const {
		return m_currentCooldown;
	}

	bool IsReady() const {
		return m_currentCooldown <= 0;
	}

	virtual int GetRangeBonus() const {
		return 0;
	}

	virtual bool RequiresTarget() const {
		return true;
	}

protected:
	std::string m_name;
	int m_maxCooldown;
	int m_currentCooldown;

	virtual std::string Execute(Character& user, Character* target) = 0;
};