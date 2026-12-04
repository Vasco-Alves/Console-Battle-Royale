#include <doctest/doctest.h>

#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "TestHelpers.hpp"
#include "core/Game.hpp"

// Partidas completas con órdenes aleatorias (válidas e inválidas): todas deben
// terminar y el estado debe ser coherente después de cada orden.

namespace {
	constexpr int GAMES = 300;
	constexpr int MAX_COMMANDS_PER_GAME = 200000;

	void SendRandomCommand(Game& game, std::mt19937& rng) {
		if (game.GetPhase() == GamePhase::CHOOSE_TARGET) {
			const auto options = static_cast<unsigned int>(game.GetTargetOptions().size());
			if (rng() % 5 == 0)
				game.CancelTargeting();
			else
				game.ChooseTarget(static_cast<int>(rng() % (options + 1)));	// A veces fuera de rango
			return;
		}

		switch (rng() % 9) {
		case 0:	game.Perform(PlayerAction::Move(0, -1)); break;
		case 1:	game.Perform(PlayerAction::Move(0, 1)); break;
		case 2:	game.Perform(PlayerAction::Move(-1, 0)); break;
		case 3:	game.Perform(PlayerAction::Move(1, 0)); break;
		case 4:
		case 5:	game.Perform(PlayerAction::Attack()); break;
		case 6:	game.Perform(PlayerAction::UseAbility(static_cast<int>(rng() % 3))); break;
		case 7:	game.Perform(PlayerAction::UseItem(static_cast<int>(rng() % 5))); break;
		default: game.Perform(PlayerAction::Skip()); break;
		}
	}

	// Devuelve una descripción del primer problema encontrado, o "" si el estado es coherente
	std::string FindInconsistency(const Game& game) {
		const Map& map = game.GetMap();
		std::set<std::pair<int, int>> occupied;

		for (const auto& p : game.GetPlayers()) {
			if (p->GetHP() < 0 || p->GetHP() > p->GetMaxHP())
				return p->GetName() + " has " + std::to_string(p->GetHP()) + " HP";

			if (!p->IsAlive())
				continue;

			Position pos = p->GetPosition();
			if (map.IsObstacle(pos.x, pos.y))
				return p->GetName() + " stands on a wall or outside the map";
			if (!occupied.insert({ pos.x, pos.y }).second)
				return p->GetName() + " shares a tile with another player";
		}

		switch (game.GetPhase()) {
		case GamePhase::CHOOSE_ACTION:
			if (!game.GetCurrentPlayer().IsAlive())
				return "a dead player has the turn";
			if (!game.GetTargetOptions().empty())
				return "target options left over outside CHOOSE_TARGET";
			break;
		case GamePhase::CHOOSE_TARGET:
			if (game.GetTargetOptions().size() < 2)
				return "choosing a target with fewer than two options";
			break;
		case GamePhase::GAME_OVER:
			if (!game.GetWinner())
				return "the game ended without a winner";
			break;
		}

		const SafeZone& zone = game.GetSafeZone();
		if (zone.minX > zone.maxX || zone.minY > zone.maxY)
			return "the safe zone turned inside out";

		if (game.GetLog().size() > 200)
			return "the log grew past its limit";

		return "";
	}
}

TEST_SUITE("Game: random play") {
	TEST_CASE("random games always finish in a consistent state") {
		std::mt19937 rng(2026);

		for (int gameIndex = 0; gameIndex < GAMES; ++gameIndex) {
			const unsigned int seed = static_cast<unsigned int>(gameIndex);
			const int numPlayers = 2 + gameIndex % 3;
			CAPTURE(seed);
			CAPTURE(numPlayers);

			std::vector<PlayerClass> classes;
			for (int i = 0; i < numPlayers; ++i)
				classes.push_back(static_cast<PlayerClass>((gameIndex + i) % 3));

			Game game(classes, seed);
			std::string problem = FindInconsistency(game);

			for (int command = 0; command < MAX_COMMANDS_PER_GAME && problem.empty()
				&& game.GetPhase() != GamePhase::GAME_OVER; ++command) {
				SendRandomCommand(game, rng);
				problem = FindInconsistency(game);
			}

			if (!problem.empty()) {
				FAIL_CHECK(problem);
				continue;
			}

			CHECK(game.GetPhase() == GamePhase::GAME_OVER);
		}
	}
}
