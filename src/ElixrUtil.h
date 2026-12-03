#pragma once

#include <iostream>

#include "raylib.h"
#include "raymath.h"
#include "resource_dir.h"

#include "ModelLoading.h"
#include "CameraController.h"
#include "ParticlePrimitives.h"
#include "ElixrUI.h"
#include "SceneStates.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

unsigned int animIndex = 0;
unsigned int animCurrentFrame = 0;

enum LayoutBP;

inline LayoutBP GuiFloatBoxBP(int width, int height, int sizeX, int sizeY, const char* text, LayoutBP lbp, bool& clicked)
{
	bool isInputPinHeld = false;
	bool isoutputPinHeld = false;

	Rectangle boundsDraw = Rectangle((width - sizeX) / 2.0f, (height - sizeY) / 2.0f, (float)sizeX, (float)sizeY);
	Rectangle boundsCollision = Rectangle((width - sizeX + 10) / 2.0f, (height - sizeY) / 2.0f, (float)sizeX - 10, (float)sizeY);

	Rectangle inputBounds = Rectangle((width - sizeX - 32) / 2.0f, (height - sizeY / 1.8f), (float)sizeX, (float)sizeY);
	Rectangle outputBounds = Rectangle((width + sizeX - 32) / 2.0f, (height - sizeY / 1.8f), (float)sizeX, (float)sizeY);

	GuiState btnState = STATE_NORMAL;
	GuiState inputPinState = STATE_NORMAL;
	GuiState outputPinState = STATE_NORMAL;

	if (lbp == LayoutBP::Button)
		btnState = STATE_PRESSED;

	if (lbp == LayoutBP::Input)
		inputPinState = STATE_PRESSED;

	if (lbp == LayoutBP::Output)
		outputPinState = STATE_PRESSED;

	if (btnState != STATE_DISABLED)
	{
		Vector2 mousePoint = GetMousePosition();

		if (CheckCollisionPointRec(mousePoint, boundsCollision))
		{
			if (lbp != LayoutBP::None)
				btnState = STATE_FOCUSED;

			if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
			{
				lbp = LayoutBP::Button;
				clicked = true;
			}
		}
	}

	Color inputColor = Color(150, 150, 150, 255);

	if (inputPinState != STATE_DISABLED)
	{
		Vector2 mousePoint = GetMousePosition();

		if (CheckCollisionPointCircle(mousePoint, { inputBounds.x + 15, inputBounds.y / 2 + 15 }, 15))
		{
			if (lbp != LayoutBP::None)
				inputPinState = STATE_FOCUSED;

			inputColor = Color(50, 50, 50, 255);

			if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))
			{
				lbp = LayoutBP::Input;
				clicked = true;
				inputColor = Color(50, 50, 255, 255);
			}
		}
	}

	Color outputColor = Color(150, 150, 150, 255);

	if (outputPinState != STATE_DISABLED)
	{
		Vector2 mousePoint = GetMousePosition();

		if (CheckCollisionPointCircle(mousePoint, { outputBounds.x + 15, outputBounds.y / 2 + 15 }, 15))
		{
			if (lbp != LayoutBP::None)
				outputPinState = STATE_FOCUSED;

			outputColor = Color(50, 50, 50, 255);

			if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))
			{
				lbp = LayoutBP::Output;
				clicked = true;
				outputColor = Color(50, 255, 50, 255);
			}
		}
	}

	Color baseColor = BLANK;
	Color textColor = Color(225, 225, 225, 255);

	GuiDrawRectangle(boundsDraw, GuiGetStyle(VALUEBOX, BORDER_WIDTH),
		Fade(GetColor(GuiGetStyle(VALUEBOX, BORDER + (btnState * 3))), guiAlpha), baseColor);

	GuiDrawIcon(212, inputBounds.x, inputBounds.y / 2.0f, 2, inputColor);
	GuiDrawIcon(212, outputBounds.x, outputBounds.y / 2.0f, 2, outputColor);

	//if (GuiDrawIcon(output, "#80")) { /* ACTION */ }

	if (text != NULL)
	{
		GuiDrawText(text, boundsCollision, TEXT_ALIGN_CENTER, textColor);
	}

	return lbp;
}

