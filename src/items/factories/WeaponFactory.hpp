#pragma once

#include <memory>

#include "core/GameTypes.hpp"
#include "items/Weapon.hpp"

class WeaponFactory {
public:
	static std::unique_ptr<Weapon> CreateWeapon(WeaponType type);
};
