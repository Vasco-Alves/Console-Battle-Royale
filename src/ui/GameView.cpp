#include "ui/GameView.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include <ftxui/dom/linear_gradient.hpp>
#include <ftxui/screen/string.hpp>

#include "core/Game.hpp"
#include "core/GameConfig.hpp"

using namespace ftxui;

namespace {
	constexpr int SIDE_PANEL_WIDTH = 44;
	constexpr int SIDE_INNER_WIDTH = SIDE_PANEL_WIDTH - 2;	// Sin el borde
	constexpr std::size_t VISIBLE_LOG_ENTRIES = 60;
	constexpr int SHRINK_WARNING_ROUNDS = 2;				// Rondas de aviso antes de reducir la zona

	// --- Paleta ---
	// ftxui::Color adapta el color a la terminal al construirse, así que se crea al usarlo
	struct Rgb {
		std::uint8_t r, g, b;
		operator Color() const { return Color::RGB(r, g, b); }
	};

	constexpr Rgb WALL{ 118, 118, 118 };
	constexpr Rgb STORM_WALL{ 120, 52, 52 };
	constexpr Rgb STORM_BG{ 72, 16, 20 };		// Fuera de la zona segura
	constexpr Rgb RING_BG{ 80, 52, 8 };			// Se pierde en la próxima reducción
	constexpr Rgb RANGE_BG{ 24, 34, 58 };		// Al alcance del jugador actual
	constexpr Rgb TRACK{ 58, 58, 58 };			// Fondo de las barras de vida
	constexpr Rgb LOOT{ 250, 204, 60 };
	constexpr Rgb CHIP_BG{ 200, 200, 200 };

	// Una casilla del mapa: el glifo ocupa las columnas de la escala
	struct Tile {
		std::string glyph;	// 1 carácter visible; en WIDE se completa con un espacio o se repite
		Color fg = Color::Default;
		Color bg = Color::Default;
		bool bold = false;
	};

	Element RenderTileElement(const Tile& tile) {
		Element e = text(tile.glyph);
		if (tile.bold)
			e = e | bold;
		if (tile.fg != Color::Default)
			e = e | color(tile.fg);
		if (tile.bg != Color::Default)
			e = e | bgcolor(tile.bg);
		return e;
	}

	Color LogColor(LogKind kind) {
		switch (kind) {
		case LogKind::INFO:		return Color::GrayLight;
		case LogKind::COMBAT:	return Color::White;
		case LogKind::LOOT:		return LOOT;
		case LogKind::DANGER:	return Color::RGB(255, 110, 110);
		}
		return Color::White;
	}

	const char* AbilityKey(int index) {
		return index == 0 ? "Z" : index == 1 ? "X" : "?";
	}

	const Character* ActivePlayer(const Game& game) {
		return game.GetPhase() == GamePhase::GAME_OVER ? nullptr : &game.GetCurrentPlayer();
	}

	int ChebyshevDistance(const Position& a, const Position& b) {
		return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
	}

	std::string Plural(int n, const char* word) {
		return std::to_string(n) + " " + word + (n == 1 ? "" : "s");
	}

	Element Sprite(const Character& ch) {
		Color c = ch.IsAlive() ? GameView::ClassColor(ch.GetClass()) : Color::GrayDark;
		return text(std::string(1, ch.GetSprite())) | bold | color(c);
	}

	Element KeyChip(const std::string& key, bool enabled = true) {
		return text(" " + key + " ") | bold | color(Color::Black) | bgcolor(enabled ? Color(CHIP_BG) : Color(Color::GrayDark));
	}

	std::string Repeat(const std::string& s, int count) {
		std::string out;
		for (int i = 0; i < count; ++i)
			out += s;
		return out;
	}

