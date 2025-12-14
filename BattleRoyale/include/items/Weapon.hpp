#pragma once

#include <string>

class Weapon {
public:
	Weapon(const std::string& name, int atkBonus, int rangeBonus) :m_name(name), m_atkBonus(atkBonus), m_rangeBonus(rangeBonus) {}

	std::string GetName() const {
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
