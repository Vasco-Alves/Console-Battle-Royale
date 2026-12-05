#pragma once

// Valores de ajuste del juego, reunidos en un único sitio
namespace GameConfig {
	inline constexpr int MIN_PLAYERS = 2;
	inline constexpr int MAX_PLAYERS = 4;

	// Huecos de inventario, usados con las teclas 1..INVENTORY_SLOTS
	inline constexpr int INVENTORY_SLOTS = 4;

	struct MapSize {
		int width;
		int height;
	};

	// El mapa crece con el número de jugadores
	constexpr MapSize MapSizeFor(int numPlayers) {
		if (numPlayers >= 4) return { 45, 35 };
		if (numPlayers == 3) return { 35, 25 };
		return { 25, 20 };
	}

	namespace MapGen {
		inline constexpr int WALL_DENSITY_PERCENT = 10;
		inline constexpr int LOOT_DENSITY_PERCENT = 1;
	}

	namespace Storm {
		inline constexpr int START_ROUND = 20;			// Ronda en la que la zona empieza a cerrarse
		inline constexpr int ROUNDS_PER_SHRINK = 5;
		inline constexpr int DAMAGE = 5;				// Daño directo por turno fuera de la zona
	}

	// Cada cuántas rondas cae un suministro (solo con la tormenta activa)
	inline constexpr int AIRDROP_EVERY_ROUNDS = 5;

	namespace Warrior {
		inline constexpr int MAX_HP = 100;
		inline constexpr int BASE_ATK = 6;
		inline constexpr int BASE_DEF = 4;
		inline constexpr int BASE_RANGE = 1;
	}

	namespace Assassin {
		inline constexpr int MAX_HP = 70;
		inline constexpr int BASE_ATK = 10;
		inline constexpr int BASE_DEF = 1;
		inline constexpr int BASE_RANGE = 1;
	}

	namespace Ranger {
		inline constexpr int MAX_HP = 80;
		inline constexpr int BASE_ATK = 5;
		inline constexpr int BASE_DEF = 2;
		inline constexpr int BASE_RANGE = 3;
	}

	namespace Loot {
		inline constexpr int CONSUMABLE_CHANCE = 40;	// Tirada 1-40   -> consumible (40%)
		inline constexpr int ARMOR_CHANCE = 70;			// Tirada 41-70  -> armadura (30%), resto armas (30%)
		inline constexpr int TELEPORT_CHANCE = 30;		// % de consumibles que son pergaminos de teletransporte
	}

	namespace Items {
		inline constexpr int HEALTH_POTION_HEAL = 30;
	}
}
