#include "Game/Gameplay/Entities/Player.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entity.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "ThirdParty/DearImGui/imgui.h"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
Player::Player( Vec3 const& startingPosition, EulerAngles orientation )
	:	Entity( g_game, startingPosition )
{
	m_orientation = orientation;
	m_position = startingPosition;

	g_engine->m_eventSys->SubscribeEventCallbackFunction( "MouseScrolled", Event_MouseScrolled );
}

//-----------------------------------------------------------------------------------------------
Player::~Player()
{

}

//-----------------------------------------------------------------------------------------------
void Player::Update( [[maybe_unused]] float deltaSeconds )
{
	float systemDeltaSeconds = static_cast<float>( Clock::GetSystemClock().GetDeltaSeconds() );
	m_position += m_velocity;

	if( g_game->m_currentState == GAME_STATE_PLAY )
	{
		CameraControlsKeyboard( systemDeltaSeconds );
		CameraControlsController( systemDeltaSeconds );
	}

	g_game->m_worldCamera->SetPosition( m_position );
	g_game->m_worldCamera->SetOrientation( m_orientation );

	// Debug Basis
	Vec3 forwardVector = GetModelToWorldTransform().GetIBasis3D().GetNormalized();
	Vec3 rightVector = -GetModelToWorldTransform().GetJBasis3D().GetNormalized();
	Vec3 upVector = GetModelToWorldTransform().GetKBasis3D().GetNormalized();
	Vec3 basisPos = m_position + ( forwardVector * 10.f ) + ( rightVector * 9.6f ) + ( upVector * 4.f );

	Vec3 xArrowStart = Vec3( basisPos.x + 0.05f, basisPos.y, basisPos.z );
	Vec3 xArrowMid = Vec3( basisPos.x + 0.9f, basisPos.y, basisPos.z );
	Vec3 xArrowEnd = Vec3( basisPos.x + 1.25f, basisPos.y, basisPos.z );
	Vec3 yArrowStart = Vec3( basisPos.x, basisPos.y + 0.05f, basisPos.z );
	Vec3 yArrowMid = Vec3( basisPos.x, basisPos.y + 0.9f, basisPos.z );
	Vec3 yArrowEnd = Vec3( basisPos.x, basisPos.y + 1.25f, basisPos.z );
	Vec3 zArrowStart = Vec3( basisPos.x, basisPos.y, basisPos.z + 0.05f );
	Vec3 zArrowMid = Vec3( basisPos.x, basisPos.y, basisPos.z + 0.9f );
	Vec3 zArrowEnd = Vec3( basisPos.x, basisPos.y, basisPos.z + 1.25f );

	m_debugVertices.clear();
	m_debugIndices.clear();
	AddVertsForArrow3D( m_debugVertices, zArrowStart, zArrowMid, zArrowEnd, 0.1f, 32, Rgba8( 0, 0, 200 ), Rgba8::BLUE );
	AddVertsForArrow3D( m_debugVertices, yArrowStart, yArrowMid, yArrowEnd, 0.1f, 32, Rgba8( 0, 200, 0 ), Rgba8::GREEN );
	AddVertsForArrow3D( m_debugVertices, xArrowStart, xArrowMid, xArrowEnd, 0.1f, 32, Rgba8( 200, 0, 0 ), Rgba8::RED );
}

//-----------------------------------------------------------------------------------------------
void Player::Render() const
{
	g_engine->m_render->RenderSetup();
	//g_engine->m_render->ChangeDepthMode( DepthMode::READ_ONLY_ALWAYS );
	g_engine->m_render->DrawVertexArray( m_debugVertices );
	//g_engine->m_render->ChangeDepthMode( DepthMode::READ_WRITE_LESS_EQUAL );
}

