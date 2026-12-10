#pragma once

#include <iostream>
#include <string>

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
#else   // PLATFORM_ANDROID, PLATFORM_WEB
#define GLSL_VERSION            100
#endif

#include "ElixrUtil.h"
#include "ElixrUI.h"

CameraController camera;

inline void SetParticlePositions(int modelCount, float modelScale, const Model& model, std::vector<float>& vertexPositions);
inline void PlayIdleAnimation(Model& model, ModelAnimation* anims, int animCount);

enum State
{
	MenuState,
	SelectParticleState,
	BuildParticleState,
	DisplayParticleState,
	DisplayParticleState2,
	BuildPropertyState,
	SceneManagerState, // this will be the main driver for making new particles
};

struct SampleScene
{
	Model model;
	std::string MapModel;
	std::vector<float> vertexPositions;
	int modelCount;
	float modelScale;

	float pitch = 0.0f;
	float yaw = 0.0f;
	float roll = 0.0f;
	int ParticlesToSpawn;

	int animCount;

	SingleForceProperty upforceProperty;

	WaveProperty waveProperty;
	RandomColorChangeProperty ccp;
	RandomColorChangeProperty baseColorRandom;
	ColorStaticProperty csp;
	FadeoutColorProperty fcp;
	FlockbehaviorProperty fbp;
	VortexProperty vp;
	PointAttractorProperty pap;

	ParticleEmitter pe;

	Shader shader;
	Light lights[3];
	Model plane;

	ModelAnimation* anims = nullptr;

	void DisplaySampleScene(State& msms)
	{
		ClearBackground(BLACK);

		PlayIdleAnimation(model, anims, animCount);

		SetParticlePositions(modelCount, modelScale, model, vertexPositions);

		SetTargetFPS(28);

		int gamepad = 0;

		for (auto* p : pe.particles)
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

		//for (int i = 0; i < 4; i++) {
		//	if (IsGamepadAvailable(i)) {
		//		for (int button = 0; button < 32; button++) {
		//			if (IsGamepadButtonPressed(i, button)) {
		//				printf("Slot %d (%s) -> Button: %d\n", i, GetGamepadName(i), button);
		//				fflush(stdout);
		//			}
		//		}

		//		for (int axis = 0; axis < 4; axis++) {
		//			float val = GetGamepadAxisMovement(i, axis);
		//			if (val > 0.3f || val < -0.3f) {
		//				printf("Slot %d -> Stick Axis %d: %.2f\n", i, axis, val);
		//				fflush(stdout);
		//			}
		//		}
		//	}
		//}

		if (IsKeyPressed(KEY_B)) { lights[0].enabled = !lights[0].enabled; }
		if (IsKeyPressed(KEY_R)) { lights[1].enabled = !lights[1].enabled; }
		if (IsKeyPressed(KEY_Y)) { lights[2].enabled = !lights[2].enabled; }

		// Update light values (actually, only enable/disable them)
		for (int i = 0; i < 3; i++)
			UpdateLightValues(shader, lights[i]);

		// needed for specular lighting
		float cameraPos[3] = { camera.cam.position.x, camera.cam.position.y, camera.cam.position.z };
		SetShaderValue(shader, shader.locs[SHADER_LOC_VECTOR_VIEW], cameraPos, SHADER_UNIFORM_VEC3);

		BeginDrawing();
		BeginMode3D(camera.cam);

		// Exists for debugging purposes
		//DrawModelSkeleton(model.skeleton, model.currentPose, 1.0f, GREEN);

		// draw debug lights
		//for (int i = 0; i < 2; i++)
		//{
		//	if (lights[i].enabled) DrawSphereEx(lights[i].position, 0.2f, 8, 8, lights[i].color);
		//	else DrawSphereWires(lights[i].position, 0.8f, 8, 8, ColorAlpha(lights[i].color, 0.3f));
		//}

		//DrawModel(model, { 0, 0, 0 }, 1.55f, BLACK);
		DrawModel(plane, { 0, -1, 0 }, 1.0f, GRAY);

		pe.ManageParticles();
		pe.RenderAllParticles();

		DrawGrid(10, 10.0f);
		EndMode3D();

		if (IsMouseButtonDown(MouseButton::MOUSE_BUTTON_RIGHT))
		{
			HideCursor();
			UpdateCamera(&camera.cam, CAMERA_FREE);
		}
		else
			ShowCursor();

		bool back = GuiFloatBox(screenWidth / 5.5, screenHeight * 1.2 + 10, 150, 50, "<- Back");
		if (back)
			msms = MenuState;

		bool createNew = GuiFloatBox(screenWidth * 1.30, screenHeight * 1.2 + 10, 150, 50, "Add new ->");
		if (createNew)
			msms = BuildParticleState;

		Vector3 angle = { DEG2RAD * pitch, DEG2RAD * yaw, DEG2RAD * roll };

		EndDrawing();
	}

