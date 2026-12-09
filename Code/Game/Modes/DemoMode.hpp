#pragma once
#include "Game/Framework/GameCommon.hpp"
#include "Game/Modes/ViewMode.hpp"
#include "Game/Modes/PoseMode.hpp"
#include "Game/Modes/AnimMode.hpp"


//-----------------------------------------------------------------------------------------------
class DemoMode
{
public:
	DemoMode() = default;
	~DemoMode() = default;

	void Update( float deltaSeconds );
	void Render() const;
	void UpdateGUI();

private:
	void DemoLoadModel();
	void DemoMakeSkeletalAnimation();
	void DemoMakeVertexAnimation();
	void DemoMakeBlend();
	void DemoExport();

private:
	Mode m_mode = Mode::VIEW_MODE;
};