#pragma once

#include <ftxui/dom/elements.hpp>

class Game;

// Dibujo de la partida con FTXUI. Solo lee el estado del juego.
namespace GameView {
	struct Size {
		int columns;
		int rows;
	};

	// Pantalla completa: cabecera, mapa, paneles laterales y barra de ayuda
	ftxui::Element Render(const Game& game);

	// Tamaño de terminal necesario para ver el mapa entero
	Size RequiredTerminalSize(const Game& game);
}
