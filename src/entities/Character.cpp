#include "entities/Character.hpp"

#include <algorithm>
#include <utility>

#include "core/GameConfig.hpp"

Character::Character(const std::string& name, char sprite, Position pos, int maxHp, int atk, int def, int range)
	: GameObject(sprite, pos),
	m_name(name),
	m_maxHp(maxHp),
	m_currentHp(maxHp),
	m_attack(atk),
	m_defense(def),
	m_range(range) {

	m_inventory.resize(GameConfig::INVENTORY_SLOTS);
}

// --- Habilidades ---

void Character::UpdateAbilities() {
	for (auto& ability : m_abilities)
		if (ability)
			ability->UpdateCooldown();
}

const Ability* Character::GetAbility(int index) const {
	if (index < 0 || index >= GetAbilityCount())
		return nullptr;
	return m_abilities[index].get();
}

std::string Character::TryUseAbility(int index, Character* target) {
	if (index < 0 || index >= GetAbilityCount() || !m_abilities[index])
		return "Invalid ability slot.";
	return m_abilities[index]->TryUse(*this, target);
}

// --- Ítems ---

std::string Character::TryPickUpWeapon(std::unique_ptr<Weapon> newWeapon) {
	if (!newWeapon)
		return m_name + " found nothing.";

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

	return m_name + " found " + newWeapon->GetName() + " but left it (worse stats).";
}

std::string Character::TryPickUpArmor(std::unique_ptr<Armor> newArmor) {
	if (!newArmor)
		return m_name + " found nothing.";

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

	return m_name + " found " + newArmor->GetName() + " but left it (worse stats).";
}

std::string Character::TryPickUpConsumable(std::unique_ptr<Consumable> newItem) {
	if (!newItem)
		return m_name + " found nothing.";

	// 1. Auto-uso si es aplicable (p.ej. poción con vida incompleta)
	if (newItem->UseOnPickup(*this)) {
		std::string msg = m_name + " found and used " + newItem->GetName() + "!";
		newItem->Use(*this);
		return msg;
	}

	// 2. Añadir al primer hueco libre del inventario
	for (auto& slot : m_inventory) {
		if (!slot) {
			slot = std::move(newItem);
			return m_name + " picked up " + slot->GetName() + ".";
		}
	}

	return m_name + " found " + newItem->GetName() + " but the inventory is full!";
}

std::string Character::TryUseConsumable(int slot) {
	if (slot < 0 || slot >= GetInventorySize() || !m_inventory[slot])
		return "Invalid consumable slot.";

	// Se saca del inventario antes de usarlo para liberar el hueco
	std::unique_ptr<Consumable> item = std::move(m_inventory[slot]);
	std::string msg = m_name + " used " + item->GetName() + "!";
	item->Use(*this);
	return msg;
}

const Consumable* Character::GetConsumable(int slot) const {
	if (slot < 0 || slot >= GetInventorySize())
		return nullptr;
	return m_inventory[slot].get();
}

// --- Combate ---

std::string Character::Attack(Character& target) {
	int dealt = target.TakeDamage(GetAttack());
	return m_name + " attacks " + target.GetName() + " for " + std::to_string(dealt) + " damage.";
}

int Character::TakeDamage(int dmg) {
	int real = std::max(dmg - GetDefense(), 1);
	TakeDirectDamage(real);
	return real;
}

void Character::TakeDirectDamage(int dmg) {
	m_currentHp = std::max(m_currentHp - dmg, 0);
}

void Character::Heal(int amount) {
	m_currentHp = std::min(m_currentHp + amount, m_maxHp);
}

// --- Efectos de estado ---

bool Character::HasStatus(EffectType type) const {
	return std::any_of(m_activeEffects.begin(), m_activeEffects.end(),
		[type](const StatusEffect& e) { return e.type == type; });
}

void Character::AddEffect(const StatusEffect& effect) {
	// Si ya tiene el efecto, renovar la duración y quedarse con la potencia mayor
	for (auto& active : m_activeEffects) {
		if (active.type == effect.type) {
			active.duration = std::max(active.duration, effect.duration);
			active.power = std::max(active.power, effect.power);
			return;
		}
	}

	m_activeEffects.push_back(effect);
}

void Character::UpdateEffects() {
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

// --- Estadísticas ---

int Character::GetAttack() const {
	int bonus = m_weapon ? m_weapon->GetAtkBonus() : 0;
	for (const auto& e : m_activeEffects)
		if (e.type == EffectType::ATTACK_BOOST)
			bonus += e.power;
	return m_attack + bonus;
}

int Character::GetDefense() const {
	int bonus = m_armor ? m_armor->GetDefBonus() : 0;
	for (const auto& e : m_activeEffects)
		if (e.type == EffectType::DEFENSE_BOOST)
			bonus += e.power;
	return m_defense + bonus;
}

int Character::GetRange() const {
	int bonus = m_weapon ? m_weapon->GetRangeBonus() : 0;
	return m_range + bonus;
}
