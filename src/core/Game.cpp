#include "core/Game.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <utility>

#include "core/GameConfig.hpp"
#include "entities/PlayerFactory.hpp"
#include "items/factories/ArmorFactory.hpp"
#include "items/factories/ConsumableFactory.hpp"
#include "items/factories/WeaponFactory.hpp"
#include "map/LootGenerator.hpp"
#include "map/MapGenerator.hpp"

namespace {
	// Entradas del registro que se conservan (las más antiguas se descartan)
	constexpr std::size_t MAX_LOG_ENTRIES = 200;

	GameConfig::MapSize MapSizeForClasses(const std::vector<PlayerClass>& classes) {
		return GameConfig::MapSizeFor(static_cast<int>(classes.size()));
	}

	void ValidatePlayerCount(std::size_t count) {
		if (count < static_cast<std::size_t>(GameConfig::MIN_PLAYERS) || count > static_cast<std::size_t>(GameConfig::MAX_PLAYERS))
			throw std::invalid_argument("A game needs between " + std::to_string(GameConfig::MIN_PLAYERS)
				+ " and " + std::to_string(GameConfig::MAX_PLAYERS) + " players");
	}
}

Game::Game(const std::vector<PlayerClass>& classes, unsigned int seed)
	: m_rng(seed),
	m_map(MapSizeForClasses(classes).width, MapSizeForClasses(classes).height),
	m_zone(m_map.GetWidth(), m_map.GetHeight()) {

	ValidatePlayerCount(classes.size());

	MapGenerator::GenerateMap(m_map, m_rng);

	for (std::size_t i = 0; i < classes.size(); ++i) {
		char sprite = static_cast<char>('A' + i);
		std::string name = "Player" + std::to_string(i + 1);
		m_players.push_back(PlayerFactory::Create(classes[i], name, PickFreeTile(), sprite));
	}

	Start();
}

Game::Game(Map map, std::vector<std::unique_ptr<Character>> players, unsigned int seed)
	: m_rng(seed),
	m_map(std::move(map)),
	m_zone(m_map.GetWidth(), m_map.GetHeight()),
	m_players(std::move(players)) {

	ValidatePlayerCount(m_players.size());

	for (const auto& p : m_players)
		if (!p)
			throw std::invalid_argument("Players must not be null");

	for (const auto& p : m_players) {
		Position pos = p->GetPosition();
		if (m_map.IsObstacle(pos.x, pos.y))
			throw std::invalid_argument(p->GetName() + " must start on a free tile inside the map");

		for (const auto& other : m_players)
			if (other != p && other->GetPosition() == pos)
				throw std::invalid_argument(p->GetName() + " and " + other->GetName() + " start on the same tile");
	}

	Start();
}

// --- Órdenes del jugador ---

bool Game::Perform(const PlayerAction& action) {
	if (m_phase != GamePhase::CHOOSE_ACTION)
		return false;

	Character& ch = CurrentPlayer();

	switch (action.type) {
	case ActionType::SKIP:
		Log(LogKind::INFO, ch.GetName() + " waits.");
		EndTurn();
		return true;

	case ActionType::MOVE: {
		Position destination = ch.GetPosition() + Position{ action.dx, action.dy };
		if (!CanMoveTo(destination))
			return Reject("You can't move there.");

		ch.SetPosition(destination);
		EndTurn();
		return true;
	}

	case ActionType::ATTACK: {
		auto targets = FindEnemiesInRange(ch, 0);
		if (targets.empty())
			return Reject("No enemies in range.");

		StartTargeting(PendingAction::ATTACK, -1, std::move(targets));
		return true;
	}

	case ActionType::CONSUMABLE:
		if (!ch.GetConsumable(action.slot))
			return Reject("That inventory slot is empty.");

		Log(LogKind::INFO, ch.TryUseConsumable(action.slot));
		EndTurn();
		return true;

	case ActionType::ABILITY: {
		const Ability* ability = ch.GetAbility(action.slot);
		if (!ability)
			return Reject("No ability in that slot.");

		if (!ability->IsReady())
			return Reject(ability->GetName() + " is on cooldown (" + std::to_string(ability->GetCooldown()) + " turns left).");

		if (!ability->RequiresTarget()) {
			Log(LogKind::COMBAT, ch.TryUseAbility(action.slot, nullptr));
			EndTurn();
			return true;
		}

		auto targets = FindEnemiesInRange(ch, ability->GetRangeBonus());
		if (targets.empty())
			return Reject("No targets in range for " + ability->GetName() + ".");

		StartTargeting(PendingAction::ABILITY, action.slot, std::move(targets));
		return true;
	}
	}

	return Reject("Unknown action.");
}