	void DisplaySampleScene2(State& msms)
	{
		ClearBackground(BLACK);

		int gamepad = 0;

		SetTargetFPS(60);

		if (IsKeyPressed(KEY_B)) { lights[0].enabled = !lights[0].enabled; }
		if (IsKeyPressed(KEY_R)) { lights[1].enabled = !lights[1].enabled; }
		if (IsKeyPressed(KEY_Y)) { lights[2].enabled = !lights[2].enabled; }

		// Update light values (actually, only enable/disable them)
		for (int i = 0; i < 3; i++)
			UpdateLightValues(shader, lights[i]);

		// needed for specular lighting
		float cameraPos[3] = { camera.cam.position.x, camera.cam.position.y, camera.cam.position.z };
		SetShaderValue(shader, shader.locs[SHADER_LOC_VECTOR_VIEW], cameraPos, SHADER_UNIFORM_VEC3);

		BeginDrawing();
		BeginMode3D(camera.cam);

		// Exists for debugging purposes
		//DrawModelSkeleton(model.skeleton, model.currentPose, 1.0f, GREEN);

		// draw debug lights
		//for (int i = 0; i < 2; i++)
		//{
		//	if (lights[i].enabled) DrawSphereEx(lights[i].position, 0.2f, 8, 8, lights[i].color);
		//	else DrawSphereWires(lights[i].position, 0.8f, 8, 8, ColorAlpha(lights[i].color, 0.3f));
		//}

		//DrawModel(model, { 0, 0, 0 }, 1.55f, BLACK);
		DrawModel(plane, { 0, -1, 0 }, 1.0f, GRAY);

		pe.ManageParticles();
		pe.RenderAllParticles();

		DrawGrid(10, 10.0f);
		EndMode3D();

		if (IsMouseButtonDown(MouseButton::MOUSE_BUTTON_RIGHT))
		{
			HideCursor();
			UpdateCamera(&camera.cam, CAMERA_FREE);
		}
		else
			ShowCursor();

		bool back = GuiFloatBox(screenWidth / 5.5, screenHeight * 1.2 + 10, 150, 50, "<- Back");
		if (back)
			msms = MenuState;

		bool createNew = GuiFloatBox(screenWidth * 1.30, screenHeight * 1.2 + 10, 150, 50, "Add new ->");
		if (createNew)
			msms = BuildParticleState;

		Vector3 angle = { DEG2RAD * pitch, DEG2RAD * yaw, DEG2RAD * roll };

		EndDrawing();
	}
};

