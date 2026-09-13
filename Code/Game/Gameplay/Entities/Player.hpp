#pragma once
#include "Game/Gameplay/Entity.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
struct EulerAngles;

//-----------------------------------------------------------------------------------------------
class Player : public Entity
{
public:
	Player( Vec3 const& startingPosition, EulerAngles orientation );
	~Player();

	void Update( float deltaSeconds ) override;
	void Render() const override;

	void CameraControlsKeyboard( float deltaSeconds );
	void CameraControlsController( float deltaSeconds );
	void RotateCameraAroundPivot( Vec3 const& pivotPoint = Vec3() );
	Vec3 GetPivotPoint();
	void PanCamera();

	static bool Event_MouseScrolled( EventArgs& args );

private:
	Vec3 m_pivotPoint;
	VertexList m_debugVertices;
	IndexList m_debugIndices;
};