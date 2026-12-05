#include <doctest/doctest.h>

#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "TestHelpers.hpp"
#include "core/Game.hpp"
#include "core/GameConfig.hpp"
#include "items/factories/ArmorFactory.hpp"
#include "items/factories/ConsumableFactory.hpp"

using namespace TestHelpers;

namespace {
	constexpr PlayerClass WARRIOR = PlayerClass::WARRIOR;
	constexpr PlayerClass ASSASSIN = PlayerClass::ASSASSIN;
	constexpr PlayerClass RANGER = PlayerClass::RANGER;
}

TEST_SUITE("Game: setup") {
	TEST_CASE("a new game starts in round 1 with Player1 to act") {
		Game game({ WARRIOR, RANGER }, 7u);

		CHECK(game.GetPhase() == GamePhase::CHOOSE_ACTION);
		CHECK(game.GetRound() == 1);
		CHECK(game.GetCurrentPlayer().GetName() == "Player1");
		CHECK(game.GetWinner() == nullptr);
		CHECK(game.GetTargetOptions().empty());
		CHECK(game.GetNotice().empty());
		CHECK(LogContains(game, "The match begins! The storm arrives in round 20."));
	}

	TEST_CASE("the map size depends on the number of players") {
		for (int players = GameConfig::MIN_PLAYERS; players <= GameConfig::MAX_PLAYERS; ++players) {
			CAPTURE(players);
			Game game(std::vector<PlayerClass>(static_cast<std::size_t>(players), WARRIOR), 1u);
			CHECK(game.GetMap().GetWidth() == GameConfig::MapSizeFor(players).width);
			CHECK(game.GetMap().GetHeight() == GameConfig::MapSizeFor(players).height);
			CHECK(game.GetPlayers().size() == static_cast<std::size_t>(players));
		}
	}

	TEST_CASE("a game needs between 2 and 4 players") {
		CHECK_THROWS_AS(Game({ WARRIOR }, 1u), std::invalid_argument);
		CHECK_THROWS_AS(Game(std::vector<PlayerClass>(5, WARRIOR), 1u), std::invalid_argument);
	}

	TEST_CASE("the same seed produces the same map and spawn points") {
		Game a({ WARRIOR, RANGER, ASSASSIN }, 99u);
		Game b({ WARRIOR, RANGER, ASSASSIN }, 99u);

		bool sameMap = true;
		for (int y = 0; y < a.GetMap().GetHeight(); ++y)
			for (int x = 0; x < a.GetMap().GetWidth(); ++x)
				sameMap &= a.GetMap().At(x, y).GetSprite() == b.GetMap().At(x, y).GetSprite();
		CHECK(sameMap);

		for (int i = 0; i < 3; ++i)
			CHECK(Player(a, i).GetPosition() == Player(b, i).GetPosition());
	}

	TEST_CASE("players spawn on distinct free tiles") {
		for (unsigned int seed = 0; seed < 50; ++seed) {
			CAPTURE(seed);
			Game game(std::vector<PlayerClass>(4, RANGER), seed);

			std::set<std::pair<int, int>> tiles;
			for (const auto& p : game.GetPlayers()) {
				Position pos = p->GetPosition();
				CHECK_FALSE(game.GetMap().IsObstacle(pos.x, pos.y));
				CHECK(tiles.insert({ pos.x, pos.y }).second);
			}
		}
	}

	TEST_CASE("a prepared game rejects invalid starting positions") {
		SUBCASE("on a wall") {
			Map map = OpenMap();
			map.At(3, 3).SetSprite(TileType::WALL);
			CHECK_THROWS_AS(MakeArena({ { WARRIOR, { 3, 3 } }, { WARRIOR, { 5, 5 } } }, std::move(map)), std::invalid_argument);
		}
		SUBCASE("outside the map") {
			CHECK_THROWS_AS(MakeArena({ { WARRIOR, { -1, 0 } }, { WARRIOR, { 5, 5 } } }), std::invalid_argument);
		}
		SUBCASE("on the same tile") {
			CHECK_THROWS_AS(MakeArena({ { WARRIOR, { 5, 5 } }, { RANGER, { 5, 5 } } }), std::invalid_argument);
		}
		SUBCASE("with too few players") {
			CHECK_THROWS_AS(MakeArena({ { WARRIOR, { 5, 5 } } }), std::invalid_argument);
		}
	}
}

