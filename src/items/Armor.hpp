#pragma once

#include <string>
#include <utility>

class Armor {
public:
	Armor(std::string name, int defBonus) : m_name(std::move(name)), m_defBonus(defBonus) {}

	const std::string& GetName() const {
		return m_name;
	}

	int GetDefBonus() const {
		return m_defBonus;
	}

private:
	std::string m_name;
	int m_defBonus;
};