inline void SetupData(SampleScene& ss)
{
	ss.MapModel = "robot.glb";
	ss.model = LoadModel(ss.MapModel.c_str());

	ss.modelCount = ss.model.meshCount;
	ss.modelScale = 1.5f;

	SetParticlePositions(ss.modelCount, ss.modelScale, ss.model, ss.vertexPositions);

	ss.ParticlesToSpawn = ss.vertexPositions.size() / 9;
	ss.pe.SpawnParticles(ss.ParticlesToSpawn, true, ss.vertexPositions);

	ss.ccp.minColor.x = 200;
	ss.ccp.minColor.y = 0;
	ss.ccp.minColor.z = 0;

	ss.ccp.maxColor.x = 255;
	ss.ccp.maxColor.y = 50;
	ss.ccp.maxColor.z = 50;

	ss.baseColorRandom.minColor.x = 0;
	ss.baseColorRandom.minColor.y = 0;
	ss.baseColorRandom.minColor.z = 0;

	ss.baseColorRandom.maxColor.x = 255;
	ss.baseColorRandom.maxColor.y = 60;
	ss.baseColorRandom.maxColor.z = 80;

	for (int i = 0; i < ss.ParticlesToSpawn; i++)
	{
		ss.pe.particles[i]->SetLifeTime(GetRandomFloatRange(0.35, 0.47));
		ss.pe.particles[i]->AttatchProperty(&ss.baseColorRandom);

		if (i % 15 == 0)
		{
			ss.pe.particles[i]->scale = ss.modelScale * 10;
			ss.pe.particles[i]->SetLifeTime(GetRandomFloatRange(0.6, 1.2));
			ss.pe.particles[i]->AttatchProperty(&ss.ccp);
			ss.pe.particles[i]->AttatchProperty(&ss.fcp);
		}
		if (i % 4 == 0)
		{
			ss.pe.particles[i]->AttatchProperty(&ss.upforceProperty);
			ss.pe.particles[i]->AttatchProperty(&ss.vp);
		}
		if (i % 64 == 0)
		{
			ss.pe.particles[i]->AttatchProperty(&ss.csp);
			ss.pe.particles[i]->AttatchProperty(&ss.fcp);
		}
	}

	ss.shader = LoadShader("../lighting.vs", "../lighting.fs");
	ss.shader.locs[SHADER_LOC_VECTOR_VIEW] = GetShaderLocation(ss.shader, "viewPos");
	int ambientLoc = GetShaderLocation(ss.shader, "ambient");

	ss.lights[0] = CreateLight(LIGHT_POINT, Vector3{ -8, 1, -8 }, Vector3Zero(), BLUE, ss.shader);
	ss.lights[1] = CreateLight(LIGHT_POINT, Vector3{ 3, 1, 6 }, Vector3Zero(), RED, ss.shader);
	ss.lights[2] = CreateLight(LIGHT_POINT, Vector3{ 8, 1, -8 }, Vector3Zero(), YELLOW, ss.shader);

	ss.plane = LoadModelFromMesh(GenMeshPlane(20.0f, 20.0f, 1, 1));
	ss.plane.materials[0].shader = ss.shader;

	for (int i = 0; i < ss.model.materialCount; i++)
	{
		ss.model.materials[i].shader = ss.shader;
	}

	ss.animCount = 0;
	ss.anims = LoadModelAnimations(ss.MapModel.c_str(), &ss.animCount);
}

inline void SetupData2(SampleScene& ss)
{
	ss.MapModel = "RoundedGrid.glb";
	ss.model = LoadModel(ss.MapModel.c_str());

	ss.modelCount = ss.model.meshCount;
	ss.modelScale = 1.5f;

	SetParticlePositions(ss.modelCount, ss.modelScale, ss.model, ss.vertexPositions);

	ss.ParticlesToSpawn = ss.vertexPositions.size() / 3;
	ss.pe.SpawnParticles(ss.ParticlesToSpawn, true, ss.vertexPositions);

	ss.baseColorRandom.maxColor.x = 255;
	ss.baseColorRandom.maxColor.y = 60;
	ss.baseColorRandom.maxColor.z = 80;

	for (int i = 0; i < ss.ParticlesToSpawn; i++)
	{
		ss.pe.particles[i]->SetLifeTime(GetRandomFloatRange(3.35, 5.47));
		ss.pe.particles[i]->AttatchProperty(&ss.baseColorRandom);

		ss.pe.particles[i]->scale = ss.modelScale * 10;
		ss.pe.particles[i]->AttatchProperty(&ss.ccp);
		ss.pe.particles[i]->AttatchProperty(&ss.upforceProperty);
		ss.pe.particles[i]->AttatchProperty(&ss.vp);
		ss.pe.particles[i]->AttatchProperty(&ss.pap);
	}

	ss.shader = LoadShader("../lighting.vs", "../lighting.fs");
	ss.shader.locs[SHADER_LOC_VECTOR_VIEW] = GetShaderLocation(ss.shader, "viewPos");
	int ambientLoc = GetShaderLocation(ss.shader, "ambient");

	ss.lights[0] = CreateLight(LIGHT_POINT, Vector3{ -8, 1, -8 }, Vector3Zero(), BLUE, ss.shader);
	ss.lights[1] = CreateLight(LIGHT_POINT, Vector3{ 3, 1, 6 }, Vector3Zero(), RED, ss.shader);
	ss.lights[2] = CreateLight(LIGHT_POINT, Vector3{ 8, 1, -8 }, Vector3Zero(), YELLOW, ss.shader);

	ss.plane = LoadModelFromMesh(GenMeshPlane(20.0f, 20.0f, 1, 1));
	ss.plane.materials[0].shader = ss.shader;

	for (int i = 0; i < ss.model.materialCount; i++)
	{
		ss.model.materials[i].shader = ss.shader;
	}
}

