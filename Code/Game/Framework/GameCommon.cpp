#include "Game/Framework/GameCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Renderer/ConstantBuffer.hpp"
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
ConstantBuffer* g_skinningCBO = nullptr;
ConstantBuffer* g_frameCBO = nullptr;
ConstantBuffer* g_windowCBO = nullptr;

//-----------------------------------------------------------------------------------------------
void SetSkinningConstants( std::vector<Mat44> const& skinningMatrixes, unsigned int vertexCount )
{
	SkinningConstants skinningConstants;

	int numBones = static_cast<int>( skinningMatrixes.size() );
	for( int boneIndex = 0; boneIndex < skinningMatrixes.size(); boneIndex++ )
	{
		skinningConstants.c_skinningMatrices[ boneIndex ] = skinningMatrixes[ boneIndex ];
	}
	skinningConstants.c_numBones = numBones;	
	skinningConstants.c_vertexCount = vertexCount;

	g_engine->m_render->CopyCPUToGPU( &skinningConstants, sizeof( SkinningConstants ), g_skinningCBO );
	g_engine->m_render->BindConstantBuffer( k_skinningConstantSlot, g_skinningCBO );	
}

//-----------------------------------------------------------------------------------------------
void SetFrameConstants( unsigned int currentFrameNum, unsigned int nextFrameNum, float fraction )
{
	FrameConstants frameConstants;
	frameConstants.c_currentFrame = currentFrameNum;
	frameConstants.c_nextFrame = nextFrameNum;
	frameConstants.c_fractionBetween = fraction;

	g_engine->m_render->CopyCPUToGPU( &frameConstants, sizeof( FrameConstants ), g_frameCBO );
	g_engine->m_render->BindConstantBuffer( k_frameConstantSlot, g_frameCBO );
}

//-----------------------------------------------------------------------------------------------
void SetWindowConstants()
{
	WindowConstants windowConstants;
	IntVec2 windowDimensions = g_engine->m_window->GetClientDimensions();
	windowConstants.c_windowWidth = static_cast<float>( windowDimensions.x );
	windowConstants.c_windowHeight = static_cast<float>( windowDimensions.y );

	g_engine->m_render->CopyCPUToGPU( &windowConstants, sizeof( WindowConstants ), g_windowCBO );
	g_engine->m_render->BindConstantBuffer( k_windowConstantSlot, g_windowCBO );
}

//-----------------------------------------------------------------------------------------------
void CreateAnimCBOs()
{
	g_skinningCBO = g_engine->m_render->CreateConstantBuffer( sizeof( SkinningConstants ) );

	g_frameCBO = g_engine->m_render->CreateConstantBuffer( sizeof( FrameConstants ) );

	g_windowCBO = g_engine->m_render->CreateConstantBuffer( sizeof( WindowConstants ) );
}

//-----------------------------------------------------------------------------------------------
void DeleteAnimCBOs()
{
	delete g_windowCBO;
	g_windowCBO = nullptr;

	delete g_frameCBO;
	g_frameCBO = nullptr;

	delete g_skinningCBO;
	g_skinningCBO = nullptr;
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

////-----------------------------------------------------------------------------------------------
//std::vector<Vec3> MakeIndexifiedVector( std::vector<Vec3> const& inputPositions )
//{
//	std::vector<Vec3> newPositionList;
//	for( int i = 0; i < static_cast<int>( inputPositions.size() ); i++ )
//	{
//		bool wasPosFound = false;
//
//		for( int j = 0; j < static_cast<int>( newPositionList.size() ); j++ )
//		{
//			if( inputPositions[ i ] == newPositionList[ j ] )
//			{
//				wasPosFound = true;
//			}
//		}
//
//		if( !wasPosFound )
//		{
//			newPositionList.push_back( inputPositions[ i ] );
//		}
//	}
//
//	return newPositionList;
//}