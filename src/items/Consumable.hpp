#pragma once

#include <string>
#include <utility>

class Character;

class Consumable {
public:
	explicit Consumable(std::string name) : m_name(std::move(name)) {}

	virtual ~Consumable() = default;

	const std::string& GetName() const {
		return m_name;
	}

	virtual void Use(Character& target) = 0;

	// Si devuelve true, se usa en el momento de recogerlo en lugar de guardarse
	virtual bool UseOnPickup(const Character& /*picker*/) const {
		return false;
	}

private:
	std::string m_name;
};