	// Barra fina (una línea por casilla) para que varias barras seguidas no se junten en un bloque
	Element HealthBar(const Character& ch, int width) {
		const int hp = ch.GetHP();
		const int maxHp = std::max(ch.GetMaxHP(), 1);
		int filled = (hp * width + maxHp / 2) / maxHp;
		if (hp > 0)
			filled = std::clamp(filled, 1, width);

		const float ratio = static_cast<float>(hp) / static_cast<float>(maxHp);
		const Color barColor = ratio < 0.25f ? Color::RGB(230, 60, 60)
			: ratio < 0.5f ? Color::RGB(240, 190, 50)
			: Color::RGB(80, 200, 100);
		return hbox({
			text(Repeat("━", filled)) | color(barColor),
			text(Repeat("━", width - filled)) | color(TRACK),
		});
	}

	// Ventana superpuesta en el centro. El margen vacío evita que su borde se funda con las líneas de debajo.
	Element Overlay(Element box) {
		return vbox({ text(""), hbox({ text(" "), std::move(box), text(" ") }), text("") }) | clear_under | center;
	}

	// Una columna libre a cada lado dentro de un recuadro
	Element Padded(Element content) {
		return hbox({ text(" "), std::move(content) | flex, text(" ") });
	}

	Element Title(const std::string& label) {
		return text(" " + label + " ") | bold;
	}

	// --- Mapa ---

	// Rejilla con el jugador vivo de cada casilla (o nullptr)
	std::vector<const Character*> OccupantGrid(const Game& game) {
		const Map& map = game.GetMap();
		std::vector<const Character*> grid(static_cast<std::size_t>(map.GetWidth() * map.GetHeight()), nullptr);
		for (const auto& p : game.GetPlayers()) {
			const Position& pos = p->GetPosition();
			if (p->IsAlive() && map.IsInsideMap(pos.x, pos.y))
				grid[static_cast<std::size_t>(pos.y * map.GetWidth() + pos.x)] = p.get();
		}
		return grid;
	}

	// Qué se ve en el mapa y con qué prioridad se tiñe el suelo
	struct MapContext {
		const Game& game;
		GameView::MapScale scale;
		SafeZone zone;
		SafeZone nextZone;
		bool showRing;					// Avisar de las casillas que va a cubrir la tormenta
		const Character* active;
		int activeRange;				// < 0 si no se muestra el alcance
		std::vector<const Character*> targets;
		std::vector<const Character*> occupants;

		MapContext(const Game& g, GameView::MapScale s)
			: game(g), scale(s), zone(g.GetSafeZone()), nextZone(g.GetNextSafeZone()),
			  active(ActivePlayer(g)), targets(g.GetTargetOptions()), occupants(OccupantGrid(g)) {
			int rounds = g.GetRoundsUntilShrink();
			showRing = rounds >= 1 && rounds <= SHRINK_WARNING_ROUNDS;
			activeRange = (active && g.GetPhase() == GamePhase::CHOOSE_ACTION) ? active->GetRange() : -1;
		}

		bool Wide() const { return scale == GameView::MapScale::WIDE; }

		Color FloorBackground(const Position& pos) const {
			if (!zone.Contains(pos))
				return STORM_BG;
			if (showRing && !nextZone.Contains(pos))
				return RING_BG;
			if (activeRange >= 0 && ChebyshevDistance(pos, active->GetPosition()) <= activeRange)
				return RANGE_BG;
			return Color::Default;
		}

		int TargetNumber(const Character* ch) const {
			auto it = std::find(targets.begin(), targets.end(), ch);
			return it == targets.end() ? 0 : static_cast<int>(it - targets.begin()) + 1;
		}
	};

	Tile WallTile(bool inStorm, bool wide) {
		return { wide ? "██" : "█", inStorm ? STORM_WALL : WALL };
	}

	Tile LootTile(Color bg, bool wide) {
		return { wide ? "♦ " : "♦", LOOT, bg, true };
	}

	Tile FloorTile(Color bg, bool wide) {
		return { wide ? "  " : " ", Color::Default, bg };
	}

	Tile PlayerTile(const MapContext& ctx, const Character& ch, Color floorBg) {
		std::string sprite(1, ch.GetSprite());
		const bool wide = ctx.Wide();

		if (int number = ctx.TargetNumber(&ch); number > 0)
			return { wide ? sprite + std::to_string(number) : sprite, Color::Black, Color::Yellow, true };

		if (&ch == ctx.active)
			return { wide ? sprite + " " : sprite, Color::Black, GameView::ClassColor(ch.GetClass()), true };

		return { wide ? sprite + " " : sprite, GameView::ClassColor(ch.GetClass()), floorBg, true };
	}