struct Scene
{
	std::vector<ParticleEmitter> emitters;

	std::string MapModel;
	std::vector<float> vertexPositions;

	float pitch = 0.0f;
	float yaw = 0.0f;
	float roll = 0.0f;

	void AttatchProperty(int emitterIdx, PropertyBase& pb)
	{
		for (auto& particle : emitters[emitterIdx].particles)
		{
			// For now we hard code all particles to get the same property,
			// but in the future i'd be nice to have more control like with sample scene
			particle->AttatchProperty(&pb);
		}
	}

	void CreateEmitter(ParticleEmitter& pe)
	{
		// hard coded for now
		for (int i = 0; i < pe.particles.size(); i++)
		{
			pe.particles[i]->SetLifeTime(GetRandomFloatRange(0.35, 0.47));
		}

		pe.MapModel = "RoundedGrid.glb";
		pe.model = LoadModel(pe.MapModel.c_str());

		pe.modelCount = pe.model.meshCount;

		// example usage
		//SingleForceProperty sfp;
		//AttatchProperty(emitterIdx, sfp);

		emitters.push_back(pe);
	}

	void DisplayScene(State& msms)
	{
		for (auto& emitter : emitters)
		{
			for (auto& particle : emitter.particles)
			{
				ClearBackground(BLACK);
				
				SetParticlePositions(emitter.modelCount, emitter.modelScale, emitter.model, vertexPositions);
				SetTargetFPS(28);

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

				BeginDrawing();
				BeginMode3D(camera.cam);

				emitter.plane = LoadModelFromMesh(GenMeshPlane(20.0f, 20.0f, 1, 1));

				DrawModel(emitter.plane, { 0, -1, 0 }, 1.0f, GRAY);

				emitter.ManageParticles();
				emitter.RenderAllParticles();

				DrawGrid(10, 10.0f);
				EndMode3D();

				if (IsMouseButtonDown(MouseButton::MOUSE_BUTTON_RIGHT))
				{
					HideCursor();
					UpdateCamera(&camera.cam, CAMERA_FREE);
				}
				else
					ShowCursor();

				bool exit = GuiFloatBox(screenWidth / 4, screenHeight * 1.5 + 10, 150, 50, "<- Back");
				if (exit)
					msms = MenuState;

				bool createNew = GuiFloatBox(screenWidth * 1.75, screenHeight * 1.5 + 10, 150, 50, "Add new ->");
				if (createNew)
					msms = BuildParticleState;

				Vector3 angle = { DEG2RAD * pitch, DEG2RAD * yaw, DEG2RAD * roll };
			}
		}
		
		EndDrawing();
	}
};

// This will be used instead of Samplescene to be more scalable
struct SceneManager
{
	std::vector<Scene> scenes;
	PropertyRegistry registryRef;

	SceneManager(PropertyRegistry& _registry)
	{
		registryRef = _registry;
	}

	void CreateTestScene()
	{
		Scene scene;
		scenes.push_back(scene);
		
		// simple test nothing else
		ParticleEmitter pe;
		scene.CreateEmitter(pe);
	}

	void DisplaySelectedScene(int selectedSceneIdx, State& msms)
	{
		scenes[selectedSceneIdx].DisplayScene(msms);
	}

	void AppendEmitter(int sceneIdx, ParticleEmitter emitter)
	{
		// Todo: Do stuff like change spawn pos and such of emitter here
		scenes[sceneIdx].CreateEmitter(emitter);
	}

	void AppendProperty(int sceneIdx, int emitterIdx, PropertyBase& property)
	{
		// Todo: Map correctly selected emitter here
		scenes[sceneIdx].AttatchProperty(emitterIdx, property);
	}
};