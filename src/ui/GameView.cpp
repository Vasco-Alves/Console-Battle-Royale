#include "ui/GameView.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include <ftxui/screen/color.hpp>

#include "core/Game.hpp"
#include "core/GameConfig.hpp"

using namespace ftxui;

namespace {
	constexpr int SIDE_PANEL_WIDTH = 44;
	constexpr std::size_t VISIBLE_LOG_ENTRIES = 50;

	Color ClassColor(PlayerClass playerClass) {
		switch (playerClass) {
		case PlayerClass::WARRIOR:	return Color::Red;
		case PlayerClass::ASSASSIN:	return Color::Cyan;
		case PlayerClass::RANGER:	return Color::Green;
		}
		return Color::White;
	}

	Color LogColor(LogKind kind) {
		switch (kind) {
		case LogKind::INFO:		return Color::GrayLight;
		case LogKind::COMBAT:	return Color::White;
		case LogKind::LOOT:		return Color::Yellow;
		case LogKind::DANGER:	return Color::RedLight;
		}
		return Color::White;
	}

	char AbilityKey(int index) {
		return index == 0 ? 'Z' : index == 1 ? 'X' : '?';
	}

	bool Contains(const std::vector<const Character*>& list, const Character* ch) {
		return std::find(list.begin(), list.end(), ch) != list.end();
	}

	const Character* ActivePlayer(const Game& game) {
		return game.GetPhase() == GamePhase::GAME_OVER ? nullptr : &game.GetCurrentPlayer();
	}

	Element Sprite(const Character& ch) {
		Color c = ch.IsAlive() ? ClassColor(ch.GetClass()) : Color::GrayDark;
		return text(std::string(1, ch.GetSprite())) | bold | color(c);
	}

	Element HealthBar(const Character& ch, int width) {
		float ratio = ch.GetMaxHP() > 0 ? static_cast<float>(ch.GetHP()) / static_cast<float>(ch.GetMaxHP()) : 0.0f;
		Color barColor = ratio < 0.25f ? Color::Red : ratio < 0.5f ? Color::Yellow : Color::Green;
		return gauge(ratio) | color(barColor) | size(WIDTH, EQUAL, width);
	}

	// --- Cabecera ---

	Element RenderHeader(const Game& game) {
		int round = game.GetRound();
		int stormRound = game.GetStormStartRound();

		Element status = round < stormRound
			? text(" Loot phase: the storm arrives in " + std::to_string(stormRound - round) + " rounds ") | color(Color::Cyan)
			: text(" The storm is closing in! ") | bold | color(Color::White) | bgcolor(Color::Red);

		return hbox({
			text(" CONSOLE BATTLE ROYALE ") | bold,
			text(" Round " + std::to_string(round) + "  "),
			status,
			filler(),
		});
	}

	// --- Mapa ---

	Element RenderTile(char tile, bool insideZone) {
		switch (tile) {
		case TileType::WALL:	return text("# ") | color(Color::White);
		case TileType::LOOT:	return text("L ") | bold | color(Color::Yellow);
		default:				return insideZone ? text("  ") : text("~ ") | color(Color::Red);
		}
	}

	Element RenderMap(const Game& game) {
		const Map& map = game.GetMap();
		const SafeZone& zone = game.GetSafeZone();
		const auto& players = game.GetPlayers();
		const Character* active = ActivePlayer(game);
		const auto targets = game.GetTargetOptions();

		Elements rows;
		for (int y = 0; y < map.GetHeight(); ++y) {
			Elements cells;
			for (int x = 0; x < map.GetWidth(); ++x) {
				Position pos{ x, y };
				bool insideZone = zone.Contains(pos);

				const Character* occupant = nullptr;
				for (const auto& p : players) {
					if (p->IsAlive() && p->GetPosition() == pos) {
						occupant = p.get();
						break;
					}
				}

				Element cell;
				if (occupant) {
					cell = hbox({ Sprite(*occupant), text(" ") });
					if (Contains(targets, occupant))
						cell = cell | bgcolor(Color::Yellow);
					else if (occupant == active)
						cell = cell | inverted;
					else if (!insideZone)
						cell = cell | bgcolor(Color::Red);
				} else {
					char tile = map.At(x, y).GetSprite();
					cell = RenderTile(tile, insideZone);
					if (!insideZone && tile != TileType::FLOOR)
						cell = cell | bgcolor(Color::Red);
				}

				cells.push_back(cell);
			}
			rows.push_back(hbox(std::move(cells)));
		}

		return window(text(" Map "), vbox(std::move(rows)));
	}

