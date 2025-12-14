#include <memory>

#include "../../core/GameTypes.hpp"
#include "../Weapon.hpp"

class WeaponFactory {
public:
	static std::unique_ptr<Weapon> CreateWeapon(WeaponType type) {
		switch (type) {
			// Espadas
		case WeaponType::WOODSWORD:  return std::make_unique<Weapon>("Wood Sword", 3, 0);
		case WeaponType::IRONSWORD:  return std::make_unique<Weapon>("Iron Sword", 6, 0);
		case WeaponType::STEELSWORD: return std::make_unique<Weapon>("Steel Sword", 9, 0);

			// Arcos
		case WeaponType::OLDBOW:		return std::make_unique<Weapon>("Old Bow", 3, 2);
		case WeaponType::RECURVEBOW:	return std::make_unique<Weapon>("Recurve Bow", 7, 3);
		case WeaponType::GREATBOW:		return std::make_unique<Weapon>("Great Bow", 10, 4);

		default:						return nullptr;
		}
	}
};