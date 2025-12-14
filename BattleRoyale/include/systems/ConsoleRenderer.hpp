#pragma once

#include <iostream>
#include <thread>
#include <string>
#include <algorithm>
#include <sstream>

#include "Color.hpp"
#include "../core/GameTypes.hpp"
#include "../map/Map.hpp"
#include "../entities/Character.hpp"

class ConsoleRenderer {
public:
	void ClearScreen() const {
#ifdef _WIN32
		system("cls");
#else	
		system("clear");
#endif
	}

	void DrawHeader(int round, const SafeZone& zone, int startShrinkRound) const {
		std::cout << Color::BOLD << "=== BATTLE ROYALE - Round " << round << " ===\n" << Color::RESET;

		if (round < startShrinkRound) {
			int left = startShrinkRound - round;
			std::cout << Color::CYAN << " [LOOT PHASE] Safe Zone shrinking in " << left << " rounds.\n" << Color::RESET;
		} else {
			std::cout << Color::BG_RED << Color::WHITE << " [DANGER] Danger Zone is ACTIVE! " << Color::RESET << "\n";
		}
		std::cout << "\n";
	}

	void DrawGame(int round, const SafeZone& zone, const Map& map, const std::vector<std::unique_ptr<Character>>& players) const {
		int w = map.GetWidth();
		int h = map.GetHeight();

		// 1. Crear buffer de salida
		std::ostringstream outStream;

		// Borde Superior
		outStream << "  +";
		for (int x = 0; x < w; ++x)
			outStream << "--";
		outStream << "+\n";

		for (int y = 0; y < h; ++y) {
			outStream << "  |"; // Borde Izquierdo
			for (int x = 0; x < w; ++x) {
				AppendTileToStream(outStream, x, y, map, players, zone);
				outStream << " ";
			}
			outStream << "|\n"; // Borde Derecho
		}

		// Borde Inferior
		outStream << "  +";
		for (int x = 0; x < w; ++x)
			outStream << "--";
		outStream << "+\n\n";

		// 2. Imprimir mapa entero de una vez
		std::cout << outStream.str();
	}

	// Lista de estado de todos los jugadores
	void DrawStatusList(const std::vector<std::unique_ptr<Character>>& players) const {
		std::cout << "--- Status ---\n";
		for (const auto& p : players) {
			if (!p)
				continue;

			std::string color = GetColorForClass(p->GetClassName());
			if (!p->IsAlive())
				color = Color::GREY;

			// Dibujar sprite y nombre
			std::cout << " [" << color << p->GetSprite() << Color::RESET << "] " << p->GetName() << ": ";

			if (p->IsAlive()) {
				DrawHealthBar(p->GetHP(), p->GetMaxHP(), 10);
				std::cout << " " << p->GetHP() << " HP";

				// Mostrar Ataque Total
				std::cout << " | " << Color::RED << "DMG: " << p->GetAttack() << Color::RESET;

			} else {
				std::cout << Color::RED << "DEAD" << Color::RESET;
			}
			std::cout << "\n";
		}
		std::cout << "----------------\n";
	}

	// Menú de turno del jugador
	void DrawTurnMenu(const Character& ch, const std::vector<Character*>& targets) const {
		std::cout << "\n" << std::string(40, '=') << "\n";
		std::cout << " TURN: " << GetColorForClass(ch.GetClassName()) << ch.GetName() << " (" << ch.GetClassName() << ")" << Color::RESET << "\n";
		std::cout << std::string(40, '=') << "\n";

		// Vida
		std::cout << " HEALTH: ";
		DrawHealthBar(ch.GetHP(), ch.GetMaxHP(), 20);
		std::cout << " (" << ch.GetHP() << "/" << ch.GetMaxHP() << ")\n";

		std::string wName = ch.GetWeapon() ? ch.GetWeapon()->GetName() : "Fists";
		int atk = ch.GetAttack();
		std::string aName = ch.GetArmor() ? ch.GetArmor()->GetName() : "Clothes";
		int def = ch.GetDefense();

		// Equipamiento
		std::cout << " EQUIPPED:\n";
		std::cout << "   " << Color::YELLOW << "[Weapon] " << wName << Color::RESET << " (Atk: " << atk << ")\n";
		std::cout << "   " << Color::BLUE << "[Armor ] " << aName << Color::RESET << " (Def: " << def << ")\n\n";

		// Inventario
		std::cout << " INVENTORY:\n";
		for (int i = 0; i < ch.GetInventorySize(); ++i) {
			if (i >= 4)
				break;

			std::string item = ch.GetInventoryItemName(i);
			std::string color = (item == "---") ? Color::GREY : Color::MAGENTA;
			std::cout << "   [" << (i + 1) << "] " << color << item << Color::RESET << "\n";
		}
		std::cout << "\n";

		// Habilidades
		std::cout << " ABILITIES:\n";
		for (int i = 0; i < ch.GetAbilitySize(); ++i) {
			std::string abName = ch.GetAbilityName(i);
			char key = (i == 0) ? 'Z' : (i == 1) ? 'X' : '?';
			std::string color = (abName.find("turns left") != std::string::npos) ? Color::GREY : Color::CYAN;
			std::cout << "   [" << key << "] " << color << abName << Color::RESET << "\n";
		}
		std::cout << "\n";

		// Enemigos en rango
		if (!targets.empty()) {
			std::cout << Color::RED << " ENEMIES IN RANGE: ";
			for (auto* t : targets)
				std::cout << t->GetSprite() << " ";
			std::cout << Color::RESET << "\n";
		}

		// Menu de acciones
		std::cout << " ACTIONS: [W,A,S,D] Move  [1-4] Item  [Z,X] Ability  [Q] Skip";
		if (!targets.empty())
			std::cout << "  " << Color::RED << "[F] Attack" << Color::RESET;
		std::cout << "\n> Choose action: ";
	}

