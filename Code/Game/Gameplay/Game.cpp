#include "Game/Gameplay/Game.hpp"
#include "Game/Gameplay/Entities/Player.hpp"
#include "Game/Gameplay/Entities/Prop.hpp"
#include "Game/Framework/App.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/ObjUtils.hpp"
#include "Engine/Core/Timer.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Renderer/SimpleTriangleFont.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/3DAnimation/FbxUtills.hpp"
#include "Engine/3DAnimation/Mesh.hpp"
#include "Engine/3DAnimation/Skeleton.hpp"
#include "Engine/3DAnimation/Model.hpp"
#include "ThirdParty/DearImGui/imgui.h"
#include "Game/Framework/portable-file-dialogs.h"


//-----------------------------------------------------------------------------------------------
Game* g_game = nullptr;
RandomNumberGenerator* g_rng = nullptr;
BitmapFont* g_bitmapFont = nullptr;

//-----------------------------------------------------------------------------------------------
Game::Game()
{
	Startup();
}

//-----------------------------------------------------------------------------------------------
Game::~Game()
{
	delete m_model;
	m_model = nullptr;

	DeleteWindowCBO();
	DeleteBoneCBO();
	DeleteLightCBO();
}

//-----------------------------------------------------------------------------------------------
void Game::Startup()
{
	m_gameClock = new Clock( Clock::GetSystemClock() );

	g_engine->m_input->SetCursorMode( CursorMode::FPS );

	m_worldCamera = new Camera();
	m_screenCamera = new Camera();

	m_worldCamera->SetPerspectiveView( 2.f, 60.f, 0.1f, 5000.f );
	m_worldCamera->SetCameraToRenderTransform( Mat44::DirectXCameraToRenderMatrix );

	m_screenCamera->SetOrthoView( Vec2( 0.f, 0.f ), Vec2( SCREEN_SIZE_X, SCREEN_SIZE_Y ) );

	CreateLightCBO();
	SetLightConstants( g_sunDirection, g_sunColor, g_lights );
	CreateBoneCBO();
	CreateWindowCBO();
	SetWindowConstants();

	g_bitmapFont = g_engine->m_render->CreateOrGetBitmapFont( "Data/Images/SquirrelFixedFont" );
	g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
	g_engine->m_render->CreateOrGetShader( "Data/Shaders/Skinning", VertexType::VERTEX_SKINNED );
	g_engine->m_render->CreateOrGetShader( "Data/Shaders/NoLightSkinning", VertexType::VERTEX_SKINNED );

	g_engine->m_devConsole->PrintCommandsToConsole();
	AddCommandsToDevConsole();
	AddControlsToDevConsole();
	CreateGUIStyle();

	Vec2 worldCenter( WORLD_SIZE_X * 0.5f, WORLD_SIZE_Y * 0.5f );

 	m_player = new Player( Vec3( 400.f, 400.f, 450.f ), EulerAngles( 220.f, 20.f, 0.f ) );
	//m_player = new Player( Vec3( 100.f, 200.f, 75.f ), EulerAngles( 220.f, 20.f, 0.f ) );
	m_worldCamera->SetPosition( m_player->m_position );
	m_worldCamera->SetOrientation( m_player->m_orientation );

	AddDebugObjects();
	//FbxTesting();
}

//-----------------------------------------------------------------------------------------------
void Game::Update()
{
	float deltaSeconds = static_cast<float>( m_gameClock->GetDeltaSeconds() );

	UpdateStates();
	UpdateInput();

	if( m_currentState == GAME_STATE_ATTRACT )
	{
		UpdateAttractMode( deltaSeconds );
		return;
	}

	if( m_currentMode == Mode::VIEW_MODE )
	{
		if( m_showGUI )	{ UpdateViewModeGUI(); }
		UpdateViewMode( deltaSeconds );
	}
	else if( m_currentMode == Mode::POSE_MODE )
	{
		if( m_showGUI ) { UpdatePoseModeGUI(); }
		UpdatePoseMode( deltaSeconds );
	}

	g_engine->m_render->SetPerFrameConstants( m_debugID, m_worldCamera->GetPosition() );
}

