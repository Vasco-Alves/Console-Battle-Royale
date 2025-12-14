#pragma once

#include <string>

class Armor {
public:
	Armor(const std::string& name, int defBonus) : m_name(name), m_defBonus(defBonus) {}

	std::string GetName() const {
		return m_name;
	}

	int GetDefBonus() const {
		return m_defBonus;
	}

private:
	std::string m_name;
	int m_defBonus;
};
