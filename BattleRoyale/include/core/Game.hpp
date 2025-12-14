#pragma once

#include <random>

#include "GameTypes.hpp"
#include "SafeZoneManager.hpp"

#include "../systems/ConsoleRenderer.hpp"
#include "../systems/InputHandler.hpp"

#include "../map/MapGenerator.hpp"
#include "../map/LootGenerator.hpp"

#include "../entities/PlayerFactory.hpp"

#include "../items/factories/WeaponFactory.hpp"
#include "../items/factories/ArmorFactory.hpp"
#include "../items/factories/ConsumableFactory.hpp"

class Game {
public:
	Game(int w, int h, int numPlayers)
		: m_rng(std::random_device{}()),
		m_gameMap(w, h),
		m_numPlayers(numPlayers),
		m_currentPlayer(0),
		m_isRunning(true),
		m_round(0),
		m_zoneMgr(w, h, numPlayers) {

		m_renderer = std::make_unique<ConsoleRenderer>();
		m_input = std::make_unique<InputHandler>();
		m_lootGen = std::make_unique<LootGenerator>();

		MapGenerator::GenerateMap(m_gameMap, m_rng);

		m_players.resize(numPlayers);
		InitPlayers();
	}

	void Update() {
		if (m_round < 1) {
			m_round++;
			return;
		}

		if (IsGameOver()) {
			DrawWinner();
			m_isRunning = false;
			return;
		}

		auto& p = m_players[m_currentPlayer];
		if (!p || !p->IsAlive()) {
			AdvanceTurn();
			return;
		}

		m_zoneMgr.ApplyDamage(*p);

		if (p->IsAlive())
			ProcessTurn(*p);

		AdvanceTurn();
	}

	void Draw() const {
		m_renderer->ClearScreen();
		m_renderer->DrawHeader(m_round, m_zoneMgr.GetZone(), m_zoneMgr.GetStartRound());
		m_renderer->DrawGame(m_round, m_zoneMgr.GetZone(), m_gameMap, m_players);
		m_renderer->DrawStatusList(m_players);
	}

	bool IsRunning() const {
		return m_isRunning;
	}

private:
	std::mt19937 m_rng;
	std::unique_ptr<ConsoleRenderer> m_renderer;
	std::unique_ptr<InputHandler> m_input;
	std::unique_ptr<LootGenerator> m_lootGen;

	Map m_gameMap;
	std::vector<std::unique_ptr<Character>> m_players;

	SafeZoneManager m_zoneMgr;

	int m_numPlayers;
	int m_currentPlayer;
	bool m_isRunning;
	int m_round;

	void InitPlayers() {
		for (int i = 0; i < m_numPlayers; i++) {
			PlayerClass classChoice = m_input->AskPlayerClass(i + 1);
			Position spawn = PickRandomSpawn();
			char sprite = 'A' + i;
			std::string name = "Player" + std::to_string(i + 1);

			m_players[i] = PlayerFactory::Create(classChoice, name, spawn, sprite);
		}
	}

	Position PickRandomSpawn() {
		std::uniform_int_distribution<int> distX(0, m_gameMap.GetWidth() - 1);
		std::uniform_int_distribution<int> distY(0, m_gameMap.GetHeight() - 1);
		int attempts = 0;
		while (attempts++ < 1000) {
			int x = distX(m_rng);
			int y = distY(m_rng);
			if (CanMoveTo({ x, y }))
				return { x, y };
		}
		return { 0, 0 };
	}

	void ProcessTurn(Character& ch) {
		ch.UpdateEffects();
		ch.UpdateAbilities();

		PlayerAction action;

		auto targets = GetEnemiesInRange(ch);
		m_renderer->DrawTurnMenu(ch, targets);
		action = m_input->ReadPlayerAction(!targets.empty());

		HandlePlayerAction(ch, action);
		CheckLoot(ch);
	}

	void HandlePlayerAction(Character& ch, PlayerAction& action) {
		switch (action.type) {
		case ActionType::MOVE: {
			Position newPos = ch.GetPosition() + Position{ action.dx, action.dy };
			if (CanMoveTo(newPos)) ch.SetPosition(newPos);
			break;
		}

		case ActionType::ATTACK: {
			Character* target = nullptr;

			auto targets = GetEnemiesInRange(ch);
			if (!targets.empty()) {
				m_renderer->DrawAttackMenu(targets);
				int idx = m_input->GetTargetSelection((int)targets.size());
				if (idx != -1)
					target = targets[idx];
			}

			if (target) {
				std::string result = ch.Attack(*target);
				m_renderer->ShowMessage(result);
			}
			break;
		}

		case ActionType::CONSUMABLE:
			ch.TryUseConsumable(action.slotIdx);
			break;

		case ActionType::ABILITY: {
			Character* target = nullptr;

			bool needsTarget = ch.AbilityRequiresTarget(action.slotIdx);
			int rangeBonus = ch.GetAbilityRangeBonus(action.slotIdx);
			auto targets = GetEnemiesInRange(ch, rangeBonus);

			if (needsTarget) {
				if (targets.empty()) {
					m_renderer->ShowMessage("No targets in range!");
					break;
				}

				m_renderer->DrawAttackMenu(targets);
				int idx = m_input->GetTargetSelection((int)targets.size());
				if (idx == -1)
					break;

				target = targets[idx];
			}

			if (target || !needsTarget) {
				std::string result = ch.TryUseAbility(action.slotIdx, target);
				m_renderer->ShowMessage(result);
			}
			break;
		}

		case ActionType::NONE:
			break;
		}
	}

