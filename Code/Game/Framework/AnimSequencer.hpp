#pragma once
#include "Game/Modes/AnimMode.hpp"
#include "Engine/3DAnimation/Animation.hpp"
#include "ThirdParty/ImGuizmo/ImSequencer.h"
#include "ThirdParty/DearImGui/imgui_internal.h"
#include <vector>


//-----------------------------------------------------------------------------------------------
struct AnimSequence : public ImSequencer::SequenceInterface
{
	friend AnimMode;

private:
	virtual int GetFrameMin() const override;
	virtual int GetFrameMax() const override;
	virtual int GetItemCount() const override;

	virtual int GetItemTypeCount() const override;
	virtual const char* GetItemLabel( int index ) const override;

	virtual void Get( int index, int** start, int** end, int* type, unsigned int* color ) override;
	virtual void Add( int type ) override;
	virtual void Del( int index = 0 ) override;
	virtual void Duplicate( int index ) override;

	virtual size_t GetCustomHeight( int index ) override;
	virtual void CustomDraw( int index, ImDrawList* draw_list, const ImRect& rc, const ImRect& legendRect, const ImRect& clippingRect, const ImRect& legendClippingRect ) override;

public:
	AnimationClip* m_animation = nullptr;
	Skeleton* m_skeleton = nullptr;

	int m_currentFrame = 0;
	std::vector<int> m_selectedFrames;
	AnimationOffsets* m_currentOffsets = nullptr;

	int m_startFrame = 0;
	int m_endFrame = 0;
};