//-----------------------------------------------------------------------------------------------
void Player::CameraControlsKeyboard( float deltaSeconds )
{
	InputSystem* input = g_engine->m_input;

	ImGuiIO& io = ImGui::GetIO();
	io.MouseDown[ 0 ] = input->IsKeyDown( KEYCODE_LEFT_MOUSE );

	if( ImGui::IsWindowHovered( ImGuiHoveredFlags_AnyWindow ) || io.WantCaptureMouse )
	{
		return;
	}
	if( input->IsKeyDown( KEYCODE_RIGHT_MOUSE ) )
	{
		// Note: Come back to this later if I want the camera to be able to rotate around an arbitrary pivot instead of the origin
		if( input->WasKeyJustPressed( KEYCODE_RIGHT_MOUSE ) )
		{
			m_pivotPoint = GetPivotPoint();
		}
		m_velocity = Vec3();
		input->SetCursorMode( CursorMode::FPS );
		RotateCameraAroundPivot( m_pivotPoint );
		return;
	}
	if( input->IsKeyDown( KEYCODE_MIDDLE_MOUSE ) )
	{
		input->SetCursorMode( CursorMode::FPS );
		PanCamera();
		return;
	}
	if( !input->IsKeyDown( KEYCODE_LEFT_MOUSE ) )
	{
		m_velocity = Vec3();
		input->SetCursorMode( CursorMode::POINTER );
		return;
	}
	else
	{
		input->SetCursorMode( CursorMode::FPS );
	}

	Vec3 forwardVector = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	float speedFactor = 10.f;
	if( input->IsKeyDown( KEYCODE_SHIFT ) )
	{
		speedFactor *= 20.f;
	}

	m_velocity = Vec3();

	// Left and Right
	if( input->IsKeyDown( 'A' ) )
	{
		m_velocity.x += forwardVector.GetRotated90DegreesAboutZ().x * deltaSeconds * speedFactor;
		m_velocity.y += forwardVector.GetRotated90DegreesAboutZ().y * deltaSeconds * speedFactor;

	}
	if( input->IsKeyDown( 'D' ) )
	{
		m_velocity.x -= forwardVector.GetRotated90DegreesAboutZ().x * deltaSeconds * speedFactor;
		m_velocity.y -= forwardVector.GetRotated90DegreesAboutZ().y * deltaSeconds * speedFactor;
	}

	// Forward and Back
	if( input->IsKeyDown( 'W' ) )
	{
		m_velocity.x += forwardVector.x * deltaSeconds * speedFactor;
		m_velocity.y += forwardVector.y * deltaSeconds * speedFactor;
		m_velocity.z += forwardVector.z * deltaSeconds * speedFactor;
	}
	if( input->IsKeyDown( 'S' ) )
	{
		m_velocity.x -= forwardVector.x * deltaSeconds * speedFactor;
		m_velocity.y -= forwardVector.y * deltaSeconds * speedFactor;
		m_velocity.z -= forwardVector.z * deltaSeconds * speedFactor;
	}

	// Up and Down
	if( input->IsKeyDown( 'Q' ) )
	{
		m_velocity.z += deltaSeconds * speedFactor;
	}
	if( input->IsKeyDown( 'E' ) )
	{
		m_velocity.z -= deltaSeconds * speedFactor;
	}

	// Yaw
	if( input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_yawDegrees -= input->m_cursorState.m_cursorClientDelta.x * 0.075f;
	}

	// Pitch
	if( input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_pitchDegrees += input->m_cursorState.m_cursorClientDelta.y * 0.075f;
		m_orientation.m_pitchDegrees = GetClamped( m_orientation.m_pitchDegrees, -85.f, 85.f );
	}

	// Reset
	if( input->WasKeyJustPressed( 'H' ) )
	{
		m_position = Vec3();
		m_velocity = Vec3();
		m_orientation = EulerAngles();
	}
}

//-----------------------------------------------------------------------------------------------
void Player::CameraControlsController( float deltaSeconds )
{
	XboxController const& controller = g_engine->m_input->m_controllers[ 0 ];
	Vec3 forwardVector = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	float speedFactor = 5.f;

	if( controller.GetButton( XboxButtonID::A ).m_isPressed )
	{
		speedFactor *= 10.f;
	}

	// Yaw
	if( g_engine->m_input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_yawDegrees -= controller.GetRightStick().GetPosition().x * 0.125f;
	}

	// Pitch
	if( g_engine->m_input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_pitchDegrees -= controller.GetRightStick().GetPosition().y * 0.125f;
		m_orientation.m_pitchDegrees = GetClamped( m_orientation.m_pitchDegrees, -85.f, 85.f );
	}

	// Roll
	if( controller.GetLeftTrigger() )
	{
		m_orientation.m_rollDegrees += 90.f * deltaSeconds;
		m_orientation.m_rollDegrees = GetClamped( m_orientation.m_rollDegrees, -45.f, 45.f );
	}
	if( controller.GetRightTrigger() )
	{
		m_orientation.m_rollDegrees -= 90.f * deltaSeconds;
		m_orientation.m_rollDegrees = GetClamped( m_orientation.m_rollDegrees, -45.f, 45.f );
	}

	// Up and Down
	if( controller.GetButton( XboxButtonID::RIGHT_BUMPER ).m_isPressed )
	{
		m_velocity.z += deltaSeconds * speedFactor;
	}
	if( controller.GetButton( XboxButtonID::LEFT_BUMPER ).m_isPressed )
	{
		m_velocity.z -= deltaSeconds * speedFactor;
	}

	// Left and Right
	if( controller.GetLeftStick().GetPosition().x > 0.5f )
	{
		m_velocity.x += forwardVector.GetRotated90DegreesAboutZ().x * deltaSeconds * speedFactor;
		m_velocity.y += forwardVector.GetRotated90DegreesAboutZ().y * deltaSeconds * speedFactor;

	}
	if( controller.GetLeftStick().GetPosition().x < -0.5f )
	{
		m_velocity.x -= forwardVector.GetRotated90DegreesAboutZ().x * deltaSeconds * speedFactor;
		m_velocity.y -= forwardVector.GetRotated90DegreesAboutZ().y * deltaSeconds * speedFactor;
	}

	// Forward and Back
	if( controller.GetLeftStick().GetPosition().y > 0.5f )
	{
		m_velocity.x += forwardVector.x * deltaSeconds * speedFactor;
		m_velocity.y += forwardVector.y * deltaSeconds * speedFactor;
		m_velocity.z += forwardVector.z * deltaSeconds * speedFactor;
	}
	if( controller.GetLeftStick().GetPosition().y < -0.5f ) 
	{
		m_velocity.x -= forwardVector.x * deltaSeconds * speedFactor;
		m_velocity.y -= forwardVector.y * deltaSeconds * speedFactor;
		m_velocity.z -= forwardVector.z * deltaSeconds * speedFactor;
	}

	if( controller.GetButton( XboxButtonID::START ).m_isPressed && ! controller.GetButton( XboxButtonID::START ).m_wasPressedLastFrame )
	{
		m_position = Vec3();
		m_velocity = Vec3();
		m_orientation = EulerAngles();
	}
}

