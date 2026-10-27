#pragma once
#include <string>
#include <vector>


//-----------------------------------------------------------------------------------------------
struct AnimationClip;

//-----------------------------------------------------------------------------------------------
typedef std::vector<AnimationClip*> Animations;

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

public:
	bool m_isAnimPaused = false;
	Animations m_storedAnimations;
	int m_currentAnimIndex = -1;
};