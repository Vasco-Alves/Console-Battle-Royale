#pragma once

#include <iostream>
#include <limits>

#include "../core/GameTypes.hpp"

class InputHandler {
public:
	int AskPlayerCount() {
		int numPlayers = 0;
		const int maxPlayers = 4;

		while (true) {
			std::cout << "Enter number of players (2-" << maxPlayers << "): ";
			std::cin >> numPlayers;

			if (!std::cin || numPlayers < 2 || numPlayers > maxPlayers) {
				ClearStream();
				std::cout << "Invalid input. Please enter a number between 2 and " << maxPlayers << ".\n";
			} else {
				return numPlayers;
			}
		}
	}

	PlayerClass AskPlayerClass(int idx) {
		int choice = 0;
		std::cout << "\n=== PLAYER " << idx << " ===\n";
		std::cout << "Choose class:\n 1. Warrior\n 2. Assassin\n 3. Ranger\n";

		while (choice < 1 || choice > 3) {
			std::cout << "> ";
			std::cin >> choice;
			if (!std::cin || choice < 1 || choice > 3) {
				ClearStream();
				std::cout << "Invalid choice. Try again.\n";
			}
		}

		switch (choice) {
		case 1:		return PlayerClass::WARRIOR;
		case 2:		return PlayerClass::ASSASSIN;
		case 3:		return PlayerClass::RANGER;
		default:	return PlayerClass::WARRIOR;
		}
	}

	PlayerAction ReadPlayerAction(bool canAttack) {
		char input;
		std::cin >> input;

		// Lee solamente un caracter y limpia el buffer
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

		PlayerAction action;

		// Movimiento
		if (toupper(input) == 'W') {
			action.type = ActionType::MOVE;
			action.dy = -1;
		} else if (toupper(input) == 'S') {
			action.type = ActionType::MOVE;
			action.dy = 1;
		} else if (toupper(input) == 'A') {
			action.type = ActionType::MOVE;
			action.dx = -1;
		} else if (toupper(input) == 'D') {
			action.type = ActionType::MOVE;
			action.dx = 1;
		}

		// Saltar turno
		else if (toupper(input) == 'Q')
			action.type = ActionType::NONE;

		// Ataque (Selección de objetivo posterior)
		else if (toupper(input) == 'F' && canAttack)
			action.type = ActionType::ATTACK;

		// Consumibles (1-4)
		else if (input >= '1' && input <= '4') {
			action.type = ActionType::CONSUMABLE;
			action.slotIdx = input - '1';
		}

		// Habilidades (Z,X)
		else if (toupper(input) == 'Z') {
			action.type = ActionType::ABILITY;
			action.slotIdx = 0;
		} else if (toupper(input) == 'X') {
			action.type = ActionType::ABILITY;
			action.slotIdx = 1;
		}

		// Entrada inválida
		else
			action.type = ActionType::NONE;

		return action;
	}

	int GetTargetSelection(int maxTargets) {
		int idx;
		std::cin >> idx;
		if (!std::cin || idx < 1 || idx > maxTargets) {
			ClearStream();
			return -1;
		}

		return idx - 1;
	}

private:
	void ClearStream() {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
	}
};