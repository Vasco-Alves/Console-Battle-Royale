#pragma once

#include <string>
#include <vector>
#include <memory>

#include "../core/GameObject.hpp"

#include "../items/Weapon.hpp"
#include "../items/Armor.hpp"
#include "../items/Consumable.hpp"
#include "../items/Ability.hpp"

class Character : public GameObject {
public:
	Character(const std::string& name, char sprite, Position pos, int maxHp, int atk, int def, int range)
		: GameObject(sprite, pos),
		m_name(name),
		m_maxHp(maxHp),
		m_currentHp(maxHp),
		m_attack(atk),
		m_defense(def),
		m_range(range) {

		m_inventory.resize(5);
	}

	virtual ~Character() = default;

	// --- Habilidades ---

	void UpdateAbilities() {
		for (auto& ability : m_abilities)
			if (ability) ability->UpdateCooldown();
	}

	int GetAbilityRangeBonus(int index) const {
		if (index < 0 || index >= m_abilities.size() || !m_abilities[index])
			return 0;
		return m_abilities[index]->GetRangeBonus();
	}

	bool AbilityRequiresTarget(int index) const {
		if (index < 0 || index >= m_abilities.size() || !m_abilities[index])
			return true;
		return m_abilities[index]->RequiresTarget();
	}

	std::string TryUseAbility(int index, Character* target) {
		if (index < 0 || index >= m_abilities.size() || !m_abilities[index])
			return "Invalid ability slot.";
		return m_abilities[index]->TryUse(*this, target);
	}

	// --- Ítems ---

	std::string TryPickUpWeapon(std::unique_ptr<Weapon> newWeapon) {
		if (!m_weapon) {
			std::string msg = m_name + " found " + newWeapon->GetName() + "!";
			m_weapon = std::move(newWeapon);
			return msg;
		}

		// Upgrade si es mejor
		if (newWeapon->GetAtkBonus() > m_weapon->GetAtkBonus()) {
			std::string msg = m_name + " upgraded to " + newWeapon->GetName() + " (Atk +" + std::to_string(newWeapon->GetAtkBonus()) + ")!";
			m_weapon = std::move(newWeapon);
			return msg;
		}

		return m_name + " found " + newWeapon->GetName() + " but left it (Worse stats).";
	}

	std::string TryPickUpArmor(std::unique_ptr<Armor> newArmor) {
		if (!m_armor) {
			std::string msg = m_name + " found " + newArmor->GetName() + "!";
			m_armor = std::move(newArmor);
			return msg;
		}

		// Upgrade si es mejor
		if (newArmor->GetDefBonus() > m_armor->GetDefBonus()) {
			std::string msg = m_name + " upgraded to " + newArmor->GetName() + " (Def +" + std::to_string(newArmor->GetDefBonus()) + ")!";
			m_armor = std::move(newArmor);
			return msg;
		}

		return m_name + " found " + newArmor->GetName() + " but left it (Worse stats).";
	}

	std::string TryPickUpConsumable(std::unique_ptr<Consumable> newItem, const ConsumableType type) {
		// TODO: Possible futura implementación: loot vacío
		if (!newItem)
			return m_name + " found nothing.";

		// 1. Auto-uso si es aplicable
		if (type == ConsumableType::HEALTH_POTION && m_currentHp < m_maxHp) {
			std::string msg = m_name + " found and used " + newItem->GetName() + "!";
			newItem->Use(*this);
			return msg;
		}

		// 2. Añadir al inventario
		for (size_t i = 0; i < m_inventory.size(); ++i) {
			if (m_inventory[i] == nullptr) {
				m_inventory[i] = std::move(newItem);
				return m_name + " picked up " + m_inventory[i]->GetName() + ".";
			}
		}

		return m_name + " found " + newItem->GetName() + " but inventory is full!";
	}

	std::string TryUseConsumable(int slot) {
		if (slot < 0 || slot >= m_inventory.size() || !m_inventory[slot])
			return "Invalid consumable slot.";
		std::string msg = m_name + " used " + m_inventory[slot]->GetName() + "!";
		m_inventory[slot]->Use(*this);
		RemoveConsumable(slot);

		return msg;
	}

	// --- Ataque ---

	std::string Attack(Character& target) {
		int dmg = GetAttack();
		target.TakeDamage(dmg);
		std::string msg = m_name + " attacks " + target.GetName() + " for " + std::to_string(dmg) + " damage.";
		if (!target.IsAlive())
			msg += " " + target.GetName() + " has been slain!";

		return msg;
	}

