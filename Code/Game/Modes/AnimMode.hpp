#pragma once
#include "Engine/3DAnimation/FbxUtills.hpp"
#include <string>
#include <vector>


//-----------------------------------------------------------------------------------------------
struct AnimationClip;
struct Vec3;
class StructuredBuffer;

//-----------------------------------------------------------------------------------------------
typedef std::vector<AnimationClip*> Animations;
typedef std::vector<std::vector<Vec3>> AnimationOffsets;

//-----------------------------------------------------------------------------------------------
class AnimMode
{
public:
	AnimMode() = default;
	~AnimMode() = default;

	void Reset();
	void Shutdown();

	void Update( float deltaSeconds );
	void Render() const;
	void UpdateGUI();

	void LoadPose( std::string poseName );
	void CreateAnimation( std::string animationName );

	void AddKeyframe();
	void AddKeyframeFromPose( int poseIndex );
	void DeleteKeyframe( int frameNum );
	void CreateInterpolatedFrames( int frameStartIndex, int frameEndIndex, int numFramesToCreate = 1 );

	void CreateBlend( AnimationClip const& clipIn, AnimationClip const& clipOut );

	bool ExportFBX();
	bool ExportAnimation( FbxScene* scene, Skeleton* skeleton, AnimationClip& animation );
	void AddFbxKeyframe( FbxAnimLayer* layer, Skeleton* skeleton, Keyframe const& keyframe, unsigned int const& fps );
	void AddFbxKey( FbxAnimCurve* curve, FbxTime const& time, float value );

	void SetVertexOffsetBuffer();

public:
	Animations m_storedAnimations;
	std::vector<AnimationOffsets> m_vertexOffsetsPerAnim;
	StructuredBuffer* m_vertexOffsetBuffer = nullptr;

	std::vector<int> m_selectedFrames;
	int m_currentAnimIndex = -1;
	int m_currentFrame = 0;

	int m_blendIndexFrom = -1;
	int m_blendIndexTo = -1;

	bool m_isPlayback = false;
	bool m_isUnpausing = false;
};