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
inline std::pair<LayoutBP, LayoutBP>& GuiFloatBoxBP(int width, int height, int sizeX, int sizeY, const char* text, std::pair<LayoutBP, LayoutBP>& lbp, bool& clicked);

struct BaseBlueprint
{
	int inputIdx = -1;
	int outputIdx = -1;
	std::pair<LayoutBP, LayoutBP> componentPressedAndComponentHovered;
	// If we clicked any part of the button
	bool isHeld = false;
	int id = -1;
	Vector2 position;
	Vector2 size = { 150, 50 };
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
		eb.name = "Emitter: " + std::to_string(idx);

		eb.position = Vector2(screenWidth, screenHeight);

		int baseOffset = 0;

		for (int i = 0; i < blueprints.size(); i++)
		{
			// magic number just means add an extra gap between them on the y-axis
			baseOffset = (10 + blueprints[i].size.y) * (i + 1) * 2;

			if (isEstateOccupied(eb))
			{
				eb.position = Vector2(screenWidth, screenHeight + baseOffset);
			}
		}

		eb.id = blueprints.size();
		blueprints.push_back(eb);
	}

	void AddNewProperty(int idx)
	{
		PropertyBlueprint pb;
		pb.name = "Property: " + std::to_string(idx);

		int baseOffset = 0;

		pb.position = Vector2(screenWidth, screenHeight);

		for (int i = 0; i < blueprints.size(); i++)
		{
			// magic number just means add an extra gap between them on the y-axis
			baseOffset = (10 + blueprints[i].size.y) * (i + 1) * 2;

			if (isEstateOccupied(pb))
			{
				pb.position = Vector2(screenWidth, screenHeight + baseOffset);
			}
		}

		pb.id = blueprints.size();
		blueprints.push_back(pb);
	}

	bool isEstateOccupied(BaseBlueprint bp)
	{
		for (size_t i = 0; i < blueprints.size(); i++)
		{
			auto currBP = blueprints[i];

			if (currBP.id == bp.id)
				continue;

			if (Vector2Length(currBP.position - bp.position) <= 50)
			{
				return true;
			}
		}
		return false;
	}

	int GetCurrentHoveringBlueprintIdx(int mouseX, int mouseY)
	{
		for (int i = 0; i < blueprints.size(); i++)
		{
			const auto& currBP = blueprints[i];

			if (mouseX >= currBP.position.x - currBP.size.x && mouseX <= currBP.position.x + currBP.size.x &&
				mouseY >= currBP.position.y - currBP.size.y && mouseY <= currBP.position.y + currBP.size.y)
			{
				return i;
			}
		}
		return -1;
	}

	void DisplayAllBlueprints()
	{
		for (auto& item : blueprints)
		{
			bool clicked = false;

			item.componentPressedAndComponentHovered = GuiFloatBoxBP(
				int(item.position.x),
				int(item.position.y),
				item.size.x, item.size.y, item.name.c_str(), item.componentPressedAndComponentHovered, clicked);

			Vector2 scaledMouse = { GetMousePosition().x * 2.0f, GetMousePosition().y * 2.0f };

			int idx = GetCurrentHoveringBlueprintIdx(scaledMouse.x, scaledMouse.y);

			if (clicked && item.componentPressedAndComponentHovered.first == LayoutBP::Button)
			{
				item.isHeld = true;
				item.dragOffset.x = item.position.x - scaledMouse.x;
				item.dragOffset.y = item.position.y - scaledMouse.y;
			}
			else if (item.componentPressedAndComponentHovered.first == LayoutBP::Output)
			{
				DrawLine(item.position.x / 2 + item.size.x / 2, item.position.y / 2, scaledMouse.x / 2, scaledMouse.y / 2, WHITE);
			}
			if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
			{
				if (item.componentPressedAndComponentHovered.first == LayoutBP::Output
					|| item.componentPressedAndComponentHovered.second == LayoutBP::Input)
				{
					// bidirectional binding
					if (idx != -1 && idx != item.id)
					{
						item.outputIdx = idx;
						blueprints[idx].inputIdx = item.id;

						std::cout << "MATCH FOUND: " << item.id << " " << item.outputIdx << std::endl;
					}
				}

				item.componentPressedAndComponentHovered.first = LayoutBP::None;
				item.isHeld = false;
			}
			if (item.isHeld)
			{
				item.position.x = scaledMouse.x + item.dragOffset.x;
				item.position.y = scaledMouse.y + item.dragOffset.y;
			}

			if (item.outputIdx != -1)
			{
				const auto& target = blueprints[item.outputIdx];

				DrawLine(item.position.x / 2 + item.size.x / 2, item.position.y / 2,
					target.position.x / 2 - item.size.x / 2, target.position.y / 2, WHITE);
			}
		}

		//auto process = [&](auto& item)
		//	{
		//		using ItemType = std::decay_t<decltype(item)>;

		//		if constexpr (std::is_same_v<ItemType, BaseBlueprint>)
		//		{
		//			
		//		}
		//	};

		//std::ranges::for_each(blueprints, process);
	}
};