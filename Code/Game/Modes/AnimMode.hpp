#pragma once
#include "Engine/3DAnimation/FbxUtills.hpp"
#include "Game/Framework/GameCommon.hpp"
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
	void CreateAnimation( std::string const& animationName );
	void CreateAnimation( std::string const& animationName, Pose const& initialPose );
	void ChangeAnimation( int animToSwitchTo );

	void AddKeyframe();
	void AddKeyframeFromPose( int poseIndex );
	void AddKeyframeFromPose( Pose const& pose );
	void DeleteKeyframe( int frameNum );

	void CreateInterpolatedFrames( int frameStartIndex, int frameEndIndex, int numFramesToCreate = 1 );
	void CreateInterpolatedFrames( AnimationClip* animClip, Pose const& startPose, Pose const& endPose, unsigned int animIndex, int numFramesToCreate = 1 );
	void CreateBlend( AnimationClip const* clipIn, AnimationClip const* clipOut, int inIndex, int outIndex, int inBetweenFrames = 5 );

	bool ExportFBX();
	bool ExportAnimation( FbxScene* scene, FbxBlendShape* blendShape, Mesh* mesh, Skeleton* skeleton, AnimationClip& animation, unsigned int animIndex );
	void AddFbxKeyframe( FbxAnimLayer* layer, Skeleton* skeleton, Keyframe const& keyframe, unsigned int const& fps );
	void AddFbxKey( FbxAnimCurve* curve, FbxTime const& time, float value );
	void AddMorphTarget( FbxScene* scene, FbxMesh* mesh, FbxBlendShapeChannel* blendShapeChannel, Keyframe const& keyframe, unsigned int animIndex );
	void DisableBlendShapeInOtherStacks( FbxScene* scene, FbxBlendShape* blendShape, FbxAnimStack* currentStack );

	void SetVertexOffsetBuffer();
	void MakeIndexifiedOffsets( std::vector<Vec3>& vertexOffsetsOut, std::vector<Vec3> const& vertexOffsetsIn );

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