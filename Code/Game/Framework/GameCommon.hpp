#pragma once
#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Engine/Math/Vec4.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/3DAnimation/Animation.hpp"
#include "Engine/Renderer/StructuredBuffer.hpp"
#include "ThirdParty/ImGuizmo/ImSequencer.h"
#include "ThirdParty/DearImGui/imgui_internal.h"
#include <vector>


//-----------------------------------------------------------------------------------------------
struct Vec2;
struct Rgba8;
class ConstantBuffer;
class Skeleton;

//-----------------------------------------------------------------------------------------------
struct Light
{
	Vec4 c_color;
	Vec3 c_position;
	float LIGHT_EMPTY_PADDING0;
	Vec3 c_fwdDirection;
	float c_ambience;
	float c_minRadius;
	float c_maxRadius;
	float c_innerConeThreshold;
	float c_outerConeThreshold;
};

//-----------------------------------------------------------------------------------------------
struct LightConstants
{
	float c_sunColor[ 4 ];
	float c_sunDirection[ 3 ];
	int c_numLights;
	Light c_lights[ 8 ];
};
static const int k_lightConstantSlot = 8;
extern ConstantBuffer* g_lightCBO;

//-----------------------------------------------------------------------------------------------
extern Vec4 g_sunColor;
extern Vec3 g_sunDirection;
extern std::vector<Light> g_lights;

//-----------------------------------------------------------------------------------------------
struct SkinningConstants
{
	Mat44 c_skinningMatrices[ 256 ];
	unsigned int c_numBones;
	unsigned int c_vertexCount;
	float SKELETON_EMPTY_PADDING[ 2 ];
};
static const int k_skinningConstantSlot = 9;
extern ConstantBuffer* g_skinningCBO;

//-----------------------------------------------------------------------------------------------
struct FrameConstants
{
	unsigned int c_currentFrame;
	unsigned int c_nextFrame;
	float c_fractionBetween;
	float FRAME_EMPTY_PADDING;
};
static const int k_frameConstantSlot = 10;
extern ConstantBuffer* g_frameCBO;

//-----------------------------------------------------------------------------------------------
struct WindowConstants
{
	float c_windowWidth;
	float c_windowHeight;
	Vec2 WINDOW_EMPTY_PADDING;
};
static const int k_windowConstantSlot = 11;
extern ConstantBuffer* g_windowCBO;

//-----------------------------------------------------------------------------------------------
void SetSkinningConstants( std::vector<Mat44> const& skinningMatrixes, unsigned int vertexCount );
void SetFrameConstants( unsigned int currentFrameNum, unsigned int nextFrameNum, float fraction );
void SetWindowConstants();
void CreateAnimCBOs();
void DeleteAnimCBOs();

//-----------------------------------------------------------------------------------------------
enum GameState
{
	GAME_STATE_INVALID = -1,
	GAME_STATE_ATTRACT,
	GAME_STATE_PLAY
};

//-----------------------------------------------------------------------------------------------
void SetLightConstants( Vec3 const& sunDirection, Vec4 const& sunColor, std::vector<Light> const& lights );
void CreateLightCBO();
void DeleteLightCBO();

//-----------------------------------------------------------------------------------------------
struct Pose
{
public:
	Pose() = default;
	Pose( Keyframe const& keyframe, std::string const& name, std::vector<Vec3> const& vertexOffsets )
		: m_keyframe( keyframe )
		, m_poseName( name )
		, m_vertexOffsets( vertexOffsets )
	{
	}

public:
	Keyframe m_keyframe;
	std::string m_poseName;
	std::vector<Vec3> m_vertexOffsets;
};
 
//-----------------------------------------------------------------------------------------------
// ImGui Utils
const char* PoseGetter( void* data, int index );
const char* AnimGetter( void* data, int index );

//-----------------------------------------------------------------------------------------------
constexpr char FUNCTION_KEY_1 = 'p';
constexpr char FUNCTION_KEY_8 = 'w';
constexpr float WORLD_SIZE_X = 2.f;
constexpr float WORLD_SIZE_Y = 2.f;
constexpr float WORLD_SIZE_Z = 2.f;
constexpr float WORLD_VIEW_SIZE_X = 2.f;
constexpr float WORLD_VIEW_SIZE_Y = 2.f;
constexpr float SCREEN_SIZE_X = 1600.f;
constexpr float SCREEN_SIZE_Y = 800.f;
constexpr float WORLD_CENTER_X = WORLD_SIZE_X / 2.f;
constexpr float WORLD_CENTER_Y = WORLD_SIZE_Y / 2.f;
constexpr float WORLD_CENTER_Z = WORLD_SIZE_Z / 2.f;
constexpr float SCREEN_CENTER_X = SCREEN_SIZE_X / 2.f;
constexpr float SCREEN_CENTER_Y = SCREEN_SIZE_Y / 2.f;
constexpr float DEBUG_LINE_THICKNESS = 0.2f;

//-----------------------------------------------------------------------------------------------
extern SoundID audio_music;
extern SoundID audio_selectSound;
extern SoundID audio_testSound;