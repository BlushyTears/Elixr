#pragma once

#include <iostream>
#include <string>
#include <algorithm>

#include "raylib.h"
#include "raymath.h"
#include "resource_dir.h"

#include "ElixrUtil.h"

#include "raygui.h"

#include <ranges>

int screenWidth = 1600;
int screenHeight = 1200;

enum LayoutBP
{
	None,
	Button,
	Input,
	Output,
};

inline bool GuiFloatBox(int width, int height, int sizeX, int sizeY, const char* text);
inline LayoutBP GuiFloatBoxBP(int width, int height, int sizeX, int sizeY, const char* text, LayoutBP lbp, bool& clicked);

struct BaseBlueprint
{
	BaseBlueprint* intput = nullptr;
	BaseBlueprint* output = nullptr;
	LayoutBP partPressed;
	// If we clicked any part of the button
	bool isHeld = false;
	Vector2 position;
	// is mouse/joycon holding this, and if so we wanna be able to drag it
	Vector2 dragOffset;
	ParticleEmitter* emitterReference = nullptr;
	std::string name = "Base";
};

struct EmitterBlueprint : BaseBlueprint
{
	EmitterBlueprint()
	{
		this->name = "Emitter";
	}
};

struct PropertyBlueprint : BaseBlueprint
{
	PropertyBlueprint()
	{
		this->name = "Property";
	}
};

struct BlueprintBuilder
{
	std::vector<BaseBlueprint> blueprints;

	void AddNewEmitter(int idx)
	{
		EmitterBlueprint eb;
		eb.position = Vector2(screenWidth, screenHeight);
		eb.name = "Emitter: " + std::to_string(idx);
		blueprints.push_back(eb);
	}

	void AddNewProperty(int idx)
	{
		PropertyBlueprint pb;
		pb.name = "Property: " + std::to_string(idx);
		pb.position = Vector2(screenWidth, screenHeight);
		blueprints.push_back(pb);
	}

	void DisplayAllBlueprints()
	{
		auto process = [&](auto& item)
			{
				using ItemType = std::decay_t<decltype(item)>;

				if constexpr (std::is_same_v<ItemType, BaseBlueprint>)
				{
					bool clicked = false;
					int sizeX = 150;
					int sizeY = 50;

					item.partPressed = GuiFloatBoxBP(
						static_cast<int>(item.position.x),
						static_cast<int>(item.position.y),
						sizeX, sizeY, item.name.c_str(), item.partPressed, clicked);

					Vector2 scaledMouse = { GetMousePosition().x * 2.0f, GetMousePosition().y * 2.0f };

					if (clicked && item.partPressed == LayoutBP::Button)
					{
						item.isHeld = true;
						item.dragOffset.x = item.position.x - scaledMouse.x;
						item.dragOffset.y = item.position.y - scaledMouse.y;
					}
					else if (item.partPressed == LayoutBP::Output)
					{
						DrawLine(item.position.x / 2 + sizeX / 2, item.position.y / 2, scaledMouse.x / 2, scaledMouse.y / 2, WHITE);
					}

					if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
					{
						item.partPressed = LayoutBP::None;
						item.isHeld = false;
					}
					if (item.isHeld)
					{
						item.position.x = scaledMouse.x + item.dragOffset.x;
						item.position.y = scaledMouse.y + item.dragOffset.y;
					}
				}
			};

		std::ranges::for_each(blueprints, process);
	}
};