inline bool GuiFloatBox(int width, int height, int sizeX, int sizeY, const char* text)
{
	bool isPressed = false;

	Rectangle bounds = Rectangle((width - sizeX) / 2.0f, (height - sizeY) / 2.0f, (float)sizeX, (float)sizeY);
	GuiState state = STATE_NORMAL;

	if (state != STATE_DISABLED)
	{
		Vector2 mousePoint = GetMousePosition();

		if (CheckCollisionPointRec(mousePoint, bounds))
		{
			state = STATE_FOCUSED;
			if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
			{
				isPressed = true;
			}
		}
	}

	Color baseColor = BLANK;
	Color textColor = Color(225, 225, 225, 255);

	GuiDrawRectangle(bounds, GuiGetStyle(VALUEBOX, BORDER_WIDTH),
		Fade(GetColor(GuiGetStyle(VALUEBOX, BORDER + (state * 3))), guiAlpha), baseColor);

	if (text != NULL)
	{
		GuiDrawText(text, bounds, TEXT_ALIGN_CENTER, textColor);
	}

	return isPressed;
}

inline void PlayIdleAnimation(Model& model, ModelAnimation* anims, int animCount)
{
	if (anims == nullptr || animCount <= 0 || animIndex >= (unsigned int)animCount)
		return;

	animCurrentFrame++;
	if (animCurrentFrame >= anims[animIndex].keyframeCount)
	{
		animCurrentFrame = 0;
	}
	UpdateModelAnimation(model, anims[animIndex], animCurrentFrame);
}

inline static void DrawModelSkeleton(ModelSkeleton skeleton, ModelAnimPose pose, float scale, Color color)
{
	// Loop to (boneCount - 1) because the last one is a special "no bone" bone,
	// needed to workaround buggy models without a -1, a cube is always drawn at the origin
	for (unsigned int i = 0; i < skeleton.boneCount - 1; i++)
	{
		DrawCube(pose[i].translation, scale * 0.05f, scale * 0.05f, scale * 0.05f, color);

		if (skeleton.bones[i].parent >= 0)
		{
			DrawLine3D(pose[i].translation, pose[skeleton.bones[i].parent].translation, color);
		}
	}
}

inline Vector3 GetScaledVertex(const float* verts, int index, float scale)
{
	Vector3 v = {
		verts[index * 3 + 0],
		verts[index * 3 + 1],
		verts[index * 3 + 2]
	};
	return Vector3Scale(v, scale);
}

inline void AddEdgePoints(Vector3 start, Vector3 end, int steps, std::vector<float>& outPositions)
{
	for (int i = 0; i < steps; i++)
	{
		float t = (float)i / (float)steps;
		Vector3 point = Vector3Lerp(start, end, t);

		outPositions.push_back(point.x);
		outPositions.push_back(point.y);
		outPositions.push_back(point.z);
	}
}

inline void UpdateEdgePoints(Vector3 start, Vector3 end, int steps, std::vector<float>& outPositions, int& idx)
{
	for (int i = 0; i < steps; i++)
	{
		float t = (float)i / (float)steps;
		Vector3 point = Vector3Lerp(start, end, t);

		outPositions[idx++] = point.x;
		outPositions[idx++] = point.y;
		outPositions[idx++] = point.z;
	}
}

inline void SetParticlePositions(int modelCount, float modelScale, 
	const Model& model, std::vector<float>& vertexPositions)
{
	bool firstTime = vertexPositions.empty();
	const int steps = 4;
	int idx = 0;

	for (int m = 0; m < modelCount; m++)
	{
		const Mesh& mesh = model.meshes[m];
		const float* verts = mesh.animVertices ? mesh.animVertices : mesh.vertices;
		int triCount = mesh.indices ? mesh.triangleCount : (mesh.vertexCount / 3);

		for (int t = 0; t < triCount; t++)
		{
			int i0 = mesh.indices ? mesh.indices[t * 3 + 0] : (t * 3 + 0);
			int i1 = mesh.indices ? mesh.indices[t * 3 + 1] : (t * 3 + 1);
			int i2 = mesh.indices ? mesh.indices[t * 3 + 2] : (t * 3 + 2);

			Vector3 a = GetScaledVertex(verts, i0, modelScale);
			Vector3 b = GetScaledVertex(verts, i1, modelScale);
			Vector3 c = GetScaledVertex(verts, i2, modelScale);

			if (firstTime)
			{
				AddEdgePoints(a, b, steps, vertexPositions);
				AddEdgePoints(b, c, steps, vertexPositions);
				AddEdgePoints(c, a, steps, vertexPositions);
				AddEdgePoints(a, b, steps, vertexPositions);
				AddEdgePoints(b, c, steps, vertexPositions);
				AddEdgePoints(c, a, steps, vertexPositions);
				AddEdgePoints(a, b, steps, vertexPositions);
				AddEdgePoints(b, c, steps, vertexPositions);
				AddEdgePoints(c, a, steps, vertexPositions);
			}
			else
			{
				UpdateEdgePoints(a, b, steps, vertexPositions, idx);
				UpdateEdgePoints(b, c, steps, vertexPositions, idx);
				UpdateEdgePoints(c, a, steps, vertexPositions, idx);
			}
		}
	}
}

