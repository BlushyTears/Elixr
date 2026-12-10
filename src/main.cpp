#include <iostream>

#include "raylib.h"
#include "raymath.h"
#include "resource_dir.h"

#include "ModelLoading.h"
#include "CameraController.h"
#include "ParticlePrimitives.h"

#if defined(PLATFORM_DESKTOP)
#define GLSL_VERSION            330
#else   // PLATFORM_ANDROID, PLATFORM_WEB
#define GLSL_VERSION            100
#endif

#include "ElixrUtil.h"
#include "SceneStates.h"

// Idea: Start att menu where you can create new scenes
// From menu state you are taken to particle state which will be an empty scene
// From particle scene you can open blueprint state which will display all blueprints as a grid
// Left joycon pans and right is the cursor
// Right is for controlling a specific blueprint, and left is for selecting a new
// When in a particle scene you freecam fly with left joycon and rotate with right joycon
// In menu state only right joycon is used for cursor

// Plan for today:
// Create feature to drag blueprint
// Add fields to blueprint
// Utilize this component for both emitter and property bps (Although im considering if only property bps should have fields)

SampleScene ss;
SampleScene ss2;
MenuManager mm;

inline PropertyRegistry CreatePropertyRegistry() {
	PropertyRegistry registry;
	registry.Register<WaveProperty>("Wave");
	registry.Register<SingleForceProperty>("Single Force");
	registry.Register<RandomColorChangeProperty>("Random Color");
	registry.Register<ColorStaticProperty>("Static Color");
	registry.Register<VelocityColorProperty>("Velocity Color");
	registry.Register<VortexProperty>("Vortex");
	registry.Register<FadeoutColorProperty>("Fadeout Color");
	registry.Register<DragProperty>("Drag");
	registry.Register<PointAttractorProperty>("Point Attractor");
	registry.Register<FlockbehaviorProperty>("Flock Behavior");
	return registry;
}

int main()
{
	int selectedScene = 0;
	State msms;
	msms = MenuState;

	SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);
	SetTargetFPS(40);
	InitWindow(1200, 800, "Hello Raylib");
	SetWindowPosition(GetScreenWidth() / 4, GetScreenHeight() / 4);
	SearchAndSetResourceDir("resources");

	SetupData(ss);
	SetupData2(ss2);

	// all behaviors
	PropertyRegistry registry = CreatePropertyRegistry();
	SceneManager sm(registry);

	mm.SetupMainScene(registry);

	while (!WindowShouldClose())
	{
		switch(msms)
		{
			case MenuState:
				mm.MenuScene(msms);
				break;
			case SelectParticleState:
				mm.ScenePicker(msms, selectedScene, sm.scenes);
				break;
			case DisplayParticleState:
				ss.DisplaySampleScene(msms);
				break;
			case DisplayParticleState2:
				ss2.DisplaySampleScene2(msms);
				break;
			case BuildParticleState:
				mm.ParticleBuilder(msms, selectedScene);
				break;
			case BuildPropertyState:
				mm.PropertySelector(msms, registry);
				break;
			case SceneManagerState:
				sm.DisplaySelectedScene(selectedScene, msms);
				break;
		}
	}

	CloseWindow();
	return 0;
}
