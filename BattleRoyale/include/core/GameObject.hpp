#pragma once

#include "GameTypes.hpp"

class GameObject {
public:
	GameObject() = default;

	GameObject(char sprite, const Position& pos) : m_sprite(sprite), m_position(pos) {}

	~GameObject() = default;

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
	Position m_position{ 0, 0 };
};