struct MenuManager
{
	Vector2 mousePosition;
	Vector2 windowPosition;
	Vector2 panOffset = mousePosition;
	bool dragWindow;
	bool exitWindow;

	BlueprintBuilder bb;

	void SetupMainScene()
	{
		mousePosition = { 0 };
		windowPosition = { 500, 200 };
		panOffset = mousePosition;
		dragWindow = false;
		exitWindow = false;
	}

	void MenuScene(State& msms)
	{
		BeginDrawing();
		ClearBackground(BLACK);
		ShowCursor();

		windowPosition.x += (mousePosition.x - panOffset.x);
		windowPosition.y += (mousePosition.y - panOffset.y);

		bool createNew = GuiFloatBox(screenWidth / 4, screenHeight / 4 + 20, 150, 50, "Create new");
		if (createNew)
			msms = State::BuildParticleState;

		bool openExisting = GuiFloatBox(screenWidth / 4, screenHeight / 4 + 150, 150, 50, "Open existing");
		if (openExisting)
			msms = State::SelectParticleState;

		bool exit = GuiFloatBox(screenWidth / 4, screenHeight / 4 + 280, 150, 50, "Exit");
		if (exit)
			CloseWindow();

		EndDrawing();
	}

	void ScenePicker(State& msms)
	{
		BeginDrawing();
		ClearBackground(BLACK);
		ShowCursor();

		windowPosition.x += (mousePosition.x - panOffset.x);
		windowPosition.y += (mousePosition.y - panOffset.y);

		// temp
		bool pressedAny = false;
		for (int i = 1; i <= 3; i++)
		{
			for (int j = 1; j <= 3; j++)
			{
				std::string text = "Scene: " + std::to_string(i * j);
				pressedAny = GuiFloatBox(screenWidth / 4 + (i * 220), screenHeight / 4 + (j * 120), 100, 50, text.c_str());
				if (pressedAny)
					if (i * j % 2 == 0)
						msms = State::DisplayParticleState;
					else
						msms = State::DisplayParticleState2;
			}
		}

		EndDrawing();
	}

	void EmitterPicker(State& msms)
	{
		BeginDrawing();
		ClearBackground(BLACK);
		ShowCursor();

		windowPosition.x += (mousePosition.x - panOffset.x);
		windowPosition.y += (mousePosition.y - panOffset.y);

		// temp
		bool pressedAny = false;
		for (int i = 1; i <= 3; i++)
		{
			for (int j = 1; j <= 3; j++)
			{
				std::string text = "Emitter: " + std::to_string(i * j);
				pressedAny = GuiFloatBox(screenWidth / 4 + (i * 220), screenHeight / 4 + (j * 120), 100, 50, text.c_str());
				if (pressedAny)
				{
					bb.AddNewEmitter(i * j);
					msms = State::BuildParticleState;
				}
			}
		}

		EndDrawing();
	}

	void ParticlePicker(State& msms)
	{
		BeginDrawing();
		ClearBackground(BLACK);
		ShowCursor();

		windowPosition.x += (mousePosition.x - panOffset.x);
		windowPosition.y += (mousePosition.y - panOffset.y);

		// temp
		bool pressedAny = false;
		for (int i = 1; i <= 3; i++)
		{
			for (int j = 1; j <= 3; j++)
			{
				std::string text = "Property: " + std::to_string(i * j);
				pressedAny = GuiFloatBox(screenWidth / 4 + (i * 220), screenHeight / 4 + (j * 120), 100, 50, text.c_str());
				if (pressedAny)
				{
					bb.AddNewProperty(i * j);
					msms = State::BuildParticleState;
				}
			}
		}

		EndDrawing();
	}

	void ParticleBuilder(State& msms)
	{
		BeginDrawing();
		ClearBackground(BLACK);
		ShowCursor();

		windowPosition.x += (mousePosition.x - panOffset.x);
		windowPosition.y += (mousePosition.y - panOffset.y);

		bool createNewEmitter = GuiFloatBox(screenWidth / 4, screenHeight / 4 + 20, 150, 50, "Create new emitter");
		if (createNewEmitter)
		{
			msms = BuildEmitterState;
		}

		bool createNewProperty = GuiFloatBox(screenWidth / 4, screenHeight / 4 + 150, 150, 50, "Add property");
		if (createNewProperty)
		{
			msms = BuildPropertyState;
		}

		bb.DisplayAllBlueprints();

		bool back = GuiFloatBox(screenWidth / 4, screenHeight / 4 + 280, 150, 50, "Menu");
		if (back)
			msms = State::MenuState;

		bool exit = GuiFloatBox(screenWidth / 4, screenHeight / 4 + 410, 150, 50, "Exit");
		if (exit)
			CloseWindow();

		EndDrawing();
	}
};