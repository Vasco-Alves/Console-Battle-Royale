#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/GameObject.hpp"
#include "core/GameTypes.hpp"
#include "items/Ability.hpp"
#include "items/Armor.hpp"
#include "items/Consumable.hpp"
#include "items/Weapon.hpp"

class Character : public GameObject {
public:
	Character(const std::string& name, char sprite, Position pos, int maxHp, int atk, int def, int range);
	virtual ~Character() = default;

	Character(const Character&) = delete;
	Character& operator=(const Character&) = delete;

	virtual PlayerClass GetClass() const = 0;

	const char* GetClassName() const {
		return ToString(GetClass());
	}

	// --- Habilidades ---

	void UpdateAbilities();
	const Ability* GetAbility(int index) const;	// nullptr si el hueco no existe
	std::string TryUseAbility(int index, Character* target);

	int GetAbilityCount() const {
		return static_cast<int>(m_abilities.size());
	}

	// --- Ítems ---

	std::string TryPickUpWeapon(std::unique_ptr<Weapon> newWeapon);
	std::string TryPickUpArmor(std::unique_ptr<Armor> newArmor);
	std::string TryPickUpConsumable(std::unique_ptr<Consumable> newItem);
	std::string TryUseConsumable(int slot);
	const Consumable* GetConsumable(int slot) const;	// nullptr si el hueco está vacío

	int GetInventorySize() const {
		return static_cast<int>(m_inventory.size());
	}

	const Weapon* GetWeapon() const {
		return m_weapon.get();
	}

	const Armor* GetArmor() const {
		return m_armor.get();
	}

	void EquipWeapon(std::unique_ptr<Weapon> newWeapon) {
		m_weapon = std::move(newWeapon);
	}

	void EquipArmor(std::unique_ptr<Armor> newArmor) {
		m_armor = std::move(newArmor);
	}

	// --- Combate ---

	std::string Attack(Character& target);

	// Daño reducido por la defensa total (base + armadura + buffs), mínimo 1. Devuelve el daño recibido.
	int TakeDamage(int dmg);
	void TakeDirectDamage(int dmg);
	void Heal(int amount);

	// --- Efectos de estado ---

	bool HasStatus(EffectType type) const;
	void AddEffect(const StatusEffect& effect);	// Si ya existe, renueva la duración
	void UpdateEffects();

	const std::vector<StatusEffect>& GetEffects() const {
		return m_activeEffects;
	}

	// --- Estadísticas ---

	const std::string& GetName() const {
		return m_name;
	}

	int GetHP() const {
		return m_currentHp;
	}

	int GetMaxHP() const {
		return m_maxHp;
	}

	bool IsAlive() const {
		return m_currentHp > 0;
	}

	int GetAttack() const;
	int GetDefense() const;
	int GetRange() const;

protected:
	void AddAbility(std::unique_ptr<Ability> ability) {
		m_abilities.push_back(std::move(ability));
	}

private:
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
