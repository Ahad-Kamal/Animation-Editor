#include "Game/Framework/GameCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Renderer/ConstantBuffer.hpp"
#include "Engine/3DAnimation/FbxUtills.hpp"
#include "Engine/3DAnimation/Skeleton.hpp"
#include <iostream>
#include <fstream>


//-----------------------------------------------------------------------------------------------
SoundID audio_music;
SoundID audio_selectSound;
SoundID audio_testSound;

//-----------------------------------------------------------------------------------------------
ConstantBuffer* g_lightCBO = nullptr;
Vec4 g_sunColor = Vec4( 1.f, 1.f, 1.f, 0.85f );
Vec3 g_sunDirection = Vec3( -1.f, -1.f, -1.f );
std::vector<Light> g_lights;

//-----------------------------------------------------------------------------------------------
ConstantBuffer* g_windowCBO = nullptr;

//-----------------------------------------------------------------------------------------------
void SetLightConstants( Vec3 const& sunDirection, Vec4 const& sunColor, std::vector<Light> const& lights )
{
	LightConstants lightConstants;
	lightConstants.c_sunDirection[ 0 ] = sunDirection.x;
	lightConstants.c_sunDirection[ 1 ] = sunDirection.y;
	lightConstants.c_sunDirection[ 2 ] = sunDirection.z;
	lightConstants.c_sunColor[ 0 ] = sunColor.x;
	lightConstants.c_sunColor[ 1 ] = sunColor.y;
	lightConstants.c_sunColor[ 2 ] = sunColor.z;
	lightConstants.c_sunColor[ 3 ] = sunColor.w;

	int numLights = static_cast<int>( lights.size() );
	lightConstants.c_numLights = numLights;
	for( int lightIndex = 0; lightIndex < numLights; lightIndex++ )
	{
		lightConstants.c_lights[ lightIndex ] = lights[ lightIndex ];
	}

	g_engine->m_render->CopyCPUToGPU( &lightConstants, sizeof( LightConstants ), g_lightCBO );
	g_engine->m_render->BindConstantBuffer( k_lightConstantSlot, g_lightCBO );
}

//-----------------------------------------------------------------------------------------------
void CreateLightCBO()
{
	g_lightCBO = g_engine->m_render->CreateConstantBuffer( sizeof( LightConstants ) );
}

