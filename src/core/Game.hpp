#pragma once

#include <memory>
#include <random>
#include <string>
#include <vector>

#include "core/GameTypes.hpp"
#include "core/SafeZoneManager.hpp"
#include "entities/Character.hpp"
#include "map/Map.hpp"

// Qué espera el juego del jugador actual
enum class GamePhase {
	CHOOSE_ACTION,	// Mover, atacar, usar objeto o habilidad, o pasar
	CHOOSE_TARGET,	// Elegir objetivo para el ataque o la habilidad pendiente
	GAME_OVER
};

enum class LogKind {
	INFO,
	COMBAT,
	LOOT,
	DANGER
};

struct LogEntry {
	int round;
	LogKind kind;
	std::string text;
};

// Reglas y estado de una partida. No lee el teclado ni dibuja nada: la interfaz
// consulta el estado y envía las órdenes del jugador actual.
class Game {
public:
	// Un jugador por clase (entre GameConfig::MIN_PLAYERS y MAX_PLAYERS).
	// La misma semilla reproduce el mismo mapa y las mismas tiradas.
	Game(const std::vector<PlayerClass>& classes, unsigned int seed);

	// Partida con un mapa y unos jugadores ya preparados (escenarios fijos y pruebas).
	// Cada jugador debe estar en una casilla del mapa sin muro y sin otro jugador.
	// Empieza el primero de la lista. Lanza std::invalid_argument si el reparto no es válido.
	Game(Map map, std::vector<std::unique_ptr<Character>> players, unsigned int seed);

	// Los consumibles guardan callbacks que apuntan a esta instancia: no copiar ni mover
	Game(const Game&) = delete;
	Game& operator=(const Game&) = delete;

	// --- Órdenes del jugador actual ---
	// Devuelven false si la orden no es válida ahora; GetNotice() explica el motivo.
	bool Perform(const PlayerAction& action);
	bool ChooseTarget(int index);
	void CancelTargeting();

	// --- Estado para la interfaz ---
	GamePhase GetPhase() const { return m_phase; }
	int GetRound() const { return m_round; }
	const Map& GetMap() const { return m_map; }
	const SafeZone& GetSafeZone() const { return m_zone.GetZone(); }
	SafeZone GetNextSafeZone() const { return m_zone.PreviewShrink(); }	// Tras la próxima reducción
	int GetStormStartRound() const { return m_zone.GetStartRound(); }
	int GetRoundsUntilShrink() const;	// -1 si la zona ya no puede reducirse
	const std::vector<std::unique_ptr<Character>>& GetPlayers() const { return m_players; }
	const Character& GetCurrentPlayer() const { return *m_players[m_currentPlayer]; }

	std::vector<const Character*> GetEnemiesInRange(const Character& attacker) const;
	std::vector<const Character*> GetTargetOptions() const;	// Solo en CHOOSE_TARGET
	const Character* GetWinner() const;						// Solo en GAME_OVER

	const std::vector<LogEntry>& GetLog() const { return m_log; }
	const std::string& GetNotice() const { return m_notice; }	// Motivo de la última orden rechazada

private:
	enum class PendingAction {
		ATTACK,
		ABILITY
	};

	std::mt19937 m_rng;
	Map m_map;
	SafeZoneManager m_zone;
	std::vector<std::unique_ptr<Character>> m_players;

	int m_currentPlayer = 0;
	int m_round = 1;
	GamePhase m_phase = GamePhase::CHOOSE_ACTION;

	PendingAction m_pendingAction = PendingAction::ATTACK;
	int m_pendingSlot = -1;
	std::vector<Character*> m_targetOptions;

	std::vector<LogEntry> m_log;
	std::string m_notice;

	Character& CurrentPlayer() { return *m_players[m_currentPlayer]; }

	// Flujo de turnos
	void Start();
	void BeginTurn();
	void EndTurn();
	void AdvanceToNextPlayer();
	void StartTargeting(PendingAction action, int slot, std::vector<Character*> targets);
	void ResolveTargeted(Character& target);

	// Mundo
	void CheckLoot(Character& ch);
	void SpawnAirDrop();
	Position PickFreeTile();
	bool CanMoveTo(const Position& to) const;
	std::vector<Character*> FindEnemiesInRange(const Character& attacker, int extraRange) const;
	int CountAlive() const;

	void Log(LogKind kind, std::string text);
	bool Reject(std::string notice);
};
