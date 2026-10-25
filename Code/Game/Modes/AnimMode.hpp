#pragma once
#include <string>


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

public:
	bool m_isAnimPaused = false;
};