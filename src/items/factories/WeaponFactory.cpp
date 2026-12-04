#include "items/factories/WeaponFactory.hpp"

std::unique_ptr<Weapon> WeaponFactory::CreateWeapon(WeaponType type) {
	switch (type) {
	// Espadas: ataque
	case WeaponType::WOODSWORD:		return std::make_unique<Weapon>("Wood Sword", 3, 0);
	case WeaponType::IRONSWORD:		return std::make_unique<Weapon>("Iron Sword", 6, 0);
	case WeaponType::STEELSWORD:	return std::make_unique<Weapon>("Steel Sword", 9, 0);

	// Arcos: ataque y alcance
	case WeaponType::OLDBOW:		return std::make_unique<Weapon>("Old Bow", 3, 2);
	case WeaponType::RECURVEBOW:	return std::make_unique<Weapon>("Recurve Bow", 7, 3);
	case WeaponType::GREATBOW:		return std::make_unique<Weapon>("Great Bow", 10, 4);
	}
	return nullptr;
}