//-----------------------------------------------------------------------------------------------
void Game::Render() const
{
	if( m_currentState == GAME_STATE_ATTRACT )
	{
		RenderAttractMode();
		return;
	}

	if( m_currentMode == Mode::VIEW_MODE )
	{
		RenderViewMode();
	}
	else if( m_currentMode == Mode::POSE_MODE )
	{
		RenderPoseMode();
	}

	m_player->Render();
	RenderDebugInfo();

	if( g_engine->m_devConsole->IsOpen() )
	{
		g_engine->m_render->BeginCamera( *m_screenCamera );
		AABB2 screenBounds = AABB2( m_screenCamera->GetOrthoBottomLeft(), m_screenCamera->GetOrthoTopRight() );
		g_engine->m_devConsole->Render( screenBounds );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::Shutdown()
{
	delete m_gameClock;
	m_gameClock = nullptr;

	g_engine->m_devConsole->ClearLog();
}

void Game::UpdateStates()
{
	if( m_currentState != m_nextState )
	{
		if( m_currentState != GAME_STATE_INVALID )
		{

		}
		if( m_nextState == GAME_STATE_PLAY )
		{
			
		}
		if( m_nextState == GAME_STATE_ATTRACT )
		{
			
		}

		m_currentState = m_nextState;
	}
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateAttractMode( [[maybe_unused]] float deltaSeconds )
{
	
}

//-----------------------------------------------------------------------------------------------
void Game::RenderAttractMode() const
{
	g_engine->m_render->BeginCamera( *m_screenCamera );

	// Draw Text
	std::vector<Vertex> textStarshipDropShadowVerts;
	AddVertsForTextTriangles2D( textStarshipDropShadowVerts, "Attract", Vec2( 600.f, 700.f ), 40.f, Rgba8( 255, 0, 0 ) );
	g_engine->m_render->SetModelConstants();
	g_engine->m_render->SetBlendStateIfChanged();
	g_engine->m_render->BindTexture( nullptr );
	g_engine->m_render->DrawVertexArray( (int)textStarshipDropShadowVerts.size(), textStarshipDropShadowVerts.data() );

	std::vector<Vertex> textGoldDropShadowVerts;
	AddVertsForTextTriangles2D( textGoldDropShadowVerts, "Screen", Vec2( 800.f, 700.f ), 40.f, Rgba8( 0, 0, 255 ) );
	g_engine->m_render->SetModelConstants();
	g_engine->m_render->SetBlendStateIfChanged();
	g_engine->m_render->BindTexture( nullptr );
	g_engine->m_render->DrawVertexArray( (int)textGoldDropShadowVerts.size(), textGoldDropShadowVerts.data() );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateViewMode( float deltaSeconds )
{
	m_player->Update( deltaSeconds );

	// Model
	if( m_modelAnimTimer )
	{
		m_modelAnimTimer->DecrementPeriodIfElapsed();
		m_model->EvaluateAnimAtTime( m_modelAnimTimer->GetElaspedTime() );
	}
	else if( m_model && m_model->m_skeleton )
	{
		//m_model->m_skeleton->SetToBindPose();
		m_model->m_skeleton->EvaluateBones();
		m_model->m_skeleton->CreateJointsAndBones( m_jointRadius, m_boneRadius, m_selectedBoneIndex );
	}

	if( m_model && m_model->m_currentAnimation )
	{
		m_model->m_skeleton->CreateJointsAndBones( m_jointRadius, m_boneRadius, m_selectedBoneIndex );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::RenderViewMode() const
{
	g_engine->m_render->BeginCamera( *m_worldCamera );

	g_engine->m_render->BindTexture( nullptr );

	m_grid->Render();

	if( m_model && m_model->m_mesh )
	{
		Shader* skinningShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/Skinning", VertexType::VERTEX_SKINNED );
		Shader* wireframeSkinShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/VertexGeo", VertexType::VERTEX_SKINNED, true );
		//Shader* meshOnlyShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
		//Shader* wireMeshOnlyShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );

		if( m_model->m_skeleton )
		{
			std::vector<Mat44> skinningMatrices = GetSkinningMatrices( m_model->m_skeleton );
			SetBoneConstants( skinningMatrices );
		}

		g_engine->m_render->BindShader( skinningShader );
		if( m_showModel )
		{
			m_model->m_mesh->Render();
		}

		g_engine->m_render->BindShader( wireframeSkinShader );
		if( m_showWireframe )
		{
			m_model->m_mesh->RenderWireframe();
		}

		g_engine->m_render->BindDefaultShader();
	}

	if( m_model && m_showBones && m_model->m_skeleton )
	{
		Shader* blinnPhongShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
		g_engine->m_render->BindShader( blinnPhongShader );
		m_model->m_skeleton->Render();
		g_engine->m_render->BindDefaultShader();
	}

	g_engine->m_render->EndCamera( *m_worldCamera );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateViewModeGUI()
{
	//ImGui::ShowDemoWindow( &m_showGUI );

	ImGui::SetNextWindowSize( ImVec2( 440.f, 1050.f ), ImGuiCond_FirstUseEver );

	ImGuiIO& io = ImGui::GetIO();
	io.FontGlobalScale = 1.2f;
	ImGui::Begin( "Settings", &m_showGUI );

	ImGui::Text( "View Mode" );

	if( ImGui::Button( "Open File" ) )
	{
		auto file = pfd::open_file( "Select a model", ".", { "Fbx Files (.fbx)", "*.fbx", "All Files", "*" } ).result();

		if( !file.empty() )
		{
			delete m_modelAnimTimer;
			m_modelAnimTimer = nullptr;
			delete m_model;
			m_model = nullptr;

			// Fix file path
			std::string fbxModelPath = file[ 0 ];
			std::string relativePath = "Data\\Models\\";
			size_t txtPos = fbxModelPath.find( relativePath );
			if( txtPos != std::string::npos )
			{
				// Shorten to relative path
				fbxModelPath.erase( 0, txtPos );

				// Fix slashes
				std::replace( fbxModelPath.begin(), fbxModelPath.end(), '\\', '/' );
			}
			
			m_model = g_engine->m_render->CreateOrGetModel( fbxModelPath.c_str() );
			//m_model->SetAnimationByIndex( 0 );
			//m_modelAnimTimer = new Timer( m_model->GetCurrentAnimPeriod(), m_gameClock );
			//m_modelAnimTimer->Start();
			if( m_model && m_model->m_skeleton )
			{
				m_model->m_skeleton->SetToBindPose();
				//m_model->m_skeleton->CreateJointsAndBones( m_jointRadius, m_boneRadius, m_selectedBoneIndex );
			}
		}
	}

	if( ImGui::Button( "Pose Mode" ) )
	{
		m_currentMode = Mode::POSE_MODE;
	}

	if( ImGui::CollapsingHeader( "Light Options" ) )
	{
		ImGui::Text( "Sunlight Direction" );
		if( ImGui::SliderFloat( "Sun X Direction", &g_sunDirection.x, -20.f, 20.f ) )
		{
			SetLightConstants( g_sunDirection, g_sunColor, g_lights );
		}
		if( ImGui::SliderFloat( "Sun Y Direction", &g_sunDirection.y, -20.f, 20.f ) )
		{
			SetLightConstants( g_sunDirection, g_sunColor, g_lights );
		}
		if( ImGui::SliderFloat( "Sun Z Direction", &g_sunDirection.z, -20.f, 20.f ) )
		{
			SetLightConstants( g_sunDirection, g_sunColor, g_lights );
		}

		ImGui::Text( "Sunlight Color" );
		float sunColor[ 4 ] = { g_sunColor.x, g_sunColor.y, g_sunColor.z, g_sunColor.w };
		if( ImGui::ColorPicker4( "Sun Color", sunColor ) )
		{
			g_sunColor = Vec4( sunColor[ 0 ], sunColor[ 1 ], sunColor[ 2 ], sunColor[ 3 ] );
			SetLightConstants( g_sunDirection, g_sunColor, g_lights );
		}
	}

	if( ImGui::CollapsingHeader( "Shader Options" ) )
	{
		ImGui::Text( "Debug Shader options" );
		if( ImGui::SliderInt( "Debug int", &m_debugID, 0, 13 ) )
		{
			g_engine->m_render->SetPerFrameConstants( m_debugID, m_worldCamera->GetPosition() );
		}
	}

	if( ImGui::CollapsingHeader( "Model Options", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( m_model )
		{
			std::string modelNameString = "Model Name: " + m_model->GetModelName();
			ImGui::Text( modelNameString.c_str() );
		}

		if( ImGui::RadioButton( "Show Model", m_showModel ) )
		{
			m_showModel = !m_showModel;
		}
		if( ImGui::RadioButton( "Show Bones", m_showBones ) )
		{
			m_showBones = !m_showBones;
		}
		if( ImGui::RadioButton( "Draw Wireframe", m_showWireframe ) )
		{
			m_showWireframe = !m_showWireframe;
		}
	}

	if( ImGui::CollapsingHeader( "Animation Options", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( m_model )
		{
			ImGui::Text( "Switch Animation:" );
			std::string animNameString = "Current Animation: " + m_model->GetCurrentAnimationName(); 
			ImGui::Text( animNameString.c_str() );

			ImGui::SameLine();
			if( ImGui::ArrowButton( "##left", ImGuiDir_Left ) ) 
			{ 
				m_model->SwitchAnimation( m_model->m_animationIndex - 1 );

				delete m_modelAnimTimer;
				m_modelAnimTimer = new Timer( m_model->GetCurrentAnimPeriod(), m_gameClock );
				m_modelAnimTimer->Start();
			}
			float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
			ImGui::SameLine( 0.0f, spacing );
			if( ImGui::ArrowButton( "##right", ImGuiDir_Right ) ) 
			{ 
				m_model->SwitchAnimation( m_model->m_animationIndex + 1 );

				delete m_modelAnimTimer;
				m_modelAnimTimer = new Timer( m_model->GetCurrentAnimPeriod(), m_gameClock );
				m_modelAnimTimer->Start();
			}
		}
	}

	if( ImGui::CollapsingHeader( "Transform Settings", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( m_model )
		{
			Mat44& meshMToWTransform = m_model->m_mesh->m_modelToWorldTransform;
			Mat44& skelMToWTransform = m_model->m_skeleton->m_modelToWorldTransform;

			Vec3 modelTranslation = meshMToWTransform.GetTranslation3D();
			float translationFloats[ 3 ] = { modelTranslation.x, modelTranslation.y, modelTranslation.z };
			if( ImGui::InputFloat3( "Translation", translationFloats ) )
			{
				if( ImGui::IsItemDeactivatedAfterEdit() )
				{
					Vec3 translation( translationFloats[ 0 ], translationFloats[ 1 ], translationFloats[ 2 ] );
					meshMToWTransform.SetTranslation3D( translation );
					skelMToWTransform.SetTranslation3D( translation );
				}
			}

			float rotationFloats[ 3 ] = { m_modelRotation.m_rollDegrees, m_modelRotation.m_pitchDegrees, m_modelRotation.m_yawDegrees };
			if( ImGui::InputFloat3( "Rotation", rotationFloats ) )
			{
				if( ImGui::IsItemDeactivatedAfterEdit() )
				{
					m_modelRotation.m_rollDegrees = rotationFloats[ 0 ];
					m_modelRotation.m_pitchDegrees = rotationFloats[ 1 ];
					m_modelRotation.m_yawDegrees = rotationFloats[ 2 ];

					Mat44 newMatrix;
					EulerAngles newAngles = EulerAngles( m_modelRotation.m_yawDegrees, m_modelRotation.m_pitchDegrees, m_modelRotation.m_rollDegrees );
					newMatrix.AppendRotation( newAngles );

					Vec3 iBasis = newMatrix.GetIBasis3D();
					Vec3 jBasis = newMatrix.GetJBasis3D();
					Vec3 kBasis = newMatrix.GetKBasis3D();

					float xScale = meshMToWTransform.GetIBasis3D().GetLength();
					float yScale = meshMToWTransform.GetJBasis3D().GetLength();
					float zScale = meshMToWTransform.GetKBasis3D().GetLength();

					meshMToWTransform.SetIJK3D( iBasis, jBasis, kBasis );
					meshMToWTransform.AppendScaleNonUniform3D( Vec3( xScale, yScale, zScale ) );

					skelMToWTransform.SetIJK3D( iBasis, jBasis, kBasis );
					skelMToWTransform.AppendScaleNonUniform3D( Vec3( xScale, yScale, zScale ) );
				}
			}

			float xScale = meshMToWTransform.GetIBasis3D().GetLength();
			float yScale = meshMToWTransform.GetJBasis3D().GetLength();
			float zScale = meshMToWTransform.GetKBasis3D().GetLength();
			float scaleFloats[ 3 ] = { xScale, yScale, zScale };
			if( ImGui::InputFloat3( "Scale", scaleFloats ) )
			{
				if( ImGui::IsItemDeactivatedAfterEdit() )
				{
					meshMToWTransform.AppendScaleNonUniform3D( Vec3( 1.f / xScale, 1.f / yScale, 1.f / zScale ) );
					meshMToWTransform.AppendScaleNonUniform3D( Vec3( scaleFloats[ 0 ], scaleFloats[ 1 ], scaleFloats[ 2 ] ) );

					skelMToWTransform.AppendScaleNonUniform3D( Vec3( 1.f / xScale, 1.f / yScale, 1.f / zScale ) );
					skelMToWTransform.AppendScaleNonUniform3D( Vec3( scaleFloats[ 0 ], scaleFloats[ 1 ], scaleFloats[ 2 ] ) );
				}
			}
		}
	}

	//----------------------------------------------------------------------------------------------- MOVE TO POSE MODE
	if( ImGui::CollapsingHeader( "Selection Settings", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( ImGui::RadioButton( "Select Verts", m_selectVerts ) )
		{
			m_selectVerts = !m_selectVerts;

			if( m_selectVerts )
			{
				m_selectBones = !m_selectVerts;
			}
		}
		if( ImGui::RadioButton( "Select Bones", m_selectBones ) )
		{
			m_selectBones = !m_selectBones;

			if( m_selectBones )
			{
				m_selectVerts = !m_selectBones;
			}
		}

		if( m_selectedBone )
		{
			ImGui::Text( "" );
			std::string boneString = "Selected Bone: " + m_selectedBone->m_name;
			ImGui::Text( boneString.c_str() );

			EulerAngles localRotation = m_selectedBone->m_localTransform.GetEulerAngles();
			float rotationFloats[ 3 ] = { localRotation.m_rollDegrees, localRotation.m_pitchDegrees, localRotation.m_yawDegrees };
			if( ImGui::InputFloat3( "Bone Rotation", rotationFloats ) )
			{
				if( ImGui::IsItemDeactivatedAfterEdit() )
				{
					localRotation.m_rollDegrees = rotationFloats[ 0 ];
					localRotation.m_pitchDegrees = rotationFloats[ 1 ];
					localRotation.m_yawDegrees = rotationFloats[ 2 ];

					Mat44 newMatrix;
					//EulerAngles newAngles = EulerAngles( m_modelRotation.m_yawDegrees, m_modelRotation.m_pitchDegrees, m_modelRotation.m_rollDegrees );
					Quaternion newLocalQuat = localRotation.GetAsQuaternion_IFwd_JLeft_KUp();
					newMatrix.AppendRotation( newLocalQuat );

					Vec3 iBasis = newMatrix.GetIBasis3D();
					Vec3 jBasis = newMatrix.GetJBasis3D();
					Vec3 kBasis = newMatrix.GetKBasis3D();

					float xScale = m_selectedBone->m_localTransform.GetIBasis3D().GetLength();
					float yScale = m_selectedBone->m_localTransform.GetJBasis3D().GetLength();
					float zScale = m_selectedBone->m_localTransform.GetKBasis3D().GetLength();
					Vec3 translation = m_selectedBone->m_localTransform.GetTranslation3D();

					newMatrix.SetIJKT3D( iBasis, jBasis, kBasis, translation );
					newMatrix.AppendScaleNonUniform3D( Vec3( xScale, yScale, zScale ) );

					m_selectedBone->m_localTransform = newMatrix;
				}
			}
		}
	}
	//-----------------------------------------------------------------------------------------------

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void Game::UpdatePoseMode( [[maybe_unused]] float deltaSeconds )
{
	
}

//-----------------------------------------------------------------------------------------------
void Game::RenderPoseMode() const
{
	g_engine->m_render->BindTexture( nullptr );

	m_grid->Render();

	if( m_model && m_model->m_mesh )
	{
		Shader* skinningShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/Skinning", VertexType::VERTEX_SKINNED );
		Shader* wireframeSkinShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/NoLightSkinning", VertexType::VERTEX_SKINNED );
		//Shader* skinningShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
		//Shader* wireframeSkinShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );

		std::vector<Mat44> skinningMatrices = GetSkinningMatrices( m_model->m_skeleton );
		SetBoneConstants( skinningMatrices );

		g_engine->m_render->BindShader( skinningShader );
		if( m_showModel )
		{
			m_model->m_mesh->Render();
		}

		g_engine->m_render->BindShader( wireframeSkinShader );
		if( m_showWireframe )
		{
			m_model->m_mesh->RenderWireframe();
		}

		g_engine->m_render->BindDefaultShader();
	}

	if( m_model && m_showBones && m_model->m_skeleton )
	{
		Shader* blinnPhongShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
		g_engine->m_render->BindShader( blinnPhongShader );
		g_engine->m_render->ChangeDepthMode( DepthMode::READ_ONLY_ALWAYS );
		m_model->m_skeleton->Render();
		g_engine->m_render->ChangeDepthMode( DepthMode::READ_WRITE_LESS_EQUAL );
		g_engine->m_render->BindDefaultShader();
	}
}

//-----------------------------------------------------------------------------------------------
void Game::UpdatePoseModeGUI()
{
	ImGui::SetNextWindowSize( ImVec2( 440.f, 820.f ), ImGuiCond_FirstUseEver );

	ImGui::Begin( "Settings", &m_showGUI );

	ImGui::Text( "Pose Mode" );

	if( ImGui::Button( "View Mode" ) )
	{
		m_currentMode = Mode::VIEW_MODE;
	}

	if( ImGui::CollapsingHeader( "Light Options" ) )
	{
		ImGui::Text( "Sunlight Direction" );
		if( ImGui::SliderFloat( "Sun X Direction", &g_sunDirection.x, -20.f, 20.f ) )
		{
			SetLightConstants( g_sunDirection, g_sunColor, g_lights );
		}
		if( ImGui::SliderFloat( "Sun Y Direction", &g_sunDirection.y, -20.f, 20.f ) )
		{
			SetLightConstants( g_sunDirection, g_sunColor, g_lights );
		}
		if( ImGui::SliderFloat( "Sun Z Direction", &g_sunDirection.z, -20.f, 20.f ) )
		{
			SetLightConstants( g_sunDirection, g_sunColor, g_lights );
		}

		ImGui::Text( "Sunlight Color" );
		float sunColor[ 4 ] = { g_sunColor.x, g_sunColor.y, g_sunColor.z, g_sunColor.w };
		if( ImGui::ColorPicker4( "Sun Color", sunColor ) )
		{
			g_sunColor = Vec4( sunColor[ 0 ], sunColor[ 1 ], sunColor[ 2 ], sunColor[ 3 ] );
			SetLightConstants( g_sunDirection, g_sunColor, g_lights );
		}
	}

	if( ImGui::CollapsingHeader( "Skeleton Hierarchy" ) )
	{
		if( m_model && m_model->m_skeleton )
		{
			Bone* rootBone = m_model->m_skeleton->GetRootBone();
			if( rootBone )
			{
				AddBoneNodeGUI( rootBone );
			}
		}
	}

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
SkinnedVertex* Game::GetSelectedVertex()
{
	if( !m_model || !m_model->m_mesh )
	{
		return nullptr;
	}

	int index = -1;
	float smallestDist = FLT_MAX;

	SkinVertexList& verts = m_model->m_mesh->m_vertices;
	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();

	for( unsigned int vertIndex = 0; vertIndex < verts.size(); vertIndex++ )
	{
		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();

		Vec4 camPos = worldToCamera.TransformHomogeneous3D( verts[ vertIndex ].m_position );
		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
		Vec2 screenPos;
		screenPos.x = clipPos.x / clipPos.w;
		screenPos.y = clipPos.y / clipPos.w;
		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;

		float distFromMouse = GetDistanceSquared2D( mousePos, screenPos );
		if( distFromMouse < smallestDist )
		{
			smallestDist = distFromMouse;
			index = vertIndex;
		}
	}

	if( index == -1 )
	{
		return nullptr;
	}

	return &verts[ index ];
}

//-----------------------------------------------------------------------------------------------
int Game::GetSelectedVertexIndex()
{
	int index = -1;
	if( !m_model || !m_model->m_mesh )
	{
		return index;
	}

	float smallestDist = FLT_MAX;

	SkinVertexList& verts = m_model->m_mesh->m_vertices;
	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();

	for( unsigned int vertIndex = 0; vertIndex < verts.size(); vertIndex++ )
	{
		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();

		Vec4 camPos = worldToCamera.TransformHomogeneous3D( verts[ vertIndex ].m_position );
		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
		Vec2 screenPos;
		screenPos.x = clipPos.x / clipPos.w;
		screenPos.y = clipPos.y / clipPos.w;
		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;

		float distFromMouse = GetDistanceSquared2D( mousePos, screenPos );
		if( distFromMouse < smallestDist )
		{
			smallestDist = distFromMouse;
			index = vertIndex;
		}
	}

	return index;
}

//-----------------------------------------------------------------------------------------------
std::vector<int> Game::GetSelectedVertsIndices()
{
	std::vector<int> selectedVerts;

	if( !m_model || !m_model->m_mesh )
	{
		return selectedVerts;
	}

	int index = -1;
	float smallestDist = FLT_MAX;

	SkinVertexList& verts = m_model->m_mesh->m_vertices;
	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();

	// Get the vertex closest to the mouse position
	for( unsigned int vertIndex = 0; vertIndex < verts.size(); vertIndex++ )
	{
		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();

		Vec4 camPos = worldToCamera.TransformHomogeneous3D( verts[ vertIndex ].m_position );
		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
		Vec2 screenPos;
		screenPos.x = clipPos.x / clipPos.w;
		screenPos.y = clipPos.y / clipPos.w;
		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;

		float distFromMouse = GetDistanceSquared2D( mousePos, screenPos );
		if( distFromMouse < smallestDist )
		{
			smallestDist = distFromMouse;
			index = vertIndex;
		}
	}

	if( index == -1 )
	{
		return selectedVerts;
	}

	Vec3 position = verts[ index ].m_position;
	unsigned char jointIndices[ 4 ] = { verts[ index ].m_jointIndices[ 0 ], verts[ index ].m_jointIndices[ 1 ],
										verts[ index ].m_jointIndices[ 2 ], verts[ index ].m_jointIndices[ 3 ]};
	float jointWeights[ 3 ] = { verts[ index ].m_jointWeights[ 0 ], verts[ index ].m_jointWeights[ 1 ],
								  verts[ index ].m_jointWeights[ 2 ] };

	// Get any other vertices that share this position. NOTE: This might be a bad idea but lets see.
	for( unsigned int vertIndex = 0; vertIndex < verts.size(); vertIndex++ )
	{
		SkinnedVertex* vertex = &verts[ vertIndex ];

		bool positionsMatch = ( position == vertex->m_position );

		bool jointIndicesMatch = ( jointIndices[ 0 ] == vertex->m_jointIndices[ 0 ] ) && ( jointIndices[ 1 ] == vertex->m_jointIndices[ 1 ] ) &&
								 ( jointIndices[ 2 ] == vertex->m_jointIndices[ 2 ] ) && ( jointIndices[ 3 ] == vertex->m_jointIndices[ 3 ] );

		bool jointWeightsMatch = ( jointWeights[ 0 ] == vertex->m_jointWeights[ 0 ] ) && ( jointWeights[ 1 ] == vertex->m_jointWeights[ 1 ] ) &&
								 ( jointWeights[ 2 ] == vertex->m_jointWeights[ 2 ] );

		if( positionsMatch && jointIndicesMatch && jointWeightsMatch )
		{
			selectedVerts.push_back( vertIndex );
		}
	}

	return selectedVerts;
}

//-----------------------------------------------------------------------------------------------
Bone* Game::GetSelectedBone()
{
	if( !m_model || !m_model->m_skeleton )
	{
		return nullptr;
	}

	int index = -1;
	float smallestDist = FLT_MAX;

	BoneList& bones = m_model->m_skeleton->m_boneList; 
	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();

	for( unsigned int boneIndex = 0; boneIndex < bones.size(); boneIndex++ )
	{
		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();

		Vec4 camPos = worldToCamera.TransformHomogeneous3D( bones[ boneIndex ]->m_globalTransform.GetTranslation4D() );
		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
		Vec2 screenPos;
		screenPos.x = clipPos.x / clipPos.w;
		screenPos.y = clipPos.y / clipPos.w;
		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;

		float distFromMouse = GetDistanceSquared2D( mousePos, screenPos );
		if( distFromMouse < smallestDist )
		{
			smallestDist = distFromMouse;
			index = boneIndex;
		}
	}

	if( index == -1 )
	{
		return nullptr;
	}

	return bones[ index ];
}

//-----------------------------------------------------------------------------------------------
int Game::GetSelectedBoneIndex()
{
	int index = -1;
	if( !m_model || !m_model->m_skeleton )
	{
		return index;
	}

	float smallestDist = FLT_MAX;

	BoneList& bones = m_model->m_skeleton->m_boneList;
	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();

	for( unsigned int boneIndex = 0; boneIndex < bones.size(); boneIndex++ )
	{
		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();

		Vec4 camPos = worldToCamera.TransformHomogeneous3D( bones[ boneIndex ]->m_globalTransform.GetTranslation4D() );
		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
		Vec2 screenPos;
		screenPos.x = clipPos.x / clipPos.w;
		screenPos.y = clipPos.y / clipPos.w;
		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;

		float distFromMouse = GetDistanceSquared2D( mousePos, screenPos );
		if( distFromMouse < smallestDist )
		{
			smallestDist = distFromMouse;
			index = boneIndex;
		}
	}

	return index;
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateInput()
{
	if( m_currentState != GAME_STATE_PLAY )
	{
		return;
	}

	InputSystem* input = g_engine->m_input;

	if( input->m_cursorState.m_cursorMode == CursorMode::POINTER && input->WasKeyJustPressed( KEYCODE_LEFT_MOUSE ) )
	{
		ImGuiIO& io = ImGui::GetIO();
		io.MouseDown[ 0 ] = input->IsKeyDown( KEYCODE_LEFT_MOUSE );
		if( !( ImGui::IsWindowHovered( ImGuiHoveredFlags_AnyWindow ) || io.WantCaptureMouse ) )
		{
			if( m_selectVerts && m_showWireframe )
			{
				//----------------------------------------------------------------------------------------------- Vertex Selection
				std::vector<int> vertIndices = GetSelectedVertsIndices();

				// If vertIndices is empty, then we did not select a vertex
				if( vertIndices.empty() )
				{
					// If there are vertices currently selected, deselect them
					if( !m_selectedVertIndicies.empty() )
					{
						for( unsigned int i = 0; i < m_selectedVertIndicies.size(); i++ )
						{
							m_model->m_mesh->m_wireframeVerts[ i ].m_color = Rgba8::CYAN;
						}
						m_selectedVertIndicies.clear();
						m_selectedVerticies.clear();
					}
				}
				// Select new vertices
				else
				{
					if( !m_selectedVertIndicies.empty() )
					{
						for( unsigned int i = 0; i < m_selectedVertIndicies.size(); i++ )
						{
							int index = m_selectedVertIndicies[ i ];
							m_model->m_mesh->m_wireframeVerts[ index ].m_color = Rgba8::CYAN;
						}
						m_selectedVertIndicies.clear();
						m_selectedVerticies.clear();
					}

					for( unsigned int i = 0; i < vertIndices.size(); i++ )
					{
						int index = vertIndices[ i ];
						m_model->m_mesh->m_wireframeVerts[ index ].m_color = Rgba8::ORANGE;
						m_selectedVertIndicies.push_back( index );
						m_selectedVerticies.push_back( &m_model->m_mesh->m_vertices[ index ] );
					}
				}
			}

			//----------------------------------------------------------------------------------------------- Bone Selection
			if( m_selectBones && m_showBones )
			{
				int boneIndex = GetSelectedBoneIndex();
				if( boneIndex == -1 )
				{
					if( m_selectedBoneIndex != -1 )
					{
						m_selectedBoneIndex = -1;
						m_selectedBone = nullptr;
					}
				}
				else
				{
					m_selectedBone = m_model->m_skeleton->m_boneList[ boneIndex ];
					m_selectedBoneIndex = boneIndex;
				}
			}
		}
	}

	if( input->WasKeyJustPressed( KEYCODE_F1 ) )
	{
		m_showGUI = !m_showGUI;
	}

	if( g_engine->m_input->WasKeyJustPressed( '7' ) )
	{
		AABB2 textBox = AABB2( 1.f, 770.f, 800.f, 785.f );
		std::string text = Stringf( "Camera Orientation: %.2f, %.2f, %.2f", m_worldCamera->GetOrientation().m_rollDegrees, m_worldCamera->GetOrientation().m_pitchDegrees, m_worldCamera->GetOrientation().m_yawDegrees );
		DebugAddScreenText( text, textBox, 15.f, Vec2( 0.f, 1.f ), 5.f );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::AddDebugObjects()
{
	// Grid
	m_grid = new Prop( Vec3(), EulerAngles() );
	CreateGrid();

	// World Basis
	//DebugAddWorldBasis( Mat44(), -1.f );

	// X axis text
	Mat44 xMatrix = Mat44();
	xMatrix.AppendTranslation3D( Vec3( 9.f, 0.f, 1.f ) );
	xMatrix.AppendZRotation( -270.f );
	std::string xAxisText = "forward - x";
	DebugAddWorldText( xAxisText, xMatrix, 1.f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::RED, Rgba8::RED );

	// Y axis text
	Mat44 yMatrix = Mat44();
	yMatrix.AppendTranslation3D( Vec3( 0.f, 8.f, 1.f ) );
	//yMatrix.AppendZRotation( 180.f );
	std::string yAxisText = "y - left ";
	DebugAddWorldText( yAxisText, yMatrix, 1.f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::GREEN, Rgba8::GREEN );

	// Z axis text
	Mat44 zMatrix = Mat44();
	zMatrix.AppendTranslation3D( Vec3( 0.f, -1.f, 6.f ) );
	zMatrix.AppendXRotation( 270.f );
	//zMatrix.AppendYRotation( 180.f );
	std::string zAxisText = "up - z";
	DebugAddWorldText( zAxisText, zMatrix, 1.f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::BLUE, Rgba8::BLUE );
}

//-----------------------------------------------------------------------------------------------
void Game::AddCommandsToDevConsole()
{

}

//-----------------------------------------------------------------------------------------------
void Game::AddControlsToDevConsole()
{
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MAJOR, "Controls:" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Yaw and Pitch: Mouse, Right Stick" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Roll: Q/E, Left/Right Trigger" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Move left and right: A/D, Left Stick" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Move forward and back: W/S, Left Stick" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Move up and down: C/Z, Left/Right Shoulder" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Reset position and orientation: H, Start" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Increase speed: Shift, A button" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Pause: P" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Step Frame: O" );
	g_engine->m_devConsole->AddLine( DevConsole::INFO_MINOR, " Slow motion: T" );
}

//-----------------------------------------------------------------------------------------------
void Game::CreateGUIStyle()
{
	// Credit: https://github.com/ocornut/imgui/issues/707#issuecomment-4107169777
	ImGui::StyleColorsDark();

	ImGuiStyle& style = ImGui::GetStyle();
	ImVec4* colors = style.Colors;

	// --- 1. Sizing and Spacing ---
	style.WindowPadding = ImVec2( 10.0f, 10.0f );
	style.FramePadding = ImVec2( 6.0f, 4.0f );
	style.ItemSpacing = ImVec2( 8.0f, 4.0f );
	style.ScrollbarSize = 14.0f;
	style.GrabMinSize = 12.0f;

	// --- 2. Borders & Rounding ---
	style.WindowRounding = 2.0f;
	style.FrameRounding = 2.0f;
	style.PopupRounding = 2.0f;
	style.ScrollbarRounding = 2.0f;
	style.GrabRounding = 2.0f;
	style.TabRounding = 2.0f;

	style.WindowBorderSize = 1.0f;
	style.FrameBorderSize = 1.0f;
	style.PopupBorderSize = 1.0f;

	// Credit: https://github.com/ocornut/imgui/issues/707#issuecomment-622934113
	colors[ ImGuiCol_Text ] = ImVec4( 0.92f, 0.92f, 0.92f, 1.00f );
	colors[ ImGuiCol_TextDisabled ] = ImVec4( 0.44f, 0.44f, 0.44f, 1.00f );
	colors[ ImGuiCol_WindowBg ] = ImVec4( 0.06f, 0.06f, 0.06f, 1.00f );
	colors[ ImGuiCol_ChildBg ] = ImVec4( 0.00f, 0.00f, 0.00f, 0.00f );
	colors[ ImGuiCol_PopupBg ] = ImVec4( 0.08f, 0.08f, 0.08f, 0.94f );
	colors[ ImGuiCol_Border ] = ImVec4( 0.2f, 0.6f, 0.8f, 1.00f );
	colors[ ImGuiCol_BorderShadow ] = ImVec4( 0.00f, 0.00f, 0.00f, 0.00f );
	colors[ ImGuiCol_FrameBg ] = ImVec4( 0.11f, 0.11f, 0.11f, 1.00f );
	colors[ ImGuiCol_FrameBgHovered ] = ImVec4( 0.2f, 0.6f, 0.8f, 1.00f );
	colors[ ImGuiCol_FrameBgActive ] = ImVec4( 0.17f, 0.46f, 0.6f, 1.00f );
	colors[ ImGuiCol_TitleBg ] = ImVec4( 0.2f, 0.6f, 0.8f, 1.00f );
	colors[ ImGuiCol_TitleBgActive ] = ImVec4( 0.25f, 0.74f, 0.99f, 1.00f );
	colors[ ImGuiCol_TitleBgCollapsed ] = ImVec4( 0.00f, 0.00f, 0.00f, 0.51f );
	colors[ ImGuiCol_MenuBarBg ] = ImVec4( 0.11f, 0.11f, 0.11f, 1.00f );
	colors[ ImGuiCol_ScrollbarBg ] = ImVec4( 0.06f, 0.06f, 0.06f, 0.53f );
	colors[ ImGuiCol_ScrollbarGrab ] = ImVec4( 0.21f, 0.21f, 0.21f, 1.00f );
	colors[ ImGuiCol_ScrollbarGrabHovered ] = ImVec4( 0.47f, 0.47f, 0.47f, 1.00f );
	colors[ ImGuiCol_ScrollbarGrabActive ] = ImVec4( 0.81f, 0.83f, 0.81f, 1.00f );
	colors[ ImGuiCol_CheckMark ] = ImVec4( 0.17f, 0.46f, 0.6f, 1.00f );
	colors[ ImGuiCol_SliderGrab ] = ImVec4( 0.25f, 0.74f, 0.99f, 1.00f );
	colors[ ImGuiCol_SliderGrabActive ] = ImVec4( 0.25f, 0.74f, 0.99f, 1.00f );
	colors[ ImGuiCol_Button ] = ImVec4( 0.2f, 0.6f, 0.8f, 1.00f );
	colors[ ImGuiCol_ButtonHovered ] = ImVec4( 0.25f, 0.74f, 0.99f, 1.00f );
	colors[ ImGuiCol_ButtonActive ] = ImVec4( 0.17f, 0.46f, 0.6f, 1.00f );
	colors[ ImGuiCol_Header ] = ImVec4( 0.2f, 0.6f, 0.8f, 1.00f );
	colors[ ImGuiCol_HeaderHovered ] = ImVec4( 0.25f, 0.74f, 0.99f, 1.00f );
	colors[ ImGuiCol_HeaderActive ] = ImVec4( 0.17f, 0.46f, 0.6f, 1.00f );
	colors[ ImGuiCol_Separator ] = ImVec4( 0.21f, 0.21f, 0.21f, 1.00f );
	colors[ ImGuiCol_SeparatorHovered ] = ImVec4( 0.25f, 0.74f, 0.99f, 1.00f );
	colors[ ImGuiCol_SeparatorActive ] = ImVec4( 0.17f, 0.46f, 0.6f, 1.00f );
	colors[ ImGuiCol_ResizeGrip ] = ImVec4( 0.21f, 0.21f, 0.21f, 1.00f );
	colors[ ImGuiCol_ResizeGripHovered ] = ImVec4( 0.25f, 0.74f, 0.99f, 1.00f );
	colors[ ImGuiCol_ResizeGripActive ] = ImVec4( 0.17f, 0.46f, 0.6f, 1.00f );
	colors[ ImGuiCol_Tab ] = ImVec4( 0.2f, 0.6f, 0.8f, 1.00f );
	colors[ ImGuiCol_TabHovered ] = ImVec4( 0.25f, 0.74f, 0.99f, 1.00f );
	colors[ ImGuiCol_TabActive ] = ImVec4( 0.17f, 0.46f, 0.6f, 1.00f );
	colors[ ImGuiCol_TabUnfocused ] = ImVec4( 0.07f, 0.10f, 0.15f, 0.97f );
	colors[ ImGuiCol_TabUnfocusedActive ] = ImVec4( 0.14f, 0.26f, 0.42f, 1.00f );
	colors[ ImGuiCol_PlotLines ] = ImVec4( 0.61f, 0.61f, 0.61f, 1.00f );
	colors[ ImGuiCol_PlotLinesHovered ] = ImVec4( 1.00f, 0.43f, 0.35f, 1.00f );
	colors[ ImGuiCol_PlotHistogram ] = ImVec4( 0.90f, 0.70f, 0.00f, 1.00f );
	colors[ ImGuiCol_PlotHistogramHovered ] = ImVec4( 1.00f, 0.60f, 0.00f, 1.00f );
	colors[ ImGuiCol_TextSelectedBg ] = ImVec4( 0.26f, 0.59f, 0.98f, 0.35f );
	colors[ ImGuiCol_DragDropTarget ] = ImVec4( 1.00f, 1.00f, 0.00f, 0.90f );
	colors[ ImGuiCol_NavHighlight ] = ImVec4( 0.26f, 0.59f, 0.98f, 1.00f );
	colors[ ImGuiCol_NavWindowingHighlight ] = ImVec4( 1.00f, 1.00f, 1.00f, 0.70f );
	colors[ ImGuiCol_NavWindowingDimBg ] = ImVec4( 0.80f, 0.80f, 0.80f, 0.20f );
	colors[ ImGuiCol_ModalWindowDimBg ] = ImVec4( 0.80f, 0.80f, 0.80f, 0.35f );
}

//-----------------------------------------------------------------------------------------------
void Game::AddBoneNodeGUI( Bone* boneNode )
{
	ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_None;
	if( boneNode->m_childBones.empty() )
	{
		flags |= ImGuiTreeNodeFlags_Leaf;
	}

	bool isOpen = ImGui::TreeNodeEx( boneNode->m_name.c_str(), flags );
	if( isOpen )
	{
		for( Bone* childBone : boneNode->m_childBones )
		{
			AddBoneNodeGUI( childBone );
		}

		ImGui::TreePop();
	}
}

//-----------------------------------------------------------------------------------------------
void Game::RenderDebugInfo() const
{
	// UI
	AABB2 positionBox = AABB2( 1.f, 784.f, 800.f, 799.f );
	std::string positionText = Stringf( "Position: %.2f, %.2f, %.2f", m_player->m_position.x, m_player->m_position.y, m_player->m_position.z );
	DebugAddScreenText( positionText, positionBox, 15.f, Vec2( 0.f, 1.f ), 0.f );

	AABB2 timeBox = AABB2( 800.f, 784.f, 1599.f, 799.f );
	float totalSeconds = static_cast<float>( Clock::GetSystemClock().GetTotalSeconds() );
	float framesPerSecond = static_cast<float>( Clock::GetSystemClock().GetFrameCount() ) / totalSeconds;
	float timeScale = static_cast<float>( Clock::GetSystemClock().GetTimeScale() );
	std::string timeText = Stringf( "Time: %.2f FPS: %.1f Scale: %.2f", totalSeconds, framesPerSecond, timeScale );
	DebugAddScreenText( timeText, timeBox, 15.f, Vec2( 1.f, 0.f ), 0.f );

	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();
	AABB2 mouseBox = AABB2( 1.f, 764.f, 800.f, 779.f );
	std::string mousePosText = Stringf( "Mouse Position: U = %.2f, V = %.2f", mousePos.x, mousePos.y );
	DebugAddScreenText( mousePosText, mouseBox, 15.f, Vec2( 0.f, 1.f ), 0.f );

	if( !m_selectedVerticies.empty() )
	{
		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();

		Vec4 camPos = worldToCamera.TransformHomogeneous3D( m_selectedVerticies[ 0 ]->m_position);
		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
		Vec2 screenPos;
		screenPos.x = clipPos.x / clipPos.w;
		screenPos.y = clipPos.y / clipPos.w;
		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;

		AABB2 vertBox = AABB2( 800.f, 764.f, 1600.f, 779.f );
		std::string vertText = Stringf( "Mouse Position: U = %.2f, V = %.2f", screenPos.x, screenPos.y );
		DebugAddScreenText( vertText, vertBox, 15.f, Vec2( 1.f, 0.f ), 0.f );
	}
}

//-----------------------------------------------------------------------------------------------
void Game::CreateGrid()
{
	// X Lines
	float yPos = -10000.f;
	for( int i = 0; i < 200; i++ )
	{
		if( yPos == 0.f )
		{
			AABB3 bounds = AABB3( -10000.f, -1.f, -2.f, 10000.f, 1.f, 0.f );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8::RED );
		}
		else if( fmodf( yPos, 5.f ) == 0.f )
		{
			AABB3 bounds = AABB3( -10000.f, -0.5f, -1.f, 10000.f, 0.5f, 0.f );
			bounds.Translate( Vec3( 0.f, yPos, 0.f ) );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8( 150, 0, 0 ) );
		}
		else
		{
			AABB3 bounds = AABB3( -10000.f, -0.25f, -0.5f, 10000.f, 0.25f, 0.f );
			bounds.Translate( Vec3( 0.f, yPos, 0.f ) );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8::DARK_GREY );
		}
		
		yPos += 100.f;
	}

	// Green Lines
	float xPos = -10000.f;
	for( int j = 0; j < 200; j++ )
	{
		if( xPos == 0.f )
		{
			AABB3 bounds = AABB3( -1.f, -10000.f, -2.f, 1.f, 10000.f, 0.f );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8::GREEN );
		}
		else if( fmodf( xPos, 5.f ) == 0.f )
		{
			AABB3 bounds = AABB3(-0.5f, -10000.f, -1.f, 0.5f, 10000.f, 0.f );
			bounds.Translate( Vec3( xPos, 0.f, 0.f ) );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8( 0, 150, 0 ) );
		}
		else
		{
			AABB3 bounds = AABB3( -0.25f, -10000.f, -0.5f, 0.25f, 10000.f, 0.f );
			bounds.Translate( Vec3( xPos, 0.f, 0.f ) );
			AddVertsForCube( m_grid->m_vertexes, bounds, Rgba8::DARK_GREY );
		}

		xPos += 100.f;
	}

	Mat44 translationMatrix;
	translationMatrix.AppendTranslation3D( Vec3( 0.f, 0.f, -0.1f ) );
	TransformVertexArray3D( m_grid->m_vertexes, translationMatrix );
}

//-----------------------------------------------------------------------------------------------
void Game::FbxTesting()
{
	//----------------------------------------------------------------------------------------------- UAL
	//m_model = g_engine->m_render->CreateOrGetModel( "Data/Models/UAL1_Standard.fbx" );
	//m_model->m_mesh->m_modelToWorldTransform.AppendZRotation( 90.f );
	//m_model->m_skeleton->m_modelToWorldTransform.AppendZRotation( 90.f );
	//m_model->SetAnimationByName( "Armature|Death01" );
	//m_modelAnimTimer = new Timer( m_model->GetCurrentAnimPeriod(), m_gameClock );
	//m_modelAnimTimer->Start();

	//----------------------------------------------------------------------------------------------- Luigi	
	/*m_model = g_engine->m_render->CreateOrGetModel( "Data/Models/Luigi.fbx" );
	m_model->m_mesh->m_modelToWorldTransform.AppendXRotation( 90.f );
	m_model->m_mesh->m_modelToWorldTransform.AppendYRotation( 90.f );
	m_model->m_mesh->m_modelToWorldTransform.AppendScaleUniform3D( 0.02f );
	GenerateTangentsFromUVs( m_model->m_mesh->m_vertices, m_model->m_mesh->m_indices );*/
	
	//m_skel = g_engine->m_render->CreateOrGetFbxSkel( "Data/Models/Luigi.fbx" );
	//m_model->m_skeleton->m_modelToWorldTransform = m_model->m_mesh->m_modelToWorldTransform;
	
	//m_model->m_skeleton->CreateJointsAndBones();

	//----------------------------------------------------------------------------------------------- Elphelt
	//m_model = g_engine->m_render->CreateOrGetModel( "Data/Models/ElpheltBody.fbx" );
	//m_model->m_mesh->m_modelToWorldTransform.AppendScaleUniform3D( 0.02f );
	//m_model->m_mesh->m_modelToWorldTransform.AppendZRotation( 90.f );
	//
	//Mat44 scaleMatrix;
	//scaleMatrix.AppendScaleUniform3D( 0.01f );
	//scaleMatrix.AppendYRotation( 90.f );
	//m_model->m_skeleton->m_modelToWorldTransform = m_model->m_mesh->m_modelToWorldTransform;
	//m_model->m_skeleton->m_modelToWorldTransform.Append( scaleMatrix );
	//m_model->m_skeleton->CreateJointsAndBones();
	////ExportModelDataToFile( m_model, "Data/TextFiles/ElpheltBody.model" );
	//
	//m_model->SetAnimationByName( "ready_body01" );
	//m_modelAnimTimer = new Timer( m_model->GetCurrentAnimPeriod(), m_gameClock );
	//m_modelAnimTimer->Start();

	//----------------------------------------------------------------------------------------------- Animated Human
	//std::string fbxModelPath = "Data/Models/AnimatedHuman.fbx";
	//m_model = g_engine->m_render->CreateOrGetModel( fbxModelPath.c_str() );
	//
	//if( m_model->m_mesh->m_modelToWorldTransform == Mat44() )
	//{
	//	m_model->m_mesh->m_modelToWorldTransform.AppendZRotation( 90.f );
	//	m_model->m_mesh->m_modelToWorldTransform.AppendXRotation( 90.f );
	//	m_model->m_mesh->m_modelToWorldTransform.AppendScaleUniform3D( 0.4f );
	//
	//	m_model->m_skeleton->m_modelToWorldTransform.AppendYRotation( 90.f );
	//	m_model->m_skeleton->m_modelToWorldTransform.AppendZRotation( 90.f );
	//	m_model->m_skeleton->m_modelToWorldTransform.AppendScaleUniform3D( 0.4f );
	//
	//	// Uncomment this if no animation is being set
	//	//m_model->m_mesh->m_modelToWorldTransform.AppendScaleUniform3D( 0.015f );
	//	//m_model->m_skeleton->m_modelToWorldTransform.AppendScaleUniform3D( 0.015f );
	//	//m_model->m_skeleton->CreateJointsAndBones();
	//
	//	m_model->m_mesh->SetTexture( "Data/Images/NakedDarkSkin.png" );
	//	ExportModelDataToFile( m_model, "Data/TextFiles/AnimatedHuman.model" );
	//}
	//
	//m_model->m_mesh->SetTexture( "Data/Images/NakedDarkSkin.png" );
	//m_model->SetAnimationByName( "Death" );
	//m_modelAnimTimer = new Timer( m_model->GetCurrentAnimPeriod(), m_gameClock );
	//m_modelAnimTimer->Start();
	//m_jointRadius = 0.05f;
	//m_boneRadius = 0.01f;

	//----------------------------------------------------------------------------------------------- Animated Woman
	std::string fbxModelPath = "Data/Models/AnimatedWoman.fbx";
	m_model = g_engine->m_render->CreateOrGetModel( fbxModelPath.c_str() );
	
	//m_model->m_mesh->m_modelToWorldTransform.AppendZRotation( 90.f );
	//m_model->m_mesh->m_modelToWorldTransform.AppendScaleUniform3D( 0.4f );
	//
	//m_model->m_skeleton->m_modelToWorldTransform.AppendZRotation( 90.f );
	//m_model->m_skeleton->m_modelToWorldTransform.AppendScaleUniform3D( 0.4f );
	//
	//m_model->m_mesh->m_modelToWorldTransform.AppendScaleUniform3D( 0.015f );
	//m_model->m_skeleton->m_modelToWorldTransform.AppendScaleUniform3D( 0.015f );
	
	m_model->m_mesh->SetTexture( "Data/Images/DarkSkin1.png" );
	
	m_model->SetAnimationByName( "Armature|Death" );
	m_modelAnimTimer = new Timer( m_model->GetCurrentAnimPeriod(), m_gameClock );
	m_modelAnimTimer->Start();
}