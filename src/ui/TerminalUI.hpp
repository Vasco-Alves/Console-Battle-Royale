#pragma once

// Interfaz de terminal con FTXUI: pantalla de configuración y partida (hot-seat)
class TerminalUI {
public:
	// Bloquea hasta que el jugador sale; devuelve el código de salida del programa
	int Run();
};
