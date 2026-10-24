#pragma once
#include "Engine/3DAnimation/Animation.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
class PoseMode
{
public:
	PoseMode() = default;
	~PoseMode() = default;

	void Update( float deltaSeconds );
	void Render() const;
	void UpdateGUI();

	void SavePose( std::string poseName );

public:
	bool m_showIK = true;
	bool m_toggleIK = false;
	bool m_drawDebug = false;

	VertexList m_debugVerts;
};