	// --- Paneles laterales ---

	Element RenderPlayers(const Game& game) {
		const Character* active = ActivePlayer(game);

		Elements lines;
		for (const auto& p : game.GetPlayers()) {
			Element hp = p->IsAlive()
				? hbox({ HealthBar(*p, 10), text(" " + std::to_string(p->GetHP())) | size(WIDTH, EQUAL, 4) })
				: text("DEAD") | color(Color::Red);

			lines.push_back(hbox({
				text(p.get() == active ? "> " : "  ") | bold,
				Sprite(*p),
				text(" " + p->GetName()) | size(WIDTH, EQUAL, 9),
				text(p->GetClassName()) | dim | size(WIDTH, EQUAL, 10),
				filler(),
				hp,
			}));
		}

		return window(text(" Players "), vbox(std::move(lines)));
	}

	Element RenderEquipment(const Character& ch) {
		std::string weapon = ch.GetWeapon()
			? ch.GetWeapon()->GetName() + " (+" + std::to_string(ch.GetWeapon()->GetAtkBonus()) + ")"
			: "Fists";
		std::string armor = ch.GetArmor()
			? ch.GetArmor()->GetName() + " (+" + std::to_string(ch.GetArmor()->GetDefBonus()) + ")"
			: "Clothes";

		Elements rows = {
			hbox({ text("HP  "), HealthBar(ch, 20), text(" " + std::to_string(ch.GetHP()) + "/" + std::to_string(ch.GetMaxHP())) }),
			text("ATK " + std::to_string(ch.GetAttack()) + "   DEF " + std::to_string(ch.GetDefense())
				+ "   RANGE " + std::to_string(ch.GetRange())),
			hbox({ text("Weapon ") | dim, text(weapon) | color(Color::Yellow) }),
			hbox({ text("Armor  ") | dim, text(armor) | color(Color::Blue) }),
		};

		if (!ch.GetEffects().empty()) {
			std::string effects;
			for (const auto& e : ch.GetEffects())
				effects += (effects.empty() ? "" : ", ") + e.name + " (" + std::to_string(e.duration) + ")";
			rows.push_back(hbox({ text("Status ") | dim, paragraph(effects) | color(Color::Magenta) }));
		}

		return vbox(std::move(rows));
	}

	Element RenderActions(const Game& game, const Character& ch) {
		Elements rows;

		rows.push_back(text("Items") | dim);
		for (int i = 0; i < ch.GetInventorySize(); ++i) {
			const Consumable* item = ch.GetConsumable(i);
			Element name = item ? text(item->GetName()) | color(Color::Magenta) : text("---") | color(Color::GrayDark);
			rows.push_back(hbox({ text(" [" + std::to_string(i + 1) + "] "), name }));
		}

		rows.push_back(text("Abilities") | dim);
		for (int i = 0; i < ch.GetAbilityCount(); ++i) {
			const Ability* ability = ch.GetAbility(i);
			if (!ability)
				continue;

			Element name = ability->IsReady()
				? text(ability->GetName()) | color(Color::Cyan)
				: text(ability->GetName() + " (ready in " + std::to_string(ability->GetCooldown()) + ")") | color(Color::GrayDark);
			rows.push_back(hbox({ text(std::string(" [") + AbilityKey(i) + "] "), name }));
		}

		auto enemies = game.GetEnemiesInRange(ch);
		if (!enemies.empty()) {
			Elements sprites = { text("Enemies in range: ") | color(Color::Red) };
			for (const Character* e : enemies)
				sprites.push_back(hbox({ Sprite(*e), text(" ") }));
			rows.push_back(hbox(std::move(sprites)));
		}

		return vbox(std::move(rows));
	}

