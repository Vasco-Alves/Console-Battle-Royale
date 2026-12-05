#include "ui/TerminalUI.hpp"

#include <array>
#include <cctype>
#include <cstddef>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/linear_gradient.hpp>
#include <ftxui/screen/terminal.hpp>

#include "core/Game.hpp"
#include "core/GameConfig.hpp"
#include "ui/GameView.hpp"

using namespace ftxui;

namespace {
	const std::vector<PlayerClass> CLASS_OPTIONS = { PlayerClass::WARRIOR, PlayerClass::ASSASSIN, PlayerClass::RANGER };

	// Tecla pulsada en mayúscula, o '\0' si no es un carácter simple
	char KeyOf(const Event& event) {
		if (!event.is_character() || event.character().size() != 1)
			return '\0';
		return static_cast<char>(std::toupper(static_cast<unsigned char>(event.character()[0])));
	}

	// Teclas de la partida -> acción del jugador actual
	std::optional<PlayerAction> ActionForEvent(const Event& event) {
		if (event == Event::ArrowUp)	return PlayerAction::Move(0, -1);
		if (event == Event::ArrowDown)	return PlayerAction::Move(0, 1);
		if (event == Event::ArrowLeft)	return PlayerAction::Move(-1, 0);
		if (event == Event::ArrowRight)	return PlayerAction::Move(1, 0);

		const char key = KeyOf(event);
		switch (key) {
		case 'W':	return PlayerAction::Move(0, -1);
		case 'S':	return PlayerAction::Move(0, 1);
		case 'A':	return PlayerAction::Move(-1, 0);
		case 'D':	return PlayerAction::Move(1, 0);
		case 'Q':	return PlayerAction::Skip();
		case 'F':	return PlayerAction::Attack();
		case 'Z':	return PlayerAction::UseAbility(0);
		case 'X':	return PlayerAction::UseAbility(1);
		default:	break;
		}

		if (key >= '1' && key < '1' + GameConfig::INVENTORY_SLOTS)
			return PlayerAction::UseItem(key - '1');

		return std::nullopt;
	}

	// Índice 0-8 de la tecla 1-9 pulsada, o -1
	int TargetIndexForEvent(const Event& event) {
		const char key = KeyOf(event);
		return (key >= '1' && key <= '9') ? key - '1' : -1;
	}

	bool IsHelpKey(const Event& event) {
		const char key = KeyOf(event);
		return key == 'H' || key == '?';
	}

	// Cualquier tecla, sin contar el ratón ni los eventos internos de FTXUI
	bool IsKeyPress(const Event& event) {
		static const Event SPECIAL_KEYS[] = {
			Event::Escape, Event::Return, Event::Tab, Event::Backspace,
			Event::ArrowUp, Event::ArrowDown, Event::ArrowLeft, Event::ArrowRight,
		};
		if (event.is_character())
			return true;
		for (const Event& key : SPECIAL_KEYS)
			if (event == key)
				return true;
		return false;
	}

	// Una columna libre a cada lado dentro de un recuadro
	Element Padded(Element content) {
		return hbox({ text(" "), std::move(content) | flex, text(" ") });
	}

	Element Gradient(Element e) {
		return e | color(LinearGradient(Color::Yellow, Color::RGB(255, 90, 60)));
	}

	// Como ftxui::Toggle, pero sin fusionar los separadores con el borde del recuadro.
	// Con colors, cada opción se resalta con su color al estar elegida.
	Component OptionToggle(const std::vector<std::string>* entries, int* selected, std::vector<Color> colors = {}) {
		MenuOption option = MenuOption::Toggle();
		option.elements_infix = [] { return text("│") | dim; };
		option.entries_option.transform = [colors](const EntryState& state) {
			Element e = text(" " + state.label + " ");
			if (state.active) {
				e = e | bold;
				if (state.index >= 0 && state.index < static_cast<int>(colors.size()))
					e = e | color(colors[static_cast<std::size_t>(state.index)]);
			}
			if (state.focused)
				e = e | inverted;
			if (!state.focused && !state.active)
				e = e | dim;
			return e;
		};
		return Menu(entries, selected, option);
	}

