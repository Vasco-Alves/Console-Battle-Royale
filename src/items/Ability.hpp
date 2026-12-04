#pragma once

#include <string>

class Character;

class Ability {
public:
	Ability(std::string name, int cooldown);
	virtual ~Ability() = default;

	void UpdateCooldown();

	// Ejecuta la habilidad si no está en enfriamiento y devuelve el mensaje resultante
	std::string TryUse(Character& user, Character* target);

	const std::string& GetName() const {
		return m_name;
	}

	int GetCooldown() const {
		return m_currentCooldown;
	}

	bool IsReady() const {
		return m_currentCooldown <= 0;
	}

	virtual int GetRangeBonus() const {
		return 0;
	}

	virtual bool RequiresTarget() const {
		return true;
	}

protected:
	virtual std::string Execute(Character& user, Character* target) = 0;

private:
	std::string m_name;
	int m_maxCooldown;
	int m_currentCooldown = 0;
};