	Element RenderTargets(const Game& game) {
		Elements rows = { text("Choose a target") | bold | color(Color::Yellow) };

		auto targets = game.GetTargetOptions();
		for (std::size_t i = 0; i < targets.size(); ++i) {
			const Character& t = *targets[i];
			rows.push_back(hbox({
				text(" [" + std::to_string(i + 1) + "] "),
				Sprite(t),
				text(" " + t.GetName() + "  "),
				HealthBar(t, 10),
				text(" " + std::to_string(t.GetHP()) + " HP"),
			}));
		}

		rows.push_back(text("[Esc] cancel") | dim);
		return vbox(std::move(rows));
	}

	Element RenderTurnPanel(const Game& game) {
		const Character* active = ActivePlayer(game);
		if (!active)
			return emptyElement();

		const Character& ch = *active;
		Element title = text(" " + ch.GetName() + " - " + ch.GetClassName() + " ") | bold | color(ClassColor(ch.GetClass()));
		Element body = game.GetPhase() == GamePhase::CHOOSE_TARGET ? RenderTargets(game) : RenderActions(game, ch);

		return window(title, vbox({ RenderEquipment(ch), separator(), body }));
	}

	Element RenderLog(const Game& game) {
		const auto& log = game.GetLog();
		std::size_t first = log.size() > VISIBLE_LOG_ENTRIES ? log.size() - VISIBLE_LOG_ENTRIES : 0;

		Elements lines;
		for (std::size_t i = first; i < log.size(); ++i)
			lines.push_back(paragraph(log[i].text) | color(LogColor(log[i].kind)));

		// Mantener visibles las entradas más recientes
		return window(text(" Log "), vbox(std::move(lines)) | focusPositionRelative(0, 1) | yframe | flex);
	}

	// --- Pie y fin de partida ---

	Element RenderFooter(const Game& game) {
		std::string keys;
		switch (game.GetPhase()) {
		case GamePhase::CHOOSE_ACTION:
			keys = "WASD/arrows move  1-" + std::to_string(GameConfig::INVENTORY_SLOTS)
				+ " item  Z/X ability  F attack  Q skip  Ctrl+C quit";
			break;
		case GamePhase::CHOOSE_TARGET:
			keys = "1-9 choose target  Esc cancel";
			break;
		case GamePhase::GAME_OVER:
			keys = "R play again  Q quit";
			break;
		}

		const std::string& notice = game.GetNotice();
		Element noticeElement = notice.empty()
			? emptyElement()
			: text(" " + notice + " ") | bold | color(Color::Black) | bgcolor(Color::Yellow);

		return hbox({ text(" " + keys) | dim, filler(), noticeElement });
	}

	Element RenderVictory(const Game& game) {
		const Character* winner = game.GetWinner();
		Element who = winner
			? hbox({ text("Winner: "), Sprite(*winner), text(" " + winner->GetName() + " (" + winner->GetClassName() + ")") | bold })
			: text("Nobody survived.");

		return vbox({
			text("VICTORY ROYALE") | bold | color(Color::Yellow) | hcenter,
			separator(),
			who | hcenter,
			text(""),
			text("[R] play again   [Q] quit") | dim | hcenter,
		}) | size(WIDTH, GREATER_THAN, 36) | borderDouble | clear_under | center;
	}
}

namespace GameView {
	Element Render(const Game& game) {
		Element side = vbox({
			RenderPlayers(game),
			RenderTurnPanel(game),
			RenderLog(game) | flex,
		}) | size(WIDTH, EQUAL, SIDE_PANEL_WIDTH);

		Element screen = vbox({
			RenderHeader(game),
			hbox({ RenderMap(game), side, filler() }),
			RenderFooter(game),
		});

		if (game.GetPhase() == GamePhase::GAME_OVER)
			screen = dbox({ screen, RenderVictory(game) });

		return screen;
	}

	Size RequiredTerminalSize(const Game& game) {
		const Map& map = game.GetMap();
		// Mapa con borde (2 columnas por casilla) + panel lateral; alto del mapa con borde + cabecera y pie
		return { map.GetWidth() * 2 + 2 + SIDE_PANEL_WIDTH, map.GetHeight() + 2 + 2 };
	}
}