	void CheckLoot(Character& ch) {
		Position pos = ch.GetPosition();
		GameObject& cell = m_gameMap.At(pos.x, pos.y);
		if (cell.GetSprite() != TileType::LOOT) return;

		cell.SetSprite(TileType::FLOOR);
		LootType lootType = m_lootGen->GetRandomLootType(m_rng);
		std::string lootMsg;

		switch (lootType) {
		case LootType::WEAPON: {
			WeaponType weaponType = m_lootGen->GetRandomWeaponType(m_rng, ch.GetClassName());
			auto newWeapon = WeaponFactory::CreateWeapon(weaponType);
			lootMsg = ch.TryPickUpWeapon(std::move(newWeapon));
			break;
		}

		case LootType::ARMOR: {
			ArmorType aType = m_lootGen->GetRandomArmorType(m_rng);
			auto newArmor = ArmorFactory::CreateArmor(aType);
			lootMsg = ch.TryPickUpArmor(std::move(newArmor));
			break;
		}

		case LootType::CONSUMABLE: {
			ConsumableType cType = m_lootGen->GetRandomConsumableType(m_rng);
			auto newConsumable = ConsumableFactory::CreateConsumable(cType, m_gameMap.GetWidth(), m_gameMap.GetHeight());
			lootMsg = ch.TryPickUpConsumable(std::move(newConsumable), cType);
			break;
		}

		default:
			break;
		}

		if (!lootMsg.empty())
			m_renderer->ShowMessage(lootMsg);
	}

	void AdvanceTurn() {
		m_currentPlayer++;
		if (m_currentPlayer == m_numPlayers) {
			++m_round;
			m_zoneMgr.Update(m_round);

			// Spawn Air Drop cada 5 rondas
			if (m_round % 5 == 0)
				SpawnAirDrop();
		}
		m_currentPlayer %= m_numPlayers;
	}

	void SpawnAirDrop() {
		if (m_round < m_zoneMgr.GetStartRound())
			return;

		const SafeZone& zone = m_zoneMgr.GetZone();

		std::uniform_int_distribution<int> distX(zone.minX, zone.maxX);
		std::uniform_int_distribution<int> distY(zone.minY, zone.maxY);

		int attempts = 0;
		while (attempts < 20) {
			int x = distX(m_rng);
			int y = distY(m_rng);

			// Loot solo en tiles de suelo
			if (m_gameMap.IsInsideMap(x, y) && m_gameMap.At(x, y).GetSprite() == TileType::FLOOR) {
				m_gameMap.At(x, y).SetSprite(TileType::LOOT);
				//m_renderer->ShowMessage("AIR DROP AT [" + std::to_string(x) + ", " + std::to_string(y) + "]!");
				return;
			}
			attempts++;
		}
	}

	bool CanMoveTo(const Position& to) const {
		if (!m_gameMap.IsInsideMap(to.x, to.y)) return false;
		if (m_gameMap.IsObstacle(to.x, to.y)) return false;
		for (const auto& p : m_players)
			if (p && p->IsAlive() && p->GetPosition() == to) return false;
		return true;
	}

	std::vector<Character*> GetEnemiesInRange(const Character& attacker, int extraRange = 0) {
		std::vector<Character*> targets;
		for (auto& p : m_players) {
			if (!p || !p->IsAlive() || p->GetName() == attacker.GetName())
				continue;

			int dx = std::abs(attacker.GetPosition().x - p->GetPosition().x);
			int dy = std::abs(attacker.GetPosition().y - p->GetPosition().y);

			// Distancia Chebyshev
			int dist = std::max(dx, dy);

			// Sumamos el rango base + el extra de la habilidad
			if (dist <= (attacker.GetRange() + extraRange))
				targets.push_back(p.get());
		}

		return targets;
	}

	bool IsGameOver() const {
		int alive = 0;
		for (const auto& p : m_players)
			if (p && p->IsAlive())
				alive++;

		return alive <= 1;
	}

	void DrawWinner() const {
		std::string name;

		// Buscar al superviviente
		for (const auto& p : m_players) {
			if (p && p->IsAlive()) {
				name = p->GetName();
				m_renderer->DrawWinner(name);
				return;
			}
		}
	}
};