	Element RenderMap(const MapContext& ctx) {
		const Map& map = ctx.game.GetMap();
		const bool wide = ctx.Wide();

		Elements rows;
		for (int y = 0; y < map.GetHeight(); ++y) {
			Elements cells;
			for (int x = 0; x < map.GetWidth(); ++x) {
				Position pos{ x, y };
				Color floorBg = ctx.FloorBackground(pos);
				const Character* occupant = ctx.occupants[static_cast<std::size_t>(y * map.GetWidth() + x)];

				Tile tile;
				if (occupant)
					tile = PlayerTile(ctx, *occupant, floorBg);
				else if (map.At(x, y).GetSprite() == TileType::WALL)
					tile = WallTile(!ctx.zone.Contains(pos), wide);
				else if (map.At(x, y).GetSprite() == TileType::LOOT)
					tile = LootTile(floorBg, wide);
				else
					tile = FloorTile(floorBg, wide);

				cells.push_back(RenderTileElement(tile));
			}
			rows.push_back(hbox(std::move(cells)));
		}

		return window(Title("Map"), vbox(std::move(rows)));
	}

	// --- Cabecera ---

	Element StormChip(const Game& game) {
		int rounds = game.GetRoundsUntilShrink();
		bool beforeStorm = game.GetRound() < game.GetStormStartRound();

		if (rounds < 0)
			return text(" Final zone ") | bold | color(Color::RGB(255, 110, 110));
		if (rounds == 1) {
			std::string label = beforeStorm ? " The storm arrives next round! " : " The zone shrinks next round! ";
			return text(label) | bold | color(Color::White) | bgcolor(Color::RGB(170, 30, 30));
		}

		std::string label = (beforeStorm ? " Storm arrives in " : " Zone shrinks in ") + Plural(rounds, "round") + " ";
		if (!beforeStorm)
			return text(label) | color(Color::RGB(255, 110, 110));
		return text(label) | color(rounds <= SHRINK_WARNING_ROUNDS ? Color::Yellow : Color::Cyan);
	}

	Element RenderHeader(const Game& game, int width) {
		// Cada separador es un nodo propio: un mismo Element no puede aparecer dos veces
		auto divider = [] { return text(" │ ") | dim; };
		Element round = text("Round " + std::to_string(game.GetRound())) | bold;

		Element turn;
		std::string turnText;
		if (const Character* active = ActivePlayer(game)) {
			std::string cls = std::string(" (") + active->GetClassName() + ")";
			turnText = std::string(1, active->GetSprite()) + " " + active->GetName() + "'s turn" + cls;
			turn = hbox({ Sprite(*active), text(" " + active->GetName() + "'s turn"), text(cls) | dim });
		} else {
			turnText = "Game over";
			turn = text(turnText) | bold;
		}

		const std::string title = " CONSOLE BATTLE ROYALE";
		const std::string roundText = "Round " + std::to_string(game.GetRound());
		const int chipWidth = 32;	// Aviso de tormenta más largo
		const int withTitle = string_width(title) + 3 + string_width(roundText) + 3 + string_width(turnText) + chipWidth;

		Elements parts;
		if (withTitle <= width) {
			parts.push_back(text(title) | bold | color(LinearGradient(Color::Yellow, Color::RGB(255, 90, 60))));
			parts.push_back(divider());
		} else {
			parts.push_back(text(" "));
		}
		parts.push_back(round);
		parts.push_back(divider());
		parts.push_back(turn);
		parts.push_back(filler());
		if (game.GetPhase() != GamePhase::GAME_OVER)
			parts.push_back(StormChip(game));
		return hbox(std::move(parts));
	}

	// --- Paneles laterales ---

