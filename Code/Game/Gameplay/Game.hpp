#pragma once
#include "Game/Framework/GameCommon.hpp"
#include "Game/Modes/ViewMode.hpp"
#include "Game/Modes/PoseMode.hpp"
#include "Game/Modes/AnimMode.hpp"
#include "Game/Modes/DemoMode.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Core/Vertex.hpp"
#include <fbxsdk.h>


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
class Bone;
class NamedStrings;
struct SkinnedVertex;

//-----------------------------------------------------------------------------------------------
extern Game* g_game;
extern RandomNumberGenerator* g_rng;
extern BitmapFont* g_bitmapFont;
extern NamedStrings* g_blackboard;

//-----------------------------------------------------------------------------------------------
class Game
{
	friend ViewMode;
	friend PoseMode;
	friend AnimMode;

public:
	Game();
	~Game();
	void Startup();
	void Update();
	void Render() const;
	void Shutdown();

	void UpdateViewMode( float deltaSeconds );
	void RenderViewMode() const;
	void UpdateViewModeGUI();

	void UpdatePoseMode( float deltaSeconds );
	void RenderPoseMode() const;
	void UpdatePoseModeGUI();

	void UpdateAnimMode( float deltaSeconds );
	void RenderAnimMode() const;
	void UpdateAnimModeGUI();

	void UpdateDemoMode( float deltaSeconds );
	void RenderDemoMode() const;
	void UpdateDemoModeGUI();
	
private:
	void LoadModel();
	void DebugLoadModel( std::string const& filePath, Vec3 const& camPosition, Mode mode );
	void UpdateInput();

	bool DoesPoseExist( std::string const& poseName );
	Pose GetPose( std::string const& poseName );

	//---------------------------------------
	void AddCommandsToDevConsole();
	void AddControlsToDevConsole();

	void CreateGUIStyle();
	void AddBoneNodeGUI( Bone* boneNode );

	void RenderDebugInfo() const;
	void AddDebugObjects();
	void CreateGrid();

	void FbxTesting();

public:	
	ViewMode	m_viewMode;
	PoseMode	m_poseMode;
	AnimMode	m_animMode;
	DemoMode	m_demoMode;

	Player*		m_player = nullptr;
	Prop*		m_grid = nullptr;

	Model*		m_model = nullptr;
	Timer*		m_modelAnimTimer = nullptr;
	EulerAngles m_modelRotation;

	std::vector<Pose> m_savedPoses; 

	Camera*		m_worldCamera;
	Camera*		m_screenCamera;

	Clock*		m_gameClock;
	Mode		m_currentMode = Mode::VIEW_MODE;

	int m_debugID = 0;
	bool m_showGUI = true;
	bool m_showModel = true;
	bool m_showBones = false;
	bool m_showWireframe = false;
	bool m_selectVerts = true;
	bool m_selectBones = false;

private:
	float m_jointRadius = 2.f;
	float m_boneRadius = 2.f;
};