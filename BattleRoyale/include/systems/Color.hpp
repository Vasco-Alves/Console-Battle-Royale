#pragma once

#include <string>

namespace Color {
	// Códigos ANSI estándar
	const std::string RESET = "\033[0m";
	const std::string RED = "\033[31m";
	const std::string GREEN = "\033[32m";
	const std::string YELLOW = "\033[33m";
	const std::string BLUE = "\033[34m";
	const std::string MAGENTA = "\033[35m";
	const std::string CYAN = "\033[36m";
	const std::string WHITE = "\033[37m";
	const std::string GREY = "\033[90m";

	// Fondos
	const std::string BG_RED = "\033[41m";

	// Formatos
	const std::string BOLD = "\033[1m";
}