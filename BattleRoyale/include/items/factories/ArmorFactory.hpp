#pragma once

#include <random>

#include "../../core/GameTypes.hpp"
#include "../Armor.hpp"

class ArmorFactory {
public:
	static std::unique_ptr<Armor> CreateArmor(ArmorType type) {
		switch (type) {
		case ArmorType::LEATHER:	return std::make_unique<Armor>("Leather Armor", 2);
		case ArmorType::CHAINMAIL:	return std::make_unique<Armor>("Chainmail Armor", 4);
		case ArmorType::PLATE:		return std::make_unique<Armor>("Plate Armor", 6);
		default:					return nullptr;
		}
	}
};