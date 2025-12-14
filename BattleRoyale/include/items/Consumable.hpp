#pragma once

#include <string>

class Character;

class Consumable {
public:
	Consumable(const std::string& name) : m_name(name) {}

	virtual ~Consumable() = default;

	std::string GetName() const {
		return m_name;
	}

	virtual void Use(Character& target) = 0;

protected:
	std::string m_name;
};