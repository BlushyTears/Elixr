#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <memory>

#include "raylib.h"
#include "raymath.h"
#include "resource_dir.h"

#include "ModelLoading.h"
#include "CameraController.h"
#include "ParticlePrimitives.h"

#define RLIGHTS_IMPLEMENTATION
#include "rlights.h"

#if defined(PLATFORM_DESKTOP)
#define GLSL_VERSION            330
#else
#define GLSL_VERSION            100
#endif

#include "ElixrUtil.h"
#include "ElixrUI.h"

CameraController camera;

inline void SetParticlePositions(int modelCount, float modelScale, const Model& model, std::vector<float>& vertexPositions);

enum State
{
	MenuState,
	SelectParticleState,
	BuildParticleState,
	BuildPropertyState,
	SceneManagerState,
};

struct Scene
{
	std::vector<ParticleEmitter> emitters;
	std::vector<std::unique_ptr<PropertyBase>> ownedProperties;

	std::string MapModel;
	std::vector<float> vertexPositions;
	Model floorPlane = { 0 };
	bool floorInitialized = false;

	float pitch = 0.0f;
	float yaw = 0.0f;
	float roll = 0.0f;

	void AttatchProperty(int emitterIdx, PropertyBase* pb)
	{
		if (emitterIdx < 0 || emitterIdx >= (int)emitters.size())
			return;

		for (auto& particle : emitters[emitterIdx].particles)
		{
			particle->AttatchProperty(pb);
		}
	}

	void ClearAllParticleProperties()
	{
		for (auto& emitter : emitters)
		{
			for (auto& particle : emitter.particles)
			{
				particle->properties.clear();
			}
		}
		ownedProperties.clear();
	}

	void CreateEmitter(ParticleEmitter& pe)
	{
		pe.MapModel = "RoundedGrid.glb";
		pe.model = LoadModel(pe.MapModel.c_str());
		pe.modelCount = pe.model.meshCount;
		pe.modelScale = 1.0f;

		vertexPositions.clear();
		SetParticlePositions(pe.modelCount, pe.modelScale, pe.model, vertexPositions);

		int spawnCount = (int)vertexPositions.size() / 3;
		pe.SpawnParticles(spawnCount, true, vertexPositions);

		for (int i = 0; i < (int)pe.particles.size(); i++)
		{
			pe.particles[i]->SetLifeTime(GetRandomFloatRange(0.25f, 1.47f));
			pe.particles[i]->SetColor(WHITE);
		}

		emitters.push_back(pe);
	}

	void DisplayScene(State& msms)
	{
		if (!floorInitialized)
		{
			floorPlane = LoadModelFromMesh(GenMeshPlane(20.0f, 20.0f, 1, 1));
			floorInitialized = true;
		}

		BeginDrawing();
		ClearBackground(BLACK);

		BeginMode3D(camera.cam);
		DrawModel(floorPlane, { 0, -1, 0 }, 1.0f, GRAY);
		DrawGrid(10, 10.0f);

		for (auto& emitter : emitters)
		{
			SetParticlePositions(emitter.modelCount, emitter.modelScale, emitter.model, vertexPositions);

			for (auto* p : emitter.particles)
			{
				int v = p->vertexIdx * 3;
				if (v + 2 < (int)vertexPositions.size())
				{
					Vector3 animPos = {
						vertexPositions[v],
						vertexPositions[v + 1],
						vertexPositions[v + 2]
					};
					p->startingPos = animPos;

					if (p->properties.empty())
					{
						p->position = animPos;
					}
				}
			}

			emitter.ManageParticles();
			emitter.RenderAllParticles();
		}

		EndMode3D();

		if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
		{
			HideCursor();
			UpdateCamera(&camera.cam, CAMERA_FREE);
		}
		else
		{
			ShowCursor();
		}

		if (GuiFloatBox(screenWidth / 4, screenHeight * 1.2 + 10, 150, 50, "<- Back"))
			msms = MenuState;

		if (GuiFloatBox(screenWidth * 1.25, screenHeight * 1.2 + 10, 150, 50, "Add new ->"))
			msms = BuildParticleState;


		EndDrawing();
	}
};

struct SceneManager
{
	std::vector<BlueprintBuilder> blueprintsList;
	std::vector<Scene> scenes;
	PropertyRegistry registryRef;

	SceneManager(PropertyRegistry& _registry)
	{
		registryRef = _registry;
	}

	int CreateNewScene(PropertyRegistry& _registry)
	{
		Scene scene;
		BlueprintBuilder bb;
		bb.registry = &_registry;

		scenes.push_back(std::move(scene));
		blueprintsList.push_back(std::move(bb));
		return (int)scenes.size() - 1;
	}

	void DisplaySelectedScene(int selectedSceneIdx, State& msms)
	{
		if (selectedSceneIdx >= 0 && selectedSceneIdx < (int)scenes.size())
			scenes[selectedSceneIdx].DisplayScene(msms);
	}

	// Walks up the blueprint graph to find which emitter index a property chain feeds into
	int FindRootEmitterIndex(const BlueprintBuilder& bb, const BaseBlueprint& bp)
	{
		int curr = bp.inputIdx;
		while (curr != -1)
		{
			if (bb.blueprints[curr].blueprintType == BlueprintType::Emitter)
			{
				int emitterOrder = 0;
				for (int i = 0; i < curr; i++)
				{
					if (bb.blueprints[i].blueprintType == BlueprintType::Emitter)
						emitterOrder++;
				}
				return emitterOrder;
			}
			curr = bb.blueprints[curr].inputIdx;
		}
		return -1;
	}

	void UpdateScene(int sceneIdx)
	{
		if (sceneIdx < 0 || sceneIdx >= (int)scenes.size()) 
			return;

		auto& bb = blueprintsList[sceneIdx];
		auto& scene = scenes[sceneIdx];

		scene.ClearAllParticleProperties();

		for (auto& blueprint : bb.blueprints)
		{
			if (blueprint.blueprintType == BlueprintType::Emitter && blueprint.wasJustAdded)
			{
				ParticleEmitter pe;
				scene.CreateEmitter(pe);
				blueprint.wasJustAdded = false;
			}
		}

		for (auto& blueprint : bb.blueprints)
		{
			if (blueprint.blueprintType == BlueprintType::Property && bb.DoesPredecessorHaveEmitter(blueprint))
			{
				int emitterIdx = FindRootEmitterIndex(bb, blueprint);
				if (emitterIdx != -1)
				{
					auto prop = registryRef.Create(blueprint.name);
					if (prop)
					{
						PropertyBase* rawPtr = prop.get();
						scene.ownedProperties.push_back(std::move(prop));
						scene.AttatchProperty(emitterIdx, rawPtr);
					}
				}
			}
		}
		bb.isDirty = false;
	}
};
