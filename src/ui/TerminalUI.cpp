#include "ui/TerminalUI.hpp"

#include <array>
#include <cctype>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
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

	// Como ftxui::Toggle, pero sin fusionar los separadores con el borde del recuadro
	Component OptionToggle(const std::vector<std::string>* entries, int* selected) {
		MenuOption option = MenuOption::Toggle();
		option.elements_infix = [] { return text("│") | dim; };
		return Menu(entries, selected, option);
	}

	Element ClassStatsRow(const char* name, int hp, int atk, int def, int range, const char* notes) {
		return hbox({
			text(name) | bold | size(WIDTH, EQUAL, 10),
			text("HP " + std::to_string(hp)) | size(WIDTH, EQUAL, 8),
			text("ATK " + std::to_string(atk)) | size(WIDTH, EQUAL, 8),
			text("DEF " + std::to_string(def)) | size(WIDTH, EQUAL, 7),
			text("RNG " + std::to_string(range)) | size(WIDTH, EQUAL, 7),
			text(notes) | dim,
		});
	}

	Element RenderClassInfo() {
		namespace C = GameConfig;
		return vbox({
			ClassStatsRow("Warrior", C::Warrior::MAX_HP, C::Warrior::BASE_ATK, C::Warrior::BASE_DEF, C::Warrior::BASE_RANGE,
				"Heavy Strike, Battle Cry"),
			ClassStatsRow("Assassin", C::Assassin::MAX_HP, C::Assassin::BASE_ATK, C::Assassin::BASE_DEF, C::Assassin::BASE_RANGE,
				"Viper Strike (poison), Armor Piercer"),
			ClassStatsRow("Ranger", C::Ranger::MAX_HP, C::Ranger::BASE_ATK, C::Ranger::BASE_DEF, C::Ranger::BASE_RANGE,
				"Double Shot, Headshot (+3 range)"),
		}) | borderLight;
	}

	Element RenderTerminalTooSmall(const GameView::Size& needed, const Dimensions& current) {
		return vbox({
			text("Terminal too small") | bold | color(Color::Yellow) | hcenter,
			text("This map needs at least " + std::to_string(needed.columns) + "x" + std::to_string(needed.rows)
				+ ", the terminal is " + std::to_string(current.dimx) + "x" + std::to_string(current.dimy) + ".") | hcenter,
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
	for (PlayerClass c : CLASS_OPTIONS)
		classLabels.push_back(ToString(c));

	int playerCountIndex = 0;
	std::array<int, GameConfig::MAX_PLAYERS> classIndex{};
	auto numPlayers = [&playerCountIndex] { return GameConfig::MIN_PLAYERS + playerCountIndex; };

	std::unique_ptr<Game> game;
	int activeScreen = 0;	// 0 = configuración, 1 = partida

	auto startGame = [&] {
		std::vector<PlayerClass> classes;
		for (int i = 0; i < numPlayers(); ++i)
			classes.push_back(CLASS_OPTIONS[classIndex[i]]);

		game = std::make_unique<Game>(classes, std::random_device{}());
		activeScreen = 1;
	};

	auto countToggle = OptionToggle(&playerCountLabels, &playerCountIndex);
	auto startButton = Button("Start", startGame);

	Components setupRows = { countToggle };
	Components classToggles;
	for (int i = 0; i < GameConfig::MAX_PLAYERS; ++i) {
		auto toggle = Maybe(OptionToggle(&classLabels, &classIndex[i]), [&numPlayers, i] { return i < numPlayers(); });
		classToggles.push_back(toggle);
		setupRows.push_back(toggle);
	}
	setupRows.push_back(startButton);

	auto setupScreen = Renderer(Container::Vertical(setupRows), [&] {
		Elements rows = { hbox({ text("Players   "), countToggle->Render() }) };
		for (int i = 0; i < numPlayers(); ++i)
			rows.push_back(hbox({ text("Player " + std::to_string(i + 1) + "  "), classToggles[i]->Render() }));
		rows.push_back(separator());
		rows.push_back(startButton->Render() | hcenter);

		return vbox({
			text("CONSOLE BATTLE ROYALE") | bold | color(Color::Yellow) | hcenter,
			text(""),
			vbox(std::move(rows)) | borderRounded | hcenter,
			text(""),
			RenderClassInfo() | hcenter,
			text(""),
			text("Up/Down select row   Left/Right change   Enter start   Ctrl+C quit") | dim | hcenter,
		}) | center;
	});

	// --- Pantalla de partida ---

	auto gameScreen = Renderer([&] {
		if (!game)
			return emptyElement();

		GameView::Size needed = GameView::RequiredTerminalSize(*game);
		Dimensions current = Terminal::Size();
		if (current.dimx < needed.columns || current.dimy < needed.rows)
			return RenderTerminalTooSmall(needed, current);

		return GameView::Render(*game);
	});

	auto handleGameEvent = [&](const Event& event) {
		if (!game)
			return false;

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
