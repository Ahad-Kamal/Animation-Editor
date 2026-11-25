#pragma once
#include <string>


//-----------------------------------------------------------------------------------------------
class ViewMode
{
public:
	ViewMode() = default;
	~ViewMode() = default;

	void Update( float deltaSeconds );
	void Render() const;
	void UpdateGUI();
};