	Element RenderPlayers(const Game& game) {
		const Character* active = ActivePlayer(game);

		Elements lines;
		for (const auto& p : game.GetPlayers()) {
			const bool alive = p->IsAlive();
			Element marker = p.get() == active ? text("► ") | bold | color(GameView::ClassColor(p->GetClass())) : text("  ");
			Element name = text(" " + p->GetName()) | size(WIDTH, EQUAL, 10);
			Element cls = text(p->GetClassName()) | dim | size(WIDTH, EQUAL, 9);
			Element hp = alive
				? hbox({ HealthBar(*p, 12), text(std::to_string(p->GetHP())) | align_right | size(WIDTH, EQUAL, 4) })
				: text("eliminated") | dim;

			Element line = hbox({ marker, Sprite(*p), alive ? name : name | strikethrough | dim, cls, filler(), hp });
			lines.push_back(alive ? line : line | dim);
		}

		return window(Title("Players"), vbox(std::move(lines)));
	}

	Element StatValue(const char* label, int value, bool boosted) {
		Element number = text(std::to_string(value)) | bold;
		if (boosted)
			number = number | color(Color::RGB(80, 220, 100));
		return hbox({ text(std::string(label) + " ") | dim, number, text("   ") });
	}

	Element EquipmentLine(const char* label, const std::string& name, const std::string& bonus, Color tint) {
		Element value = name.empty()
			? text("none") | dim
			: hbox({ text(name) | color(tint), text("  " + bonus) | dim });
		return hbox({ text(label) | dim | size(WIDTH, EQUAL, 8), value });
	}

	Color EffectColor(EffectType type) {
		switch (type) {
		case EffectType::POISON:		return Color::RGB(200, 90, 220);
		case EffectType::ATTACK_BOOST:
		case EffectType::DEFENSE_BOOST:	return Color::RGB(80, 200, 100);
		case EffectType::STUN:			return Color::Yellow;
		case EffectType::NONE:			break;
		}
		return Color::GrayLight;
	}

	Element RenderStats(const Character& ch) {
		Elements rows;
		rows.push_back(hbox({
			text("HP      ") | dim,
			HealthBar(ch, 22),
			text(" " + std::to_string(ch.GetHP()) + "/" + std::to_string(ch.GetMaxHP())) | bold,
		}));
		rows.push_back(hbox({
			text("        "),
			StatValue("ATK", ch.GetAttack(), ch.HasStatus(EffectType::ATTACK_BOOST)),
			StatValue("DEF", ch.GetDefense(), ch.HasStatus(EffectType::DEFENSE_BOOST)),
			StatValue("RNG", ch.GetRange(), false),
		}));

		const Weapon* weapon = ch.GetWeapon();
		std::string weaponBonus;
		if (weapon) {
			weaponBonus = "+" + std::to_string(weapon->GetAtkBonus()) + " atk";
			if (weapon->GetRangeBonus() > 0)
				weaponBonus += " +" + std::to_string(weapon->GetRangeBonus()) + " rng";
		}
		rows.push_back(EquipmentLine("Weapon", weapon ? weapon->GetName() : "", weaponBonus, LOOT));

		const Armor* armor = ch.GetArmor();
		rows.push_back(EquipmentLine("Armor", armor ? armor->GetName() : "",
			armor ? "+" + std::to_string(armor->GetDefBonus()) + " def" : "", Color::RGB(110, 160, 255)));

		if (!ch.GetEffects().empty()) {
			Elements chips;
			for (const auto& e : ch.GetEffects()) {
				chips.push_back(text(" " + e.name + " " + Plural(e.duration, "turn") + " ")
					| color(Color::Black) | bgcolor(EffectColor(e.type)));
				chips.push_back(text(" "));
			}
			rows.push_back(hbox({ text("Status  ") | dim, hflow(std::move(chips)) | flex }));
		}

		return vbox(std::move(rows));
	}