	Element ClassStatsRow(PlayerClass playerClass, int hp, int atk, int def, int range, const char* abilities) {
		return hbox({
			text(ToString(playerClass)) | bold | color(GameView::ClassColor(playerClass)) | size(WIDTH, EQUAL, 10),
			text("HP " + std::to_string(hp)) | size(WIDTH, EQUAL, 8),
			text("ATK " + std::to_string(atk)) | size(WIDTH, EQUAL, 7),
			text("DEF " + std::to_string(def)) | size(WIDTH, EQUAL, 7),
			text("RNG " + std::to_string(range)) | size(WIDTH, EQUAL, 7),
			text(abilities) | dim,
		});
	}

	Element RenderClassInfo() {
		namespace C = GameConfig;
		return window(text(" Classes ") | bold, Padded(vbox({
			ClassStatsRow(PlayerClass::WARRIOR, C::Warrior::MAX_HP, C::Warrior::BASE_ATK, C::Warrior::BASE_DEF,
				C::Warrior::BASE_RANGE, "Heavy Strike, Battle Cry"),
			ClassStatsRow(PlayerClass::ASSASSIN, C::Assassin::MAX_HP, C::Assassin::BASE_ATK, C::Assassin::BASE_DEF,
				C::Assassin::BASE_RANGE, "Viper Strike (poison), Armor Piercer"),
			ClassStatsRow(PlayerClass::RANGER, C::Ranger::MAX_HP, C::Ranger::BASE_ATK, C::Ranger::BASE_DEF,
				C::Ranger::BASE_RANGE, "Double Shot, Headshot (+3 range)"),
		})), LIGHT);
	}

	Element RenderTerminalTooSmall(const GameView::Size& wide, const GameView::Size& compact, const Dimensions& current) {
		auto sizeText = [](int columns, int rows) { return std::to_string(columns) + "x" + std::to_string(rows); };
		return vbox({
			text("Terminal too small") | bold | color(Color::Yellow) | hcenter,
			text(""),
			text("This map needs " + sizeText(wide.columns, wide.rows) + ", or " + sizeText(compact.columns, compact.rows)
				+ " with the compact map.") | hcenter,
			text("The terminal is " + sizeText(current.dimx, current.dimy) + ".") | hcenter,
			text(""),
			text("Enlarge the window or reduce the font size.") | dim | hcenter,
		}) | center;
	}
}