TEST_SUITE("Game: actions") {
	TEST_CASE("blocked moves are rejected and keep the turn") {
		Map map = OpenMap();
		map.At(1, 0).SetSprite(TileType::WALL);
		auto game = MakeArena({ { WARRIOR, { 0, 0 } }, { WARRIOR, { 0, 1 } } }, std::move(map));

		SUBCASE("into a wall") {
			CHECK_FALSE(game->Perform(PlayerAction::Move(1, 0)));
		}
		SUBCASE("off the map") {
			CHECK_FALSE(game->Perform(PlayerAction::Move(-1, 0)));
		}
		SUBCASE("onto another player") {
			CHECK_FALSE(game->Perform(PlayerAction::Move(0, 1)));
		}

		CHECK(game->GetNotice() == "You can't move there.");
		CHECK(game->GetCurrentPlayer().GetName() == "Player1");
		CHECK(Player(*game, 0).GetPosition() == Position{ 0, 0 });
	}

	TEST_CASE("a valid move ends the turn and clears the last notice") {
		auto game = MakeArena({ { WARRIOR, { 5, 5 } }, { WARRIOR, { 10, 10 } } });
		CHECK_FALSE(game->Perform(PlayerAction::Attack()));
		CHECK_FALSE(game->GetNotice().empty());

		CHECK(game->Perform(PlayerAction::Move(0, 1)));
		CHECK(Player(*game, 0).GetPosition() == Position{ 5, 6 });
		CHECK(game->GetNotice().empty());
		CHECK(game->GetCurrentPlayer().GetName() == "Player2");
	}

	TEST_CASE("skipping ends the turn and the last player closes the round") {
		auto game = MakeArena({ { WARRIOR, { 5, 5 } }, { WARRIOR, { 10, 10 } } });

		CHECK(game->Perform(PlayerAction::Skip()));
		CHECK(LogContains(*game, "Player1 waits."));
		CHECK(game->GetCurrentPlayer().GetName() == "Player2");
		CHECK(game->GetRound() == 1);

		CHECK(game->Perform(PlayerAction::Skip()));
		CHECK(game->GetCurrentPlayer().GetName() == "Player1");
		CHECK(game->GetRound() == 2);
	}

	TEST_CASE("attacking a single enemy in range hits it at once") {
		auto game = MakeArena({ { WARRIOR, { 5, 5 } }, { WARRIOR, { 15, 15 } } });
		CHECK_FALSE(game->Perform(PlayerAction::Attack()));
		CHECK(game->GetNotice() == "No enemies in range.");

		// Diagonal: la distancia de Chebyshev la cuenta como 1
		auto close = MakeArena({ { WARRIOR, { 5, 5 } }, { WARRIOR, { 6, 6 } } });
		CHECK(close->GetEnemiesInRange(Player(*close, 0)).size() == 1);
		CHECK(close->Perform(PlayerAction::Attack()));
		CHECK(Player(*close, 1).GetHP() == 98);	// ATK 6 - DEF 4
		CHECK(LogContains(*close, "Player1 attacks Player2 for 2 damage."));
		CHECK(close->GetPhase() == GamePhase::CHOOSE_ACTION);
		CHECK(close->GetCurrentPlayer().GetName() == "Player2");
	}

	TEST_CASE("the attack range uses Chebyshev distance") {
		auto inRange = MakeArena({ { RANGER, { 5, 5 } }, { WARRIOR, { 8, 7 } } });		// dx 3, dy 2
		CHECK(inRange->GetEnemiesInRange(Player(*inRange, 0)).size() == 1);

		auto outOfRange = MakeArena({ { RANGER, { 5, 5 } }, { WARRIOR, { 9, 5 } } });	// dx 4
		CHECK(outOfRange->GetEnemiesInRange(Player(*outOfRange, 0)).empty());
	}

	TEST_CASE("with several enemies in range the player chooses a target") {
		auto game = MakeArena({ { WARRIOR, { 5, 5 } }, { WARRIOR, { 6, 5 } }, { WARRIOR, { 4, 4 } } });
		REQUIRE(game->Perform(PlayerAction::Attack()));
		REQUIRE(game->GetPhase() == GamePhase::CHOOSE_TARGET);
		REQUIRE(game->GetTargetOptions().size() == 2);
		CHECK(game->GetCurrentPlayer().GetName() == "Player1");

		SUBCASE("other actions wait until a target is chosen") {
			CHECK_FALSE(game->Perform(PlayerAction::Skip()));
			CHECK(game->GetPhase() == GamePhase::CHOOSE_TARGET);
		}
		SUBCASE("an invalid index is rejected") {
			CHECK_FALSE(game->ChooseTarget(2));
			CHECK_FALSE(game->ChooseTarget(-1));
			CHECK(game->GetNotice() == "Invalid target.");
			CHECK(game->GetPhase() == GamePhase::CHOOSE_TARGET);
		}
		SUBCASE("cancelling goes back to choosing an action") {
			game->CancelTargeting();
			CHECK(game->GetPhase() == GamePhase::CHOOSE_ACTION);
			CHECK(game->GetTargetOptions().empty());
			CHECK(game->GetCurrentPlayer().GetName() == "Player1");
		}
		SUBCASE("only the chosen target takes the hit") {
			const Character* chosen = game->GetTargetOptions()[1];
			const Character* other = game->GetTargetOptions()[0];
			CHECK(game->ChooseTarget(1));
			CHECK(chosen->GetHP() < chosen->GetMaxHP());
			CHECK(other->GetHP() == other->GetMaxHP());
			CHECK(game->GetPhase() == GamePhase::CHOOSE_ACTION);
			CHECK(game->GetCurrentPlayer().GetName() == "Player2");
		}
	}

	TEST_CASE("abilities") {
		auto game = MakeArena({ { WARRIOR, { 1, 1 } }, { RANGER, { 20, 15 } } });

		SUBCASE("one without a target resolves at once and starts its cooldown") {
			CHECK(game->Perform(PlayerAction::UseAbility(1)));	// Battle Cry
			CHECK(Player(*game, 0).HasStatus(EffectType::ATTACK_BOOST));
			CHECK(Player(*game, 0).HasStatus(EffectType::DEFENSE_BOOST));
			CHECK(LogContains(*game, "Player1 roars!"));

			CHECK(game->Perform(PlayerAction::Skip()));		// Player2
			CHECK_FALSE(game->Perform(PlayerAction::UseAbility(1)));
			CHECK(game->GetNotice() == "Battle Cry is on cooldown (4 turns left).");
		}
		SUBCASE("one that needs a target is rejected with nobody in range") {
			CHECK_FALSE(game->Perform(PlayerAction::UseAbility(0)));
			CHECK(game->GetNotice() == "No targets in range for Heavy Strike.");
			CHECK(Player(*game, 0).GetAbility(0)->IsReady());
		}
		SUBCASE("an empty slot is rejected") {
			CHECK_FALSE(game->Perform(PlayerAction::UseAbility(2)));
			CHECK(game->GetNotice() == "No ability in that slot.");
			CHECK_FALSE(game->Perform(PlayerAction::UseAbility(-1)));
		}

		CHECK(game->GetPhase() == GamePhase::CHOOSE_ACTION);
	}

	TEST_CASE("Headshot reaches further than a normal attack") {
		auto game = MakeArena({ { RANGER, { 1, 1 } }, { WARRIOR, { 7, 1 } } });	// distancia 6 = alcance 3 + 3

		CHECK_FALSE(game->Perform(PlayerAction::Attack()));
		CHECK(game->Perform(PlayerAction::UseAbility(1)));
		CHECK(Player(*game, 1).GetHP() == 97);	// 150% de ATK 5 = 7, - DEF 4
		CHECK(LogContains(*game, "Player1 snipes Player2 for 3 damage!"));
	}

	TEST_CASE("using items") {
		SUBCASE("an empty slot is rejected") {
			auto game = MakeArena({ { WARRIOR, { 1, 1 } }, { WARRIOR, { 10, 10 } } });
			CHECK_FALSE(game->Perform(PlayerAction::UseItem(0)));
			CHECK(game->GetNotice() == "That inventory slot is empty.");
			CHECK_FALSE(game->Perform(PlayerAction::UseItem(99)));
		}
		SUBCASE("a health potion heals and frees its slot") {
			auto players = MakePlayers({ { WARRIOR, { 1, 1 } }, { WARRIOR, { 10, 10 } } });
			players[0]->TryPickUpConsumable(ConsumableFactory::CreateConsumable(ConsumableType::HEALTH_POTION, nullptr));
			players[0]->TakeDirectDamage(50);
			Game game(OpenMap(), std::move(players), 1u);

			CHECK(game.Perform(PlayerAction::UseItem(0)));
			CHECK(Player(game, 0).GetHP() == 50 + GameConfig::Items::HEALTH_POTION_HEAL);
			CHECK(Player(game, 0).GetConsumable(0) == nullptr);
			CHECK(game.GetCurrentPlayer().GetName() == "Player2");
		}
		SUBCASE("a teleport scroll moves the player to the chosen tile") {
			auto players = MakePlayers({ { WARRIOR, { 1, 1 } }, { WARRIOR, { 10, 10 } } });
			players[0]->TryPickUpConsumable(ConsumableFactory::CreateConsumable(ConsumableType::TELEPORT_SCROLL,
				[] { return Position{ 7, 9 }; }));
			Game game(OpenMap(), std::move(players), 1u);

			CHECK(game.Perform(PlayerAction::UseItem(0)));
			CHECK(Player(game, 0).GetPosition() == Position{ 7, 9 });
			CHECK(Player(game, 0).GetConsumable(0) == nullptr);
		}
	}

	TEST_CASE("stepping on loot picks it up and clears the tile") {
		Map map = OpenMap();
		map.At(2, 1).SetSprite(TileType::LOOT);
		auto game = MakeArena({ { WARRIOR, { 1, 1 } }, { WARRIOR, { 10, 10 } } }, std::move(map));

		CHECK(game->Perform(PlayerAction::Move(1, 0)));
		CHECK(game->GetMap().At(2, 1).GetSprite() == TileType::FLOOR);
		CHECK(game->GetLog().back().kind == LogKind::LOOT);

		// Sin equipo previo y con la vida llena, cualquier objeto acaba equipado o en el inventario
		const Character& p = Player(*game, 0);
		bool gotSomething = p.GetWeapon() || p.GetArmor() || p.GetConsumable(0);
		CHECK(gotSomething);
	}
}