	Element RenderActions(const Game& game, const Character& ch) {
		Elements rows;

		// Objetos en dos columnas
		constexpr int SLOT_WIDTH = SIDE_INNER_WIDTH / 2;
		for (int i = 0; i < ch.GetInventorySize(); i += 2) {
			Elements pair;
			for (int slot = i; slot < std::min(i + 2, ch.GetInventorySize()); ++slot) {
				const Consumable* item = ch.GetConsumable(slot);
				Element name = item ? text(" " + item->GetName()) | color(Color::RGB(220, 130, 230)) : text(" empty") | dim;
				pair.push_back(hbox({ KeyChip(std::to_string(slot + 1), item != nullptr), name }) | size(WIDTH, EQUAL, SLOT_WIDTH));
			}
			rows.push_back(hbox(std::move(pair)));
		}

		for (int i = 0; i < ch.GetAbilityCount(); ++i) {
			const Ability* ability = ch.GetAbility(i);
			if (!ability)
				continue;

			const bool ready = ability->IsReady();
			Element state = ready
				? text("ready") | bold | color(Color::RGB(80, 220, 100))
				: text(Plural(ability->GetCooldown(), "turn")) | dim;
			rows.push_back(hbox({
				KeyChip(AbilityKey(i), ready),
				text(" " + ability->GetName()) | color(ready ? Color::Cyan : Color::GrayDark),
				filler(),
				state,
			}));
		}

		auto enemies = game.GetEnemiesInRange(ch);
		if (enemies.empty()) {
			rows.push_back(text("No enemies in range") | dim);
		} else {
			Elements line = { text("In range ") | color(Color::RGB(255, 110, 110)) };
			for (const Character* e : enemies)
				line.push_back(hbox({ Sprite(*e), text(" ") }));
			line.push_back(filler());
			line.push_back(GameView::KeyHint("F", "attack"));
			rows.push_back(hbox(std::move(line)));
		}

		return vbox(std::move(rows));
	}

	Element RenderTargets(const Game& game) {
		Elements rows = { text("Choose a target") | bold | color(Color::Yellow) };

		auto targets = game.GetTargetOptions();
		for (std::size_t i = 0; i < targets.size(); ++i) {
			const Character& t = *targets[i];
			rows.push_back(hbox({
				KeyChip(std::to_string(i + 1)),
				text(" "),
				Sprite(t),
				text(" " + t.GetName()) | size(WIDTH, EQUAL, 10),
				text(t.GetClassName()) | dim | size(WIDTH, EQUAL, 9),
				filler(),
				HealthBar(t, 10),
				text(std::to_string(t.GetHP())) | align_right | size(WIDTH, EQUAL, 4),
			}));
		}

		rows.push_back(hbox({ GameView::KeyHint("Esc", "cancel") }));
		return vbox(std::move(rows));
	}

	Element RenderTurnPanel(const Game& game) {
		const Character* active = ActivePlayer(game);
		if (!active)
			return emptyElement();

		const Character& ch = *active;
		Element title = hbox({
			text(" "),
			Sprite(ch),
			text(" " + ch.GetName() + " · " + ch.GetClassName() + " ") | bold | color(GameView::ClassColor(ch.GetClass())),
		});
		Element body = game.GetPhase() == GamePhase::CHOOSE_TARGET ? RenderTargets(game) : RenderActions(game, ch);

		return window(title, vbox({ RenderStats(ch), separatorLight(), body }));
	}

	Element RoundDivider(int round) {
		std::string label = "── Round " + std::to_string(round) + " ";
		int rest = std::max(SIDE_INNER_WIDTH - string_width(label), 0);
		return text(label + Repeat("─", rest)) | dim;
	}

	Element RenderLog(const Game& game) {
		const auto& log = game.GetLog();
		const int currentRound = game.GetRound();
		std::size_t first = log.size() > VISIBLE_LOG_ENTRIES ? log.size() - VISIBLE_LOG_ENTRIES : 0;

		Elements lines;
		int lastRound = -1;
		for (std::size_t i = first; i < log.size(); ++i) {
			const LogEntry& entry = log[i];
			if (entry.round != lastRound) {
				if (lastRound != -1)
					lines.push_back(RoundDivider(entry.round));
				lastRound = entry.round;
			}

			Element line = paragraph(entry.text) | color(LogColor(entry.kind));
			lines.push_back(entry.round < currentRound ? line | dim : line);
		}

		// Mantener visibles las entradas más recientes
		return window(Title("Log"), vbox(std::move(lines)) | focusPositionRelative(0, 1) | yframe | flex);
	}

