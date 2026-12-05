#pragma once

#include <string>

struct Position {
	int x = 0;
	int y = 0;

	Position operator+(const Position& other) const {
		return { x + other.x, y + other.y };
	}

	bool operator==(const Position& other) const {
		return x == other.x && y == other.y;
	}

	bool operator!=(const Position& other) const {
		return !(*this == other);
	}
};

// Rectángulo de la zona segura (límites incluidos)
struct SafeZone {
	int minX;
	int minY;
	int maxX;
	int maxY;

	bool Contains(const Position& p) const {
		return p.x >= minX && p.x <= maxX && p.y >= minY && p.y <= maxY;
	}

	bool operator==(const SafeZone& other) const {
		return minX == other.minX && minY == other.minY && maxX == other.maxX && maxY == other.maxY;
	}

	bool operator!=(const SafeZone& other) const {
		return !(*this == other);
	}
};

enum class PlayerClass {
	WARRIOR,
	ASSASSIN,
	RANGER
};

inline const char* ToString(PlayerClass playerClass) {
	switch (playerClass) {
	case PlayerClass::WARRIOR:	return "Warrior";
	case PlayerClass::ASSASSIN:	return "Assassin";
	case PlayerClass::RANGER:	return "Ranger";
	}
	return "Unknown";
}

// Acción que el jugador actual pide realizar en su turno
enum class ActionType {
	SKIP,
	MOVE,
	ATTACK,
	CONSUMABLE,
	ABILITY
};

struct PlayerAction {
	ActionType type = ActionType::SKIP;
	int dx = 0;
	int dy = 0;
	int slot = -1;	// Hueco de inventario o de habilidad

	static PlayerAction Skip() {
		return {};
	}

	static PlayerAction Move(int deltaX, int deltaY) {
		PlayerAction action;
		action.type = ActionType::MOVE;
		action.dx = deltaX;
		action.dy = deltaY;
		return action;
	}

	static PlayerAction Attack() {
		PlayerAction action;
		action.type = ActionType::ATTACK;
		return action;
	}

	static PlayerAction UseItem(int slotIndex) {
		PlayerAction action;
		action.type = ActionType::CONSUMABLE;
		action.slot = slotIndex;
		return action;
	}

	static PlayerAction UseAbility(int slotIndex) {
		PlayerAction action;
		action.type = ActionType::ABILITY;
		action.slot = slotIndex;
		return action;
	}
};

enum class LootType {
	WEAPON,
	ARMOR,
	CONSUMABLE
};

enum class WeaponType {
	// Espadas
	WOODSWORD, IRONSWORD, STEELSWORD,
	// Arcos
	OLDBOW, RECURVEBOW, GREATBOW
};

enum class ArmorType {
	LEATHER,
	CHAINMAIL,
	PLATE
};

enum class ConsumableType {
	HEALTH_POTION,
	TELEPORT_SCROLL
};

enum class EffectType {
	NONE,
	POISON,         // Daño cada turno
	ATTACK_BOOST,
	DEFENSE_BOOST,
	STUN            // Pierde el turno
};

struct StatusEffect {
	EffectType type;
	int duration;	// Cuántos turnos dura
	int power;		// Cuánto daño/boost aplica
	std::string name;
};

namespace TileType {
	inline constexpr char FLOOR = ' ';
	inline constexpr char WALL = '#';
	inline constexpr char LOOT = 'L';
}