//-----------------------------------------------------------------------------------------------
void Player::RotateCameraAroundPivot( Vec3 const& pivotPoint /*= Vec3()*/ )
{
	InputSystem* input = g_engine->m_input;
	Mat44 transformMatrix;
	Vec3 translationFromPivot = m_position - pivotPoint;
	EulerAngles rotation;

	// Yaw
	if( input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		rotation.m_yawDegrees -= input->m_cursorState.m_cursorClientDelta.x * 0.075f;
	}

	// Pitch
	if( input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_orientation.m_pitchDegrees += input->m_cursorState.m_cursorClientDelta.y * 0.075f;
		m_orientation.m_pitchDegrees = GetClamped( m_orientation.m_pitchDegrees, -85.f, 85.f );
	}


	// Apply rotation
	transformMatrix.AppendZRotation( rotation.m_yawDegrees );
	translationFromPivot = transformMatrix.TransformVectorQuantity3D( translationFromPivot );
	// Translate position
	m_position = m_pivotPoint + translationFromPivot;

	Mat44 lookAtMatrix = Mat44::MakeLookAtTransform( m_position, pivotPoint );
	m_orientation.m_yawDegrees = lookAtMatrix.GetEulerAngles().m_yawDegrees;
}

//-----------------------------------------------------------------------------------------------
Vec3 Player::GetPivotPoint()
{
	Vec3 fwdNormal = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	float height = m_position.z;
	float kValue = fwdNormal.z;
	
	if( fabsf( kValue ) < 0.001f )
	{
		return m_position;
	}

	float distToPivot = height / kValue;
	distToPivot = GetClampedMax( distToPivot, 10.f );
	Vec3 pivotPoint = ( fwdNormal * fabsf( distToPivot ) ) + m_position;

	return pivotPoint;
}

//-----------------------------------------------------------------------------------------------
void Player::PanCamera()
{
	InputSystem* input = g_engine->m_input;
	Mat44 cameraMatrix = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 cameraJBasis = cameraMatrix.GetJBasis3D();
	Vec3 cameraKBasis = cameraMatrix.GetKBasis3D();

	// Pan Left Right
	if( input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_position += cameraJBasis * static_cast<float>( input->m_cursorState.m_cursorClientDelta.x ) * 0.075f;
	}

	// Pan Up Down
	if( input->m_cursorState.m_cursorMode == CursorMode::FPS )
	{
		m_position += cameraKBasis * static_cast<float>( input->m_cursorState.m_cursorClientDelta.y ) * 0.075f;
	}
}

//-----------------------------------------------------------------------------------------------
bool Player::Event_MouseScrolled( EventArgs& args )
{
	if( g_game->m_currentState != GAME_STATE_PLAY )
	{
		return false;
	}
	if( g_engine->m_input->IsKeyDown( KEYCODE_MIDDLE_MOUSE ) )
	{
		return false;
	}
	if( ImGui::IsWindowHovered( ImGuiHoveredFlags_AnyWindow ) )
	{
		return false;
	}

	int scrollValue = args.GetValue( "ScrollValue", 0 );
	scrollValue *= 7;

	Player* player = g_game->m_player;
	Vec3 forwardVector = player->m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	player->m_velocity.x += forwardVector.x * scrollValue;
	player->m_velocity.y += forwardVector.y * scrollValue;
	player->m_velocity.z += forwardVector.z * scrollValue;

	return true;
}