	// --- Pie y fin de partida ---

	struct Hint {
		std::string key;
		std::string label;
	};

	int HintWidth(const Hint& hint) {
		return string_width(hint.key) + 2 + string_width(hint.label) + 2;
	}

	std::vector<Hint> HintsFor(const Game& game) {
		switch (game.GetPhase()) {
		case GamePhase::CHOOSE_ACTION:
			return {
				{ "WASD", "move" }, { "F", "attack" }, { "Z X", "abilities" },
				{ "1-" + std::to_string(GameConfig::INVENTORY_SLOTS), "items" }, { "Q", "pass" }, { "H", "help" },
			};
		case GamePhase::CHOOSE_TARGET:
			return {
				{ "1-" + std::to_string(game.GetTargetOptions().size()), "choose target" }, { "Esc", "cancel" }, { "H", "help" },
			};
		case GamePhase::GAME_OVER:
			return { { "R", "play again" }, { "Q", "quit" } };
		}
		return {};
	}

	Element RenderFooter(const Game& game, int width) {
		Elements parts;
		int used = 0;

		const std::string& notice = game.GetNotice();
		if (!notice.empty()) {
			std::string label = " " + notice + " ";
			parts.push_back(text(label) | bold | color(Color::Black) | bgcolor(Color::Yellow));
			parts.push_back(text(" "));
			used += string_width(label) + 1;
		}

		// Las teclas que no caben se omiten (H abre la ayuda completa)
		for (const Hint& hint : HintsFor(game)) {
			if (used + HintWidth(hint) > width)
				continue;
			parts.push_back(GameView::KeyHint(hint.key, hint.label));
			used += HintWidth(hint);
		}

		parts.push_back(filler());
		return hbox(std::move(parts));
	}

	Element RenderVictory(const Game& game) {
		const Character* winner = game.GetWinner();

		Elements rows;
		rows.push_back(text("V I C T O R Y   R O Y A L E") | bold | color(LinearGradient(Color::Yellow, Color::RGB(255, 90, 60))) | hcenter);
		rows.push_back(text(""));
		if (winner) {
			rows.push_back(hbox({
				Sprite(*winner),
				text(" " + winner->GetName()) | bold,
				text(" the " + std::string(winner->GetClassName())) | color(GameView::ClassColor(winner->GetClass())),
			}) | hcenter);
			rows.push_back(text("Last one standing after " + Plural(game.GetRound(), "round")) | dim | hcenter);
		} else {
			rows.push_back(text("Nobody survived the storm.") | bold | hcenter);
		}

		rows.push_back(text(""));
		for (const auto& p : game.GetPlayers()) {
			const bool won = p.get() == winner;
			Element status = won ? text("winner") | bold | color(LOOT)
				: p->IsAlive() ? text(std::to_string(p->GetHP()) + " HP")
				: text("eliminated") | dim;
			Element row = hbox({
				text(won ? "► " : "  ") | color(LOOT),
				Sprite(*p),
				text(" " + p->GetName()) | size(WIDTH, EQUAL, 10),
				text(p->GetClassName()) | dim | size(WIDTH, EQUAL, 10),
				filler(),
				status,
			});
			rows.push_back(won ? row : row | dim);
		}

		rows.push_back(text(""));
		rows.push_back(hbox({ GameView::KeyHint("R", "play again"), text(" "), GameView::KeyHint("Q", "quit") }) | hcenter);

		return Overlay(Padded(vbox(std::move(rows))) | size(WIDTH, EQUAL, 42) | borderStyled(DOUBLE, LOOT));
	}
}

namespace GameView {
	Color ClassColor(PlayerClass playerClass) {
		switch (playerClass) {
		case PlayerClass::WARRIOR:	return Color::RGB(240, 84, 84);
		case PlayerClass::ASSASSIN:	return Color::RGB(90, 200, 250);
		case PlayerClass::RANGER:	return Color::RGB(130, 220, 100);
		}
		return Color::White;
	}

	Element KeyHint(const std::string& key, const std::string& label) {
		return hbox({ KeyChip(key), text(" " + label + " ") | dim });
	}