	// --- Efectos de Estado ---

	bool HasStatus(EffectType type) const {
		for (const auto& e : m_activeEffects)
			if (e.type == type)
				return true;

		return false;
	}

	void AddEffect(StatusEffect effect) {
		// Si ya tiene el efecto, actualizar duración
		if (HasStatus(effect.type)) {
			effect.duration = std::max(effect.duration, effect.duration);
			return;
		}

		m_activeEffects.push_back(effect);
	}

	void UpdateEffects() {
		for (auto it = m_activeEffects.begin(); it != m_activeEffects.end(); ) {

			if (it->type == EffectType::POISON)
				TakeDirectDamage(it->power);

			it->duration--;

			if (it->duration <= 0)
				it = m_activeEffects.erase(it);
			else
				++it;
		}
	}

	// --- Getters y setters ---

	void TakeDamage(int dmg) {
		int real = dmg - m_defense;
		if (real < 1) real = 1;

		m_currentHp -= real;
		if (m_currentHp < 0) m_currentHp = 0;
	}

	void TakeDirectDamage(int dmg) {
		m_currentHp -= dmg;
		if (m_currentHp < 0) m_currentHp = 0;
	}

	void Heal(int amount) {
		m_currentHp += amount;
		if (m_currentHp > m_maxHp) m_currentHp = m_maxHp;
	}

	int GetHP() const {
		return m_currentHp;
	}

	int GetMaxHP() const {
		return m_maxHp;
	}

	const std::string& GetName() const {
		return m_name;
	}

	int GetAttack() const {
		int bonus = m_weapon ? m_weapon->GetAtkBonus() : 0;
		for (const auto& e : m_activeEffects)
			if (e.type == EffectType::ATTACK_BOOST)
				bonus += e.power;
		return m_attack + bonus;
	}

	bool IsAlive() const {
		return m_currentHp > 0;
	}

	int GetDefense() const {
		int bonus = m_armor ? m_armor->GetDefBonus() : 0;
		for (const auto& e : m_activeEffects)
			if (e.type == EffectType::DEFENSE_BOOST)
				bonus += e.power;
		return m_defense + bonus;
	}

	int GetRange() const {
		int bonus = m_weapon ? m_weapon->GetRangeBonus() : 0;
		return m_range + bonus;
	}

	Weapon* GetWeapon() const {
		return m_weapon.get();
	}

	void EquipWeapon(std::unique_ptr<Weapon> newWeapon) {
		m_weapon = std::move(newWeapon);
	}

	Armor* GetArmor() const {
		return m_armor.get();
	}

	void EquipArmor(std::unique_ptr<Armor> newArmor) {
		m_armor = std::move(newArmor);
	}

	void EquipConsumable(std::unique_ptr<Consumable> newConsumable) {
		// Buscar el primer hueco libre
		for (size_t i = 0; i < m_inventory.size(); ++i) {
			if (m_inventory[i] == nullptr) {
				m_inventory[i] = std::move(newConsumable);
				return;
			}
		}

		// TODO: Si no hay hueco libre, preguntar cuál reemplazar
	}

	virtual std::string GetClassName() const = 0;

	std::string GetInventoryItemName(int index) const {
		if (index < 0 || index >= m_inventory.size() || !m_inventory[index])
			return "---"; // Slot vacío
		return m_inventory[index]->GetName();
	}

	int GetInventorySize() const {
		return (int)m_inventory.size();
	}

	std::string GetAbilityName(int index) const {
		if (index < 0 || index >= m_abilities.size() || !m_abilities[index])
			return "---";
		return m_abilities[index]->GetName();
	}

	int GetAbilitySize() const {
		return (int)m_abilities.size();
	}

	Consumable* GetConsumable(int slot) const {
		if (slot < 0 || slot >= m_inventory.size()) return nullptr;
		return m_inventory[slot].get();
	}

	void RemoveConsumable(int slot) {
		if (slot < 0 || slot >= m_inventory.size()) return;
		m_inventory[slot] = nullptr;
	}

protected:
	std::string m_name;
	int m_maxHp;
	int m_currentHp;
	int m_attack;
	int m_defense;
	int m_range;

	std::unique_ptr<Weapon> m_weapon;
	std::unique_ptr<Armor> m_armor;

	std::vector<std::unique_ptr<Consumable>> m_inventory;
	std::vector<std::unique_ptr<Ability>> m_abilities;
	std::vector<StatusEffect> m_activeEffects;
};