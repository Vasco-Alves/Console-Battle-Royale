#pragma once

#include <string>

#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>

#include "core/GameTypes.hpp"

class Game;

// Dibujo de la partida con FTXUI. Solo lee el estado de Game.
namespace GameView {
	// Columnas de terminal por casilla del mapa
	enum class MapScale {
		WIDE,		// 2 columnas: casillas casi cuadradas
		COMPACT		// 1 columna: para terminales estrechas
	};

	struct Size {
		int columns;
		int rows;
	};

	ftxui::Element Render(const Game& game, MapScale scale = MapScale::WIDE);

	// Tamaño mínimo de terminal para dibujar la partida con esa escala
	Size RequiredTerminalSize(const Game& game, MapScale scale = MapScale::WIDE);

	// Ventana de ayuda (controles, leyenda y reglas) para superponer a la partida
	ftxui::Element RenderHelp();

	// --- Piezas compartidas con el resto de la interfaz ---

	ftxui::Color ClassColor(PlayerClass playerClass);

	// Tecla resaltada seguida de su descripción, p. ej. [F] attack
	ftxui::Element KeyHint(const std::string& key, const std::string& label);
}
