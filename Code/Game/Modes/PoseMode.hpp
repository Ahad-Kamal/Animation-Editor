#pragma once


//-----------------------------------------------------------------------------------------------
class PoseMode
{
public:
	PoseMode() = default;
	~PoseMode() = default;

	void Update( float deltaSeconds );
	void Render() const;
	void UpdateGUI();

public:
	bool m_showIK = true;
};