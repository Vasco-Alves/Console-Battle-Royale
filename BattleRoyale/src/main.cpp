#include "../include/systems/ConsoleRenderer.hpp"
#include "../include/systems/InputHandler.hpp"
#include "../include/core/Game.hpp"

int main() {
	// ConsoleRenderer renderer;
	InputHandler input;

	// renderer.ShowWelcomeScreen();
	int numPlayers = input.AskPlayerCount();

	int w = 25;
	int h = 20;

	if (numPlayers > 2) {
		w = 35;
		h = 25;
	}
	if (numPlayers >= 4) {
		w = 45;
		h = 35;
	}

	Game game(w, h, numPlayers);

	while (game.IsRunning()) {
		game.Update();
		game.Draw();
	}

	return 0;
}