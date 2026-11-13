#pragma once
#include <string>
#include <vector>


//-----------------------------------------------------------------------------------------------
struct AnimationClip;

//-----------------------------------------------------------------------------------------------
typedef std::vector<AnimationClip*> Animations;

//-----------------------------------------------------------------------------------------------
struct AnimationOffsets
{
	std::vector<Vec3> m_animVertexOffsets;
};

//-----------------------------------------------------------------------------------------------
class AnimMode
{
public:
	AnimMode() = default;
	~AnimMode() = default;

	void Update( float deltaSeconds );
	void Render() const;
	void UpdateGUI();

	// TO-DO: Add a way to select a pose rather than having to input a string to find it.
	void LoadPose( std::string poseName );
	void CreateAnimation( std::string animationName );

	void AddKeyframe();
	void AddKeyframeFromPose( int poseIndex );

	void DeleteKeyframe( int frameNum );

	void CreateInterpolatedFrames( int frameStartIndex, int frameEndIndex, int numFramesToCreate = 1 );

public:
	Animations m_storedAnimations;
	std::vector<AnimationOffsets> m_vertexOffsetsPerAnim;

	std::vector<int> m_selectedFrames;
	int m_currentAnimIndex = -1;
	int m_currentFrame = 0;

	bool m_isPlayback = false;
	bool m_isUnpausing = false;
};