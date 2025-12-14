#pragma once

#include <string>

struct Position {
	int x;
	int y;

	Position operator+(const Position& other) const {
		return { x + other.x, y + other.y };
	}

	bool operator==(const Position& other) const {
		return x == other.x && y == other.y;
	}
};

struct SafeZone {
	int minX;
	int minY;
	int maxX;
	int maxY;
};

enum class PlayerClass {
	WARRIOR,
	ASSASSIN,
	RANGER
};

enum class ActionType {
	NONE,
	MOVE,
	ATTACK,
	CONSUMABLE,
	ABILITY
};

struct PlayerAction {
	ActionType type = ActionType::NONE;
	int dx = 0;
	int dy = 0;
	int slotIdx = -1;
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
	const char FLOOR = ' ';
	const char WALL = '#';
	const char LOOT = 'L';
	const char DANGER = '~';
}

namespace GameConfig {
	namespace Warrior {
		const int MAX_HP = 100;
		const int BASE_ATK = 6;
		const int BASE_DEF = 4;
		const int BASE_RANGE = 1;
	}

	namespace Assassin {
		const int MAX_HP = 70;
		const int BASE_ATK = 10;
		const int BASE_DEF = 1;
		const int BASE_RANGE = 1;
	}

	namespace Ranger {
		const int MAX_HP = 80;
		const int BASE_ATK = 5;
		const int BASE_DEF = 2;
		const int BASE_RANGE = 3;
	}

	namespace LootProbabilities {
		const int CONSUMABLE_CHANCE = 40;	// 40%
		const int ARMOR_CHANCE = 70;		// 30%
		const int WEAPON_CHANCE = 100;		// 30%
	}
}