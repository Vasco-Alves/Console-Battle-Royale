#pragma once

#include <memory>

#include "core/GameTypes.hpp"
#include "items/Armor.hpp"

class ArmorFactory {
public:
	static std::unique_ptr<Armor> CreateArmor(ArmorType type);
};