//-----------------------------------------------------------------------------------------------
void DeleteLightCBO()
{
	delete g_lightCBO;
	g_lightCBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
ConstantBuffer* g_boneCBO = nullptr;

//-----------------------------------------------------------------------------------------------
void SetBoneConstants( std::vector<Mat44> const& skinningMatrixes )
{
	int numBones = static_cast<int>( skinningMatrixes.size() );
	
	for( int boneIndex = 0; boneIndex < skinningMatrixes.size(); boneIndex++ )
	{
		s_boneConstants.c_skinningMatrices[ boneIndex ] = skinningMatrixes[ boneIndex ];
	}
	s_boneConstants.c_numBones = numBones;

	g_engine->m_render->CopyCPUToGPU( &s_boneConstants, sizeof( BoneConstants ), g_boneCBO );
	g_engine->m_render->BindConstantBuffer( k_boneConstantSlot, g_boneCBO );	
}

//-----------------------------------------------------------------------------------------------
void CreateBoneCBO()
{
	g_boneCBO = g_engine->m_render->CreateConstantBuffer( sizeof( BoneConstants ) );
}

//-----------------------------------------------------------------------------------------------
void DeleteBoneCBO()
{
	delete g_boneCBO;
	g_boneCBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
void SetWindowConstants()
{
	IntVec2 windowDimensions = g_engine->m_window->GetClientDimensions();
	s_windowConstants.c_windowWidth = static_cast<float>( windowDimensions.x );
	s_windowConstants.c_windowHeight = static_cast<float>( windowDimensions.y );

	g_engine->m_render->CopyCPUToGPU( &s_windowConstants, sizeof( WindowConstants ), g_windowCBO );
	g_engine->m_render->BindConstantBuffer( k_windowConstantSlot, g_windowCBO );
}

//-----------------------------------------------------------------------------------------------
void CreateWindowCBO()
{
	g_windowCBO = g_engine->m_render->CreateConstantBuffer( sizeof( WindowConstants ) );
}

//-----------------------------------------------------------------------------------------------
void DeleteWindowCBO()
{
	delete g_windowCBO;
	g_windowCBO = nullptr;
}

//-----------------------------------------------------------------------------------------------
const char* PoseGetter( void* data, int index )
{
	Pose* poses = static_cast<Pose*>( data );
	Pose& currentPose = poses[ index ];

	return currentPose.m_poseName.c_str();
}

//-----------------------------------------------------------------------------------------------
const char* AnimGetter( void* data, int index )
{
	AnimationClip** anims = static_cast<AnimationClip**>( data );
	const char* output = anims[ index ]->m_name.c_str();

	return output;
}

//-----------------------------------------------------------------------------------------------
// AnimSequence
int AnimSequence::GetFrameMin() const
{
	return 0;
}

//-----------------------------------------------------------------------------------------------
int AnimSequence::GetFrameMax() const
{
	if( !m_animation )
	{
		return 0;
	}

	return static_cast<int>( m_animation->m_frameCount );
}

//-----------------------------------------------------------------------------------------------
int AnimSequence::GetItemCount() const
{
	return m_animation ? 1 : 0;
}

//-----------------------------------------------------------------------------------------------
const char* AnimSequence::GetItemLabel( [[maybe_unused]] int index ) const
{
	return "Skeleton";
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Get( int index, int** start, int** end, int* type, unsigned int* color )
{
	if( !m_animation || index < 0 || index >= GetItemCount() )
	{
		*start = nullptr;
		*end = nullptr;
		return;
	}

	//Keyframe& keyframe = m_animation->m_keyframes[ index ];

	if( start )
	{
		*start = &m_startFrame;
	}

	if( end )
	{
		*end = &m_endFrame;
	}

	if( type )
	{
		*type = 0;
	}

	if( color )
	{
		*color = 0x0F0F0F;
	}
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Add( [[maybe_unused]] int type )
{
	if( !m_animation || !m_skeleton )
	{
		return;
	}

	Keyframe newFrame = CreateKeyframeFromPose( m_skeleton );

	newFrame.m_frame = m_animation->m_keyframes.back().m_frame + 1;
	newFrame.m_endFrame = newFrame.m_frame;

	m_animation->m_keyframes.push_back( newFrame );

	m_selectedFrame = static_cast<int>( m_animation->m_keyframes.size() ) - 1;
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Del( int index )
{
	if( !m_animation || index < 0 || index >= GetItemCount() )
	{
		return;
	}

	if( m_selectedFrame < 0 || m_selectedFrame >= static_cast<int>( m_animation->m_keyframes.size() ) )
	{
		return;
	}

	m_animation->m_keyframes.erase( m_animation->m_keyframes.begin() + m_selectedFrame );
	m_animation->m_frameCount--;

	m_selectedFrame = -1;
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Duplicate( int index )
{
	if( !m_animation || index < 0 || index >= GetItemCount() )
	{
		return;
	}

	Keyframe dupeFrame = m_animation->m_keyframes[ index ];
	dupeFrame.m_frame = m_currentFrame;

	m_animation->m_keyframes.push_back( dupeFrame );
}

//-----------------------------------------------------------------------------------------------
size_t AnimSequence::GetCustomHeight( int index )
{
	if( !m_animation || index != 0 )
	{
		return 0;
	}

	return 20;
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::CustomDraw( int index, ImDrawList* draw_list, const ImRect& rc, [[maybe_unused]] const ImRect& legendRect, [[maybe_unused]] const ImRect& clippingRect, [[maybe_unused]] const ImRect& legendClippingRect )
{
	if( !m_animation || index != 0 )
	{
		return;
	}

	float timelineWidth = rc.Max.x - rc.Min.x;
	int frameRange = m_endFrame - m_startFrame;

	if( frameRange <= 0 )
	{
		return;
	}

	float frameWidth = timelineWidth / static_cast<float>( frameRange );
	float rowHeight = rc.GetHeight() - static_cast<float>( GetCustomHeight( index ) );
	//float centerYPos = ( rc.Min.y + rc.Max.y ) * 0.5f;
	float centerYPos = rc.Min.y + ( rowHeight * 0.5f );

	for( int frameIndex = 0; frameIndex < static_cast<int>( m_animation->m_keyframes.size() ); frameIndex++ )
	{
		Keyframe const& keyframe = m_animation->m_keyframes[ frameIndex ];

		float markerXPos = rc.Min.x + ( keyframe.m_frame - GetFrameMin() ) * frameWidth;
		Vec2 markerCenter( markerXPos, centerYPos );

		float markerSize = ( frameWidth * 0.4f < 6.f ) ? frameWidth * 0.4f : 6.f;
		ImU32 markerColor = ( frameIndex == m_selectedFrame ) ? IM_COL32( 255, 200, 50, 255 ) : IM_COL32( 0, 255, 255, 255 );

		// Marker selection
		ImGuiIO& io = ImGui::GetIO();
		float mouseDistance = sqrtf( ( io.MousePos.x - markerCenter.x ) * ( io.MousePos.x - markerCenter.x ) +
									 ( io.MousePos.y - markerCenter.y ) * ( io.MousePos.y - markerCenter.y ) );

		if( mouseDistance <= markerSize + 3.f && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
		{
			m_selectedFrame = frameIndex;
		}

		// Marker drawing
		draw_list->AddQuadFilled( ImVec2( markerCenter.x, markerCenter.y + markerSize ),
								  ImVec2( markerCenter.x + markerSize, markerCenter.y ),
								  ImVec2( markerCenter.x, markerCenter.y - markerSize ),
								  ImVec2( markerCenter.x - markerSize, markerCenter.y ),
								  markerColor );
	}
}
