#pragma once

#include "../Consumable.hpp"
#include "../../entities/Character.hpp"

class HealthPotion : public Consumable {
public:
	HealthPotion(int healAmount) : Consumable("Health Potion"), m_healAmount(healAmount) {}

	void Use(Character& target) override {
		target.Heal(m_healAmount);
	}

	int GetHealAmount() const {
		return m_healAmount;
	}

private:
	int m_healAmount;
};

class TeleportScroll : public Consumable {
public:
	TeleportScroll(int mapW, int mapH) : Consumable("Teleport Scroll"), m_width(mapW), m_height(mapH) {}

	void Use(Character& target) override {
		int x = std::rand() % m_width;
		int y = std::rand() % m_height;
		target.SetPosition({ x, y });
	}

private:
	int m_width, m_height;
};