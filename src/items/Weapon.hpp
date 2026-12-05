#pragma once

#include <string>
#include <utility>

class Weapon {
public:
	Weapon(std::string name, int atkBonus, int rangeBonus)
		: m_name(std::move(name)), m_atkBonus(atkBonus), m_rangeBonus(rangeBonus) {}

	const std::string& GetName() const {
		return m_name;
	}

	int GetAtkBonus() const {
		return m_atkBonus;
	}

	int GetRangeBonus() const {
		return m_rangeBonus;
	}

private:
	std::string m_name;
	int m_atkBonus;
	int m_rangeBonus;
};