	void DrawAttackMenu(const std::vector<Character*>& targets) const {
		std::cout << "\nSelect Target:\n";
		for (size_t i = 0; i < targets.size(); ++i)
			std::cout << " [" << (i + 1) << "] " << GetColorForClass(targets[i]->GetClassName()) << targets[i]->GetSprite() << "\n" << Color::RESET;
		std::cout << "> ";
	}

	void DrawWinner(const std::string& name) const {
		ClearScreen();

		std::cout << "\n\n" << std::string(40, '*') << "\n";
		std::cout << Color::YELLOW << Color::BOLD << "		VICTORY ROYALE		\n" << Color::RESET;
		std::cout << "Winner: " << name << "\n" << Color::RESET;
		std::cout << std::string(40, '*') << "\n\n";

		std::cout << "Press ENTER to exit...";
		std::cin.ignore();
		std::cin.get();
	}

	void ShowMessage(const std::string& msg) const {
		std::cout << Color::BOLD << Color::GREEN << "\n" << msg << "\n" << Color::RESET;
		std::this_thread::sleep_for(std::chrono::milliseconds(2000));
	}

private:
	void DrawHealthBar(int current, int max, int width) const {
		float percent = (float)current / max;
		int filled = (int)(width * percent);

		if (filled < 0)
			filled = 0;

		if (filled > width)
			filled = width;

		// Color dinámico: Verde -> Amarillo -> Rojo
		std::string color = Color::GREEN;
		if (percent < 0.5f) color = Color::YELLOW;
		if (percent < 0.25f) color = Color::RED;

		std::cout << color << "[";
		for (int i = 0; i < width; ++i) {
			if (i < filled) std::cout << "|";
			else std::cout << ".";
		}
		std::cout << "]" << Color::RESET;
	}

	std::string GetColorForClass(const std::string& className) const {
		switch (className[0]) {
		case 'W': return Color::RED;	// Warrior
		case 'A': return Color::CYAN;	// Assassin
		case 'R': return Color::GREEN;	// Ranger
		default:  return Color::WHITE;
		}
	}

	std::string GetGolorForTile(char tile) const {
		switch (tile) {
		case TileType::WALL:	return Color::WHITE;
		case TileType::LOOT:	return Color::YELLOW;
		case TileType::FLOOR:	return Color::GREY;
		default:				return Color::RESET;
		}
	}

	void AppendTileToStream(std::ostringstream& ss, int x, int y, const Map& map, const std::vector<std::unique_ptr<Character>>& players, const SafeZone& zone) const {
		bool insideZone = x >= zone.minX && x <= zone.maxX && y >= zone.minY && y <= zone.maxY;

		// 1. Check Players
		for (const auto& p : players) {
			if (!p || !p->IsAlive()) continue;
			if (p->GetPosition().x == x && p->GetPosition().y == y) {
				if (!insideZone) ss << Color::BG_RED;
				ss << GetColorForClass(p->GetClassName()) << p->GetSprite() << Color::RESET;
				if (!insideZone) ss << Color::RESET;
				return;
			}
		}

		// 2. Check Map
		const GameObject& cell = map.At(x, y);
		char sprite = cell.GetSprite();

		if (!insideZone) {
			if (sprite == TileType::FLOOR)
				ss << Color::RED << "~" << Color::RESET;
			else
				ss << Color::BG_RED << GetGolorForTile(sprite) << sprite << Color::RESET << Color::RESET;
			return;
		}

		ss << GetGolorForTile(sprite) << sprite << Color::RESET;
	}
};
