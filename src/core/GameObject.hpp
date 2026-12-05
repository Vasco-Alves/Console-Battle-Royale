#pragma once

#include "core/GameTypes.hpp"

// Base de todo lo que ocupa una casilla: las casillas del mapa y los personajes
class GameObject {
public:
	GameObject() = default;

	GameObject(char sprite, const Position& pos) : m_sprite(sprite), m_position(pos) {}

	char GetSprite() const {
		return m_sprite;
	}

	void SetSprite(char sprite) {
		m_sprite = sprite;
	}

	Position GetPosition() const {
		return m_position;
	}

	void SetPosition(const Position& pos) {
		m_position = pos;
	}

protected:
	char m_sprite = ' ';
	Position m_position{};
};
