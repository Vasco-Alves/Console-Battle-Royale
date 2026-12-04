#pragma once

// Utilidades compartidas por las pruebas: escenarios fijos sin aleatoriedad y
// formato legible de los tipos del juego en los mensajes de doctest.

#include <cstddef>
#include <memory>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "core/Game.hpp"
#include "core/GameTypes.hpp"
#include "entities/PlayerFactory.hpp"
#include "map/Map.hpp"

inline std::ostream& operator<<(std::ostream& os, const Position& p) {
	return os << "(" << p.x << ", " << p.y << ")";
}

inline std::ostream& operator<<(std::ostream& os, GamePhase phase) {
	switch (phase) {
	case GamePhase::CHOOSE_ACTION:	return os << "CHOOSE_ACTION";
	case GamePhase::CHOOSE_TARGET:	return os << "CHOOSE_TARGET";
	case GamePhase::GAME_OVER:		return os << "GAME_OVER";
	}
	return os << "?";
}

namespace TestHelpers {
	// Mismo tamaño que el mapa de una partida de 2 jugadores
	inline constexpr int ARENA_WIDTH = 25;
	inline constexpr int ARENA_HEIGHT = 20;

	struct Spawn {
		PlayerClass playerClass;
		Position position;
	};

	// Mapa sin muros ni loot
	inline Map OpenMap(int width = ARENA_WIDTH, int height = ARENA_HEIGHT) {
		return Map(width, height);
	}

	// Personaje suelto, fuera de cualquier partida
	inline std::unique_ptr<Character> MakeCharacter(PlayerClass playerClass, Position position = { 0, 0 }) {
		return PlayerFactory::Create(playerClass, "Hero", position, 'H');
	}

	// Jugadores "Player1", "Player2"... con sprites 'A', 'B'..., como en una partida normal
	inline std::vector<std::unique_ptr<Character>> MakePlayers(const std::vector<Spawn>& spawns) {
		std::vector<std::unique_ptr<Character>> players;
		for (std::size_t i = 0; i < spawns.size(); ++i) {
			players.push_back(PlayerFactory::Create(spawns[i].playerClass, "Player" + std::to_string(i + 1),
				spawns[i].position, static_cast<char>('A' + i)));
		}
		return players;
	}

	// Partida con los jugadores en posiciones fijas; empieza Player1
	inline std::unique_ptr<Game> MakeArena(const std::vector<Spawn>& spawns, Map map = OpenMap()) {
		return std::make_unique<Game>(std::move(map), MakePlayers(spawns), 1234u);
	}

	inline const Character& Player(const Game& game, int index) {
		return *game.GetPlayers().at(static_cast<std::size_t>(index));
	}

	inline bool LogContains(const Game& game, const std::string& text) {
		for (const auto& entry : game.GetLog())
			if (entry.text.find(text) != std::string::npos)
				return true;
		return false;
	}

	// Todos pasan turno hasta que empieza la ronda indicada (o termina la partida)
	inline void SkipToRound(Game& game, int round) {
		while (game.GetRound() < round && game.GetPhase() == GamePhase::CHOOSE_ACTION)
			game.Perform(PlayerAction::Skip());
	}

	inline int CountTiles(const Map& map, char tile) {
		int count = 0;
		for (int y = 0; y < map.GetHeight(); ++y)
			for (int x = 0; x < map.GetWidth(); ++x)
				if (map.At(x, y).GetSprite() == tile)
					++count;
		return count;
	}
}