bool Game::ChooseTarget(int index) {
	if (m_phase != GamePhase::CHOOSE_TARGET)
		return false;

	if (index < 0 || index >= static_cast<int>(m_targetOptions.size()))
		return Reject("Invalid target.");

	ResolveTargeted(*m_targetOptions[index]);
	return true;
}

void Game::CancelTargeting() {
	if (m_phase != GamePhase::CHOOSE_TARGET)
		return;

	m_targetOptions.clear();
	m_notice.clear();
	m_phase = GamePhase::CHOOSE_ACTION;
}

// --- Consultas ---

std::vector<const Character*> Game::GetEnemiesInRange(const Character& attacker) const {
	auto enemies = FindEnemiesInRange(attacker, 0);
	return { enemies.begin(), enemies.end() };
}

std::vector<const Character*> Game::GetTargetOptions() const {
	return { m_targetOptions.begin(), m_targetOptions.end() };
}

int Game::GetRoundsUntilShrink() const {
	int next = m_zone.GetNextShrinkRound(m_round);
	return next < 0 ? -1 : next - m_round;
}

const Character* Game::GetWinner() const {
	if (m_phase != GamePhase::GAME_OVER)
		return nullptr;

	for (const auto& p : m_players)
		if (p->IsAlive())
			return p.get();

	return nullptr;
}

// --- Flujo de turnos ---

void Game::Start() {
	Log(LogKind::INFO, "The match begins! The storm arrives in round " + std::to_string(m_zone.GetStartRound()) + ".");
	BeginTurn();
}

// Procesa el inicio de turno (tormenta, efectos) hasta llegar a un jugador que pueda actuar
void Game::BeginTurn() {
	while (true) {
		if (CountAlive() <= 1) {
			m_phase = GamePhase::GAME_OVER;
			const Character* winner = GetWinner();
			Log(LogKind::INFO, winner ? winner->GetName() + " wins the Battle Royale!" : std::string("Nobody survived."));
			return;
		}

		Character& ch = CurrentPlayer();
		if (!ch.IsAlive()) {
			AdvanceToNextPlayer();
			continue;
		}

		// 1. Tormenta
		int stormDamage = m_zone.ApplyDamage(ch);
		if (stormDamage > 0) {
			Log(LogKind::DANGER, ch.GetName() + " takes " + std::to_string(stormDamage) + " storm damage.");
			if (!ch.IsAlive()) {
				Log(LogKind::DANGER, ch.GetName() + " was consumed by the storm!");
				AdvanceToNextPlayer();
				continue;
			}
		}

		// 2. Efectos y enfriamientos. El aturdimiento se mira antes de que caduque este turno.
		bool stunned = ch.HasStatus(EffectType::STUN);
		int hpBefore = ch.GetHP();
		ch.UpdateEffects();
		ch.UpdateAbilities();

		if (ch.GetHP() < hpBefore)
			Log(LogKind::DANGER, ch.GetName() + " takes " + std::to_string(hpBefore - ch.GetHP()) + " poison damage.");

		if (!ch.IsAlive()) {
			Log(LogKind::DANGER, ch.GetName() + " succumbed to poison!");
			AdvanceToNextPlayer();
			continue;
		}

		if (stunned) {
			Log(LogKind::INFO, ch.GetName() + " is stunned and loses the turn!");
			AdvanceToNextPlayer();
			continue;
		}

		m_phase = GamePhase::CHOOSE_ACTION;
		return;
	}
}

void Game::EndTurn() {
	m_notice.clear();
	m_targetOptions.clear();
	m_phase = GamePhase::CHOOSE_ACTION;

	CheckLoot(CurrentPlayer());
	AdvanceToNextPlayer();
	BeginTurn();
}

void Game::AdvanceToNextPlayer() {
	++m_currentPlayer;
	if (m_currentPlayer < static_cast<int>(m_players.size()))
		return;

	m_currentPlayer = 0;
	++m_round;

	if (m_round == m_zone.GetStartRound())
		Log(LogKind::DANGER, "The storm has arrived! Stay inside the safe zone.");

	if (m_zone.Update(m_round))
		Log(LogKind::DANGER, "The safe zone shrinks!");

	if (m_round % GameConfig::AIRDROP_EVERY_ROUNDS == 0)
		SpawnAirDrop();
}

void Game::StartTargeting(PendingAction action, int slot, std::vector<Character*> targets) {
	m_notice.clear();
	m_pendingAction = action;
	m_pendingSlot = slot;
	m_targetOptions = std::move(targets);

	// Con un único objetivo posible no hace falta preguntar
	if (m_targetOptions.size() == 1) {
		ResolveTargeted(*m_targetOptions.front());
		return;
	}

	m_phase = GamePhase::CHOOSE_TARGET;
}