TEST_SUITE("Game: start of turn") {
	TEST_CASE("poison can kill at the start of a turn and end the game") {
		auto players = MakePlayers({ { WARRIOR, { 1, 1 } }, { WARRIOR, { 10, 10 } } });
		players[1]->TakeDirectDamage(97);
		players[1]->AddEffect({ EffectType::POISON, 3, 5, "Poison" });
		Game game(OpenMap(), std::move(players), 1u);

		CHECK(game.Perform(PlayerAction::Skip()));
		CHECK(LogContains(game, "Player2 takes 3 poison damage."));
		CHECK(LogContains(game, "Player2 succumbed to poison!"));
		CHECK(game.GetPhase() == GamePhase::GAME_OVER);
		CHECK(game.GetWinner() == &Player(game, 0));
		CHECK(LogContains(game, "Player1 wins the Battle Royale!"));

		CHECK_FALSE(game.Perform(PlayerAction::Skip()));
		CHECK_FALSE(game.ChooseTarget(0));
	}

	TEST_CASE("a stunned player loses exactly one turn") {
		auto players = MakePlayers({ { WARRIOR, { 1, 1 } }, { WARRIOR, { 10, 10 } } });
		players[1]->AddEffect({ EffectType::STUN, 1, 0, "Stun" });
		Game game(OpenMap(), std::move(players), 1u);

		CHECK(game.Perform(PlayerAction::Skip()));
		CHECK(LogContains(game, "Player2 is stunned and loses the turn!"));
		CHECK(game.GetCurrentPlayer().GetName() == "Player1");
		CHECK(game.GetRound() == 2);
		CHECK_FALSE(Player(game, 1).HasStatus(EffectType::STUN));

		CHECK(game.Perform(PlayerAction::Skip()));
		CHECK(game.GetCurrentPlayer().GetName() == "Player2");
	}

	TEST_CASE("the storm") {
		auto players = MakePlayers({ { WARRIOR, { 0, 0 } }, { WARRIOR, { 10, 10 } } });
		players[0]->EquipArmor(ArmorFactory::CreateArmor(ArmorType::PLATE));

		SUBCASE("stays away before its start round") {
			Game game(OpenMap(), std::move(players), 1u);
			SkipToRound(game, GameConfig::Storm::START_ROUND - 1);

			CHECK(game.GetSafeZone().minX == 0);
			CHECK_FALSE(LogContains(game, "storm damage"));
			CHECK(Player(game, 0).GetHP() == 100);
		}
		SUBCASE("hurts players outside the safe zone, ignoring armor") {
			Game game(OpenMap(), std::move(players), 1u);
			SkipToRound(game, GameConfig::Storm::START_ROUND);

			CHECK(LogContains(game, "The storm has arrived!"));
			CHECK(LogContains(game, "The safe zone shrinks!"));
			CHECK(game.GetSafeZone().minX == 1);
			CHECK(LogContains(game, "Player1 takes 5 storm damage."));
			CHECK(Player(game, 0).GetHP() == 100 - GameConfig::Storm::DAMAGE);
			CHECK(Player(game, 1).GetHP() == 100);
		}
		SUBCASE("can kill and decide the game") {
			players[0]->TakeDirectDamage(96);
			Game game(OpenMap(), std::move(players), 1u);
			SkipToRound(game, GameConfig::Storm::START_ROUND);

			CHECK(LogContains(game, "Player1 was consumed by the storm!"));
			CHECK(game.GetPhase() == GamePhase::GAME_OVER);
			CHECK(game.GetWinner() == &Player(game, 1));
		}
	}

	TEST_CASE("the game reports when and how the zone shrinks next") {
		auto game = MakeArena({ { WARRIOR, { 10, 10 } }, { WARRIOR, { 12, 10 } } });
		CHECK(game->GetRoundsUntilShrink() == GameConfig::Storm::START_ROUND - 1);
		CHECK(game->GetNextSafeZone() == SafeZone{ 1, 1, ARENA_WIDTH - 2, ARENA_HEIGHT - 2 });

		SkipToRound(*game, GameConfig::Storm::START_ROUND);
		CHECK(game->GetRoundsUntilShrink() == GameConfig::Storm::ROUNDS_PER_SHRINK);
		CHECK(game->GetNextSafeZone().minX == game->GetSafeZone().minX + 1);
	}

	TEST_CASE("air drops start falling when the storm arrives") {
		auto game = MakeArena({ { WARRIOR, { 10, 10 } }, { WARRIOR, { 12, 10 } } });

		SkipToRound(*game, GameConfig::Storm::START_ROUND - 1);
		CHECK(CountTiles(game->GetMap(), TileType::LOOT) == 0);

		SkipToRound(*game, GameConfig::Storm::START_ROUND);
		CHECK(LogContains(*game, "An air drop landed inside the safe zone!"));
		CHECK(CountTiles(game->GetMap(), TileType::LOOT) == 1);
	}
}

TEST_SUITE("Game: end") {
	TEST_CASE("slaying the last enemy wins the game") {
		auto players = MakePlayers({ { ASSASSIN, { 1, 1 } }, { RANGER, { 2, 2 } } });
		players[1]->TakeDirectDamage(79);
		Game game(OpenMap(), std::move(players), 1u);

		CHECK(game.Perform(PlayerAction::Attack()));
		CHECK(LogContains(game, "Player2 has been slain by Player1!"));
		CHECK(game.GetPhase() == GamePhase::GAME_OVER);
		CHECK(game.GetWinner() == &Player(game, 0));
	}

	TEST_CASE("the log keeps only the latest 200 entries") {
		// Mapa grande para que la tormenta no alcance a nadie en 125 rondas
		auto game = MakeArena({ { WARRIOR, { 30, 30 } }, { WARRIOR, { 32, 30 } } }, OpenMap(61, 61));
		for (int i = 0; i < 250; ++i)
			REQUIRE(game->Perform(PlayerAction::Skip()));

		CHECK(game->GetLog().size() == 200);
		CHECK_FALSE(LogContains(*game, "The match begins!"));
		CHECK(game->GetLog().back().round == game->GetRound() - 1);
	}
}