int TerminalUI::Run() {
	auto app = App::Fullscreen();

	// --- Pantalla de configuración ---

	std::vector<std::string> playerCountLabels;
	for (int n = GameConfig::MIN_PLAYERS; n <= GameConfig::MAX_PLAYERS; ++n)
		playerCountLabels.push_back(std::to_string(n));

	std::vector<std::string> classLabels;
	std::vector<Color> classColors;
	for (PlayerClass c : CLASS_OPTIONS) {
		classLabels.push_back(ToString(c));
		classColors.push_back(GameView::ClassColor(c));
	}

	int playerCountIndex = 0;
	std::array<int, GameConfig::MAX_PLAYERS> classIndex{};
	auto numPlayers = [&playerCountIndex] { return GameConfig::MIN_PLAYERS + playerCountIndex; };

	std::unique_ptr<Game> game;
	int activeScreen = 0;	// 0 = configuración, 1 = partida
	bool showHelp = false;

	auto startGame = [&] {
		std::vector<PlayerClass> classes;
		for (int i = 0; i < numPlayers(); ++i)
			classes.push_back(CLASS_OPTIONS[static_cast<std::size_t>(classIndex[static_cast<std::size_t>(i)])]);

		game = std::make_unique<Game>(classes, std::random_device{}());
		showHelp = false;
		activeScreen = 1;
	};

	auto countToggle = OptionToggle(&playerCountLabels, &playerCountIndex);
	auto startButton = Button("  Start  ", startGame, ButtonOption::Simple());

	Components setupRows = { countToggle };
	Components classToggles;
	for (int i = 0; i < GameConfig::MAX_PLAYERS; ++i) {
		auto toggle = Maybe(OptionToggle(&classLabels, &classIndex[static_cast<std::size_t>(i)], classColors),
			[&numPlayers, i] { return i < numPlayers(); });
		classToggles.push_back(toggle);
		setupRows.push_back(toggle);
	}
	setupRows.push_back(startButton);

	auto setupScreen = Renderer(Container::Vertical(setupRows), [&] {
		Elements rows = { hbox({ text("Players") | size(WIDTH, EQUAL, 13), countToggle->Render() }), text("") };
		for (int i = 0; i < numPlayers(); ++i) {
			PlayerClass cls = CLASS_OPTIONS[static_cast<std::size_t>(classIndex[static_cast<std::size_t>(i)])];
			rows.push_back(hbox({
				text(std::string(1, static_cast<char>('A' + i))) | bold | color(GameView::ClassColor(cls)),
				text(" Player " + std::to_string(i + 1)) | size(WIDTH, EQUAL, 12),
				classToggles[static_cast<std::size_t>(i)]->Render(),
			}));
		}
		rows.push_back(text(""));
		rows.push_back(startButton->Render() | hcenter);

		return vbox({
			Gradient(text("C O N S O L E   B A T T L E   R O Y A L E") | bold) | hcenter,
			text("Loot, fight and outlast the storm. Last one standing wins.") | dim | hcenter,
			text(""),
			window(text(" New match ") | bold, Padded(vbox(std::move(rows)))) | size(WIDTH, GREATER_THAN, 50) | hcenter,
			text(""),
			RenderClassInfo() | hcenter,
			text(""),
			hbox({
				GameView::KeyHint("↑↓", "row"), GameView::KeyHint("←→", "change"),
				GameView::KeyHint("Enter", "start"), GameView::KeyHint("Ctrl+C", "quit"),
			}) | hcenter,
		}) | center;
	});

	// --- Pantalla de partida ---

	auto gameScreen = Renderer([&] {
		if (!game)
			return emptyElement();

		// Mapa ancho si cabe; si no, una columna por casilla
		const Dimensions current = Terminal::Size();
		auto fits = [&current](const GameView::Size& s) { return current.dimx >= s.columns && current.dimy >= s.rows; };
		const GameView::Size wide = GameView::RequiredTerminalSize(*game, GameView::MapScale::WIDE);
		const GameView::Size compact = GameView::RequiredTerminalSize(*game, GameView::MapScale::COMPACT);

		Element view;
		if (fits(wide))
			view = GameView::Render(*game, GameView::MapScale::WIDE);
		else if (fits(compact))
			view = GameView::Render(*game, GameView::MapScale::COMPACT);
		else
			return RenderTerminalTooSmall(wide, compact, current);

		return showHelp ? dbox({ view, GameView::RenderHelp() }) : view;
	});

	auto handleGameEvent = [&](const Event& event) {
		if (!game)
			return false;

		// La ayuda se cierra con cualquier tecla
		if (showHelp) {
			if (IsKeyPress(event))
				showHelp = false;
			return true;
		}

		if (game->GetPhase() != GamePhase::GAME_OVER && IsHelpKey(event)) {
			showHelp = true;
			return true;
		}

		switch (game->GetPhase()) {
		case GamePhase::CHOOSE_ACTION:
			if (auto action = ActionForEvent(event)) {
				game->Perform(*action);
				return true;
			}
			return false;

		case GamePhase::CHOOSE_TARGET: {
			if (event == Event::Escape) {
				game->CancelTargeting();
				return true;
			}
			int index = TargetIndexForEvent(event);
			if (index >= 0)
				game->ChooseTarget(index);
			return true;
		}

		case GamePhase::GAME_OVER:
			if (KeyOf(event) == 'R') {
				game.reset();
				activeScreen = 0;
			} else if (KeyOf(event) == 'Q' || event == Event::Escape) {
				app.Exit();
			}
			return true;
		}
		return false;
	};

	auto root = CatchEvent(Container::Tab({ setupScreen, gameScreen }, &activeScreen), [&](const Event& event) {
		if (activeScreen == 0) {
			// Enter desde cualquier fila empieza la partida
			if (event == Event::Return) {
				startGame();
				return true;
			}
			return false;
		}
		return handleGameEvent(event);
	});

	app.Loop(root);
	return 0;
}