void Game::ResolveTargeted(Character& target) {
	Character& ch = CurrentPlayer();

	if (m_pendingAction == PendingAction::ATTACK)
		Log(LogKind::COMBAT, ch.Attack(target));
	else
		Log(LogKind::COMBAT, ch.TryUseAbility(m_pendingSlot, &target));

	if (!target.IsAlive())
		Log(LogKind::DANGER, target.GetName() + " has been slain by " + ch.GetName() + "!");

	EndTurn();
}

// --- Mundo ---

void Game::CheckLoot(Character& ch) {
	Position pos = ch.GetPosition();
	GameObject& cell = m_map.At(pos.x, pos.y);
	if (cell.GetSprite() != TileType::LOOT)
		return;

	cell.SetSprite(TileType::FLOOR);

	switch (LootGenerator::GetRandomLootType(m_rng)) {
	case LootType::WEAPON: {
		WeaponType type = LootGenerator::GetRandomWeaponType(m_rng, ch.GetClass());
		Log(LogKind::LOOT, ch.TryPickUpWeapon(WeaponFactory::CreateWeapon(type)));
		break;
	}

	case LootType::ARMOR: {
		ArmorType type = LootGenerator::GetRandomArmorType(m_rng);
		Log(LogKind::LOOT, ch.TryPickUpArmor(ArmorFactory::CreateArmor(type)));
		break;
	}

	case LootType::CONSUMABLE: {
		ConsumableType type = LootGenerator::GetRandomConsumableType(m_rng);
		auto item = ConsumableFactory::CreateConsumable(type, [this]() { return PickFreeTile(); });
		Log(LogKind::LOOT, ch.TryPickUpConsumable(std::move(item)));
		break;
	}
	}
}

void Game::SpawnAirDrop() {
	if (m_round < m_zone.GetStartRound())
		return;

	const SafeZone& zone = m_zone.GetZone();
	std::uniform_int_distribution<int> distX(zone.minX, zone.maxX);
	std::uniform_int_distribution<int> distY(zone.minY, zone.maxY);

	for (int attempts = 0; attempts < 20; ++attempts) {
		int x = distX(m_rng);
		int y = distY(m_rng);

		// Loot solo en casillas de suelo
		if (m_map.IsInsideMap(x, y) && m_map.At(x, y).GetSprite() == TileType::FLOOR) {
			m_map.At(x, y).SetSprite(TileType::LOOT);
			Log(LogKind::LOOT, "An air drop landed inside the safe zone!");
			return;
		}
	}
}

// Casilla aleatoria dentro del mapa, sin muro y sin otro jugador vivo
Position Game::PickFreeTile() {
	std::uniform_int_distribution<int> distX(0, m_map.GetWidth() - 1);
	std::uniform_int_distribution<int> distY(0, m_map.GetHeight() - 1);

	for (int attempts = 0; attempts < 1000; ++attempts) {
		Position candidate{ distX(m_rng), distY(m_rng) };
		if (CanMoveTo(candidate))
			return candidate;
	}

	// Mapa casi lleno: recorrerlo entero en busca de la primera casilla libre
	for (int y = 0; y < m_map.GetHeight(); ++y)
		for (int x = 0; x < m_map.GetWidth(); ++x)
			if (CanMoveTo({ x, y }))
				return { x, y };

	return { 0, 0 };
}

bool Game::CanMoveTo(const Position& to) const {
	if (!m_map.IsInsideMap(to.x, to.y) || m_map.IsObstacle(to.x, to.y))
		return false;

	for (const auto& p : m_players)
		if (p->IsAlive() && p->GetPosition() == to)
			return false;

	return true;
}

std::vector<Character*> Game::FindEnemiesInRange(const Character& attacker, int extraRange) const {
	std::vector<Character*> targets;
	for (const auto& p : m_players) {
		if (p.get() == &attacker || !p->IsAlive())
			continue;

		// Distancia Chebyshev: las diagonales cuentan igual que las rectas
		int dx = std::abs(attacker.GetPosition().x - p->GetPosition().x);
		int dy = std::abs(attacker.GetPosition().y - p->GetPosition().y);
		if (std::max(dx, dy) <= attacker.GetRange() + extraRange)
			targets.push_back(p.get());
	}
	return targets;
}

int Game::CountAlive() const {
	return static_cast<int>(std::count_if(m_players.begin(), m_players.end(),
		[](const auto& p) { return p->IsAlive(); }));
}

void Game::Log(LogKind kind, std::string text) {
	if (text.empty())
		return;

	m_log.push_back({ m_round, kind, std::move(text) });
	if (m_log.size() > MAX_LOG_ENTRIES)
		m_log.erase(m_log.begin(), m_log.begin() + static_cast<std::ptrdiff_t>(m_log.size() - MAX_LOG_ENTRIES));
}

bool Game::Reject(std::string notice) {
	m_notice = std::move(notice);
	return false;
}
