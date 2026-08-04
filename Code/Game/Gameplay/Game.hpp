#pragma once
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Core/Vertex.hpp"
#include <fbxsdk.h>


//-----------------------------------------------------------------------------------------------
enum class Mode
{
	VIEW_MODE,
	POSE_MODE,
	EDIT_MODE
};

//-----------------------------------------------------------------------------------------------
class Game;
class App;
class Camera;
class Entity;
class Clock;
class Player;
class Prop;
class BitmapFont;
class BillboardText;
class Model;
class Timer;

//-----------------------------------------------------------------------------------------------
extern Game* g_game;
extern RandomNumberGenerator* g_rng;
extern BitmapFont* g_bitmapFont;

//-----------------------------------------------------------------------------------------------
class Game
{
public:
	Game();
	~Game();
	void Startup();
	void Update();
	void Render() const;
	void Shutdown();

	void SetGameMusicSpeed( float speed );

private:
	void UpdateStates();
	void UpdateAttractMode( float deltaSeconds );
	void RenderAttractMode() const;

	void UpdateEntities( float deltaSeconds );
	void RenderEntities() const;
	void UpdateDearImGui();

	void UpdateKeyboardInput();
	void UpdateControllerInput();

	void AddDebugObjects();
	void DeleteGarbageEntities();

	void AddCommandsToDevConsole();
	void AddControlsToDevConsole();

	void CreateCube( Prop* cube );
	void CreateGrid();

	void ObjTesting();
	void FbxTesting();

public:
	Player*		m_player = nullptr;
	Prop*		m_grid = nullptr;

	Model*		m_model = nullptr;
	Timer*		m_modelAnimTimer = nullptr;

	Camera*		m_worldCamera;
	Camera*		m_screenCamera;

	Clock*		m_gameClock;

	GameState	m_currentState = GAME_STATE_INVALID;
	GameState	m_nextState = GAME_STATE_PLAY;
	Mode		m_currentMode = Mode::VIEW_MODE;

	int m_debugID = 0;
	bool m_showGUI = true;
	bool m_showModel = true;
	bool m_showBones = false;
	bool m_drawWireframe = false;

private:
	float m_jointRadius = 5.f;
	float m_boneRadius = 1.f;
};