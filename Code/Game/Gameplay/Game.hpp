#pragma once
#include "Game/Framework/GameCommon.hpp"
#include "Game/Modes/ViewMode.hpp"
#include "Game/Modes/PoseMode.hpp"
#include "Game/Modes/AnimMode.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Core/Vertex.hpp"
#include <fbxsdk.h>


//-----------------------------------------------------------------------------------------------
enum class Mode
{
	VIEW_MODE,
	POSE_MODE,
	ANIM_MODE,
	NUM_MODES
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
class Bone;
struct SkinnedVertex;

//-----------------------------------------------------------------------------------------------
struct Pose
{
public:
	Pose() = default;
	Pose( Keyframe keyframe, std::string name )
		: m_keyframe( keyframe )
		, m_poseName( name ) {}

public:
	Keyframe m_keyframe;
	std::string m_poseName;
};

//-----------------------------------------------------------------------------------------------
extern Game* g_game;
extern RandomNumberGenerator* g_rng;
extern BitmapFont* g_bitmapFont;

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

private:
	void UpdateStates();
	void UpdateAttractMode( float deltaSeconds );
	void RenderAttractMode() const;

	void UpdateViewMode( float deltaSeconds );
	void RenderViewMode() const;
	void UpdateViewModeGUI();

	void UpdatePoseMode( float deltaSeconds );
	void RenderPoseMode() const;
	void UpdatePoseModeGUI();

	void UpdateAnimMode( float deltaSeconds );
	void RenderAnimMode() const;
	void UpdateAnimModeGUI();

	//---------------------------------------
	//SkinnedVertex* GetSelectedVertex();
	//int GetSelectedVertexIndex();
	std::vector<int> GetSelectedVertsIndices();

	//Bone* GetSelectedBone();
	int GetSelectedBoneIndex();

	void LoadModel();
	void DebugLoadModel( std::string const& filePath, Vec3 const& camPosition, Mode mode );
	void UpdateInput();
	void MakeSelection();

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

	Player*		m_player = nullptr;
	Prop*		m_grid = nullptr;

	Model*		m_model = nullptr;
	Timer*		m_modelAnimTimer = nullptr;
	EulerAngles m_modelRotation;

	std::vector<SkinnedVertex*>	m_selectedVerticies;
	std::vector<int>			m_selectedVertIndicies;
	Bone*		m_selectedBone = nullptr;
	int			m_selectedBoneIndex = -1;

	std::vector<Pose> m_savedPoses; 

	Camera*		m_worldCamera;
	Camera*		m_screenCamera;

	Clock*		m_gameClock;

	GameState	m_currentState = GAME_STATE_INVALID;
	GameState	m_nextState = GAME_STATE_PLAY;
	Mode		m_currentMode = Mode::VIEW_MODE;

	int m_debugID = 0;
	bool m_showGUI = true;
	bool m_showModel = true;
	bool m_showBones = true;
	bool m_showWireframe = false;
	bool m_selectVerts = false;
	bool m_selectBones = true;

private:
	float m_jointRadius = 5.f;
	float m_boneRadius = 5.f;
};