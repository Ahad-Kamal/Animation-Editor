#pragma once
#include "Engine/Audio/AudioSystem.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Engine/Math/Vec4.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/3DAnimation/Animation.hpp"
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
struct BoneConstants
{
	Mat44 c_skinningMatrices[ 256 ];
	int c_numBones;
	float BONE_EMPTY_PADDING[ 3 ];
};
static BoneConstants s_boneConstants;
static const int k_boneConstantSlot = 9;
extern ConstantBuffer* g_boneCBO;

//-----------------------------------------------------------------------------------------------
struct WindowConstants
{
	float c_windowWidth;
	float c_windowHeight;
	Vec2 WINDOW_EMPTY_PADDING;
};
static WindowConstants s_windowConstants;
static const int k_windowConstantSlot = 10;
extern ConstantBuffer* g_windowCBO;

//-----------------------------------------------------------------------------------------------
void SetBoneConstants( std::vector<Mat44> const& skinningMatrixes );
void CreateBoneCBO();
void DeleteBoneCBO();
void SetWindowConstants();
void CreateWindowCBO();
void DeleteWindowCBO();

//-----------------------------------------------------------------------------------------------
enum GameState
{
	GAME_STATE_INVALID = -1,
	GAME_STATE_ATTRACT,
	GAME_STATE_PLAY
};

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

//-----------------------------------------------------------------------------------------------
void SetLightConstants( Vec3 const& sunDirection, Vec4 const& sunColor, std::vector<Light> const& lights );
void CreateLightCBO();
void DeleteLightCBO();

//-----------------------------------------------------------------------------------------------
struct Pose
{
public:
	Pose() = default;
	Pose( Keyframe keyframe, std::string name )
		: m_keyframe( keyframe )
		, m_poseName( name )
	{
	}

public:
	Keyframe m_keyframe;
	std::string m_poseName;
};
 
//-----------------------------------------------------------------------------------------------
// ImGui Utils
const char* PoseGetter( void* data, int index );
const char* AnimGetter( void* data, int index );

//-----------------------------------------------------------------------------------------------
struct AnimSequence : public ImSequencer::SequenceInterface
{
private:
	virtual int GetFrameMin() const override;
	virtual int GetFrameMax() const override;
	virtual int GetItemCount() const override;

	virtual const char* GetItemLabel( int index ) const override;

	virtual void Get( int index, int** start, int** end, int* type, unsigned int* color ) override;
	virtual void Add( int type ) override;
	virtual void Del( int index ) override;
	virtual void Duplicate( int index ) override;

	virtual size_t GetCustomHeight( int index ) override;
	virtual void CustomDraw( int index, ImDrawList* draw_list, const ImRect& rc, const ImRect& legendRect, const ImRect& clippingRect, const ImRect& legendClippingRect ) override;

public:
	AnimationClip* m_animation = nullptr;
	Skeleton* m_skeleton = nullptr;

	int m_currentFrame = 0;
	int m_selectedFrame = -1;

	int m_startFrame = 0;
	int m_endFrame = 0;
};