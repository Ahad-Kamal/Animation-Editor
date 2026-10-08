#pragma once


//-----------------------------------------------------------------------------------------------
class AnimMode
{
public:
	AnimMode() = default;
	~AnimMode() = default;

	void Update( float deltaSeconds );
	void Render() const;
	void UpdateGUI();
};