#pragma once

#include <iostream>
#include <string>
#include <algorithm>

#include "raylib.h"
#include "raymath.h"
#include "resource_dir.h"

#include "ElixrUtil.h"

#include <ranges>

int screenWidth = 1600;
int screenHeight = 1200;

inline bool GuiFloatBox(int width, int height, int sizeX, int sizeY, const char* text);
inline bool GuiFloatBoxBP(int width, int height, int sizeX, int sizeY, const char* text, bool isHeld = false);

struct EmitterBlueprint
{
	Vector2 position;
	// is mouse/joycon holding this, and if so we wanna be able to drag it
	bool isHeld = false;
	Vector2 dragOffset;
	ParticleEmitter* emitterReference = nullptr;
	std::string name = "Emitter";
};

struct PropertyBlueprint
{
	Vector2 position;
	// is mouse/joycon holding this, and if so we wanna be able to drag it
	bool isHeld = false;
	Vector2 dragOffset;
	ParticleEmitter* emitterReference = nullptr;
	std::string name = "Property";
};

struct BlueprintBuilder
{
	std::vector<EmitterBlueprint> emitters;
	std::vector<PropertyBlueprint> properties;

	void AddNewEmitter(int idx)
	{
		EmitterBlueprint eb;
		eb.position = Vector2(screenWidth, screenHeight);
		eb.name = "Emitter: " + std::to_string(idx);
		emitters.push_back(eb);
	}

	void AddNewProperty(int idx)
	{
		PropertyBlueprint pb;
		pb.name = "Property: " + std::to_string(idx);
		pb.position = Vector2(screenWidth, screenHeight);
		properties.push_back(pb);
	}

	void DisplayAllBlueprints()
	{
		auto process = [&](auto& item)
			{
				using ItemType = std::decay_t<decltype(item)>;

				if constexpr (std::is_same_v<ItemType, EmitterBlueprint> ||
					std::is_same_v<ItemType, PropertyBlueprint>)
				{
					bool clicked = GuiFloatBoxBP(
						static_cast<int>(item.position.x),
						static_cast<int>(item.position.y),
						150, 50, item.name.c_str(), item.isHeld
					);

					Vector2 scaledMouse = { GetMousePosition().x * 2.0f, GetMousePosition().y * 2.0f };

					if (clicked)
					{
						item.isHeld = true;
						item.dragOffset.x = item.position.x - scaledMouse.x;
						item.dragOffset.y = item.position.y - scaledMouse.y;
					}

					if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
					{
						item.isHeld = false;
					}

					if (item.isHeld)
					{
						item.position.x = scaledMouse.x + item.dragOffset.x;
						item.position.y = scaledMouse.y + item.dragOffset.y;
					}
				}
			};

		std::ranges::for_each(emitters, process);
		std::ranges::for_each(properties, process);
	}
};