	Element Render(const Game& game, MapScale scale) {
		const Size needed = RequiredTerminalSize(game, scale);
		const MapContext ctx(game, scale);

		Element side = vbox({
			RenderPlayers(game),
			RenderTurnPanel(game),
			RenderLog(game) | flex,
		}) | size(WIDTH, EQUAL, SIDE_PANEL_WIDTH);

		// El centro es flex para que un registro largo no empuje el pie fuera de la pantalla
		Element screen = vbox({
			RenderHeader(game, needed.columns),
			hbox({ RenderMap(ctx), side }) | flex,
			RenderFooter(game, needed.columns),
		}) | size(WIDTH, EQUAL, needed.columns) | size(HEIGHT, EQUAL, needed.rows);

		if (game.GetPhase() == GamePhase::GAME_OVER)
			screen = dbox({ screen, RenderVictory(game) });

		return screen | center;
	}

	Size RequiredTerminalSize(const Game& game, MapScale scale) {
		const Map& map = game.GetMap();
		const int columnsPerTile = scale == MapScale::WIDE ? 2 : 1;
		// Mapa con borde + panel lateral; alto del mapa con borde + cabecera y pie
		return { map.GetWidth() * columnsPerTile + 2 + SIDE_PANEL_WIDTH, map.GetHeight() + 2 + 2 };
	}

	Element RenderHelp() {
		auto row = [](Element key, const std::string& label) {
			// filler ocupa el hueco: si la tecla se estirase, su fondo cubriría toda la columna
			return hbox({ hbox({ std::move(key), filler() }) | size(WIDTH, EQUAL, 12), text(label) });
		};
		auto chip = [](const std::string& key) { return KeyChip(key); };
		auto tile = [](const Tile& t) { return RenderTileElement(t) | size(WIDTH, EQUAL, 2); };

		Element controls = vbox({
			text("Controls") | bold,
			row(hbox({ chip("WASD") }), "move (or arrows)"),
			row(chip("F"), "attack"),
			row(hbox({ chip("Z"), text(" "), chip("X") }), "abilities"),
			row(chip("1-" + std::to_string(GameConfig::INVENTORY_SLOTS)), "use an item"),
			row(chip("Q"), "pass the turn"),
			row(chip("Esc"), "cancel targeting"),
			row(hbox({ chip("H"), text(" "), chip("?") }), "this help"),
			row(chip("Ctrl+C"), "quit"),
		});

		Tile active{ "A ", Color::Black, ClassColor(PlayerClass::WARRIOR), true };
		Tile enemy{ "B ", ClassColor(PlayerClass::ASSASSIN), Color::Default, true };
		Tile target{ "B1", Color::Black, Color::Yellow, true };

		auto legendRow = [&](Element t, const std::string& label) {
			return hbox({ t, text("  " + label) });
		};
		Element legend = vbox({
			text("Map") | bold,
			legendRow(tile(active), "your character"),
			legendRow(tile(enemy), "another player"),
			legendRow(tile(target), "target number 1"),
			legendRow(tile(WallTile(false, true)), "wall"),
			legendRow(tile(LootTile(Color::Default, true)), "loot: walk over it"),
			legendRow(tile(FloorTile(RANGE_BG, true)), "within your range"),
			legendRow(tile(FloorTile(RING_BG, true)), "storm covers it soon"),
			legendRow(tile(FloorTile(STORM_BG, true)), "storm"),
		});

		namespace S = GameConfig::Storm;
		std::string rules = "Be the last one standing. Walk over loot to pick up weapons, armor and items. "
			"From round " + std::to_string(S::START_ROUND) + " the storm closes in one tile per side every "
			+ std::to_string(S::ROUNDS_PER_SHRINK) + " rounds. Starting a turn in the storm costs "
			+ std::to_string(S::DAMAGE) + " HP, and armor does not help.";

		return Overlay(Padded(vbox({
			hbox({ controls, text("    "), legend }),
			text(""),
			paragraph(rules) | dim,
			text(""),
			text("Press any key to close") | dim | hcenter,
		})) | size(WIDTH, EQUAL, 66) | borderRounded);
	}
}
