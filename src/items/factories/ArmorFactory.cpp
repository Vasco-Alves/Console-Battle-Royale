#include "items/factories/ArmorFactory.hpp"

std::unique_ptr<Armor> ArmorFactory::CreateArmor(ArmorType type) {
	switch (type) {
	case ArmorType::LEATHER:	return std::make_unique<Armor>("Leather Armor", 2);
	case ArmorType::CHAINMAIL:	return std::make_unique<Armor>("Chainmail Armor", 4);
	case ArmorType::PLATE:		return std::make_unique<Armor>("Plate Armor", 6);
	}
	return nullptr;
}
