#include "Game/Modes/ViewMode.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Timer.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/3DAnimation/Model.hpp"
#include "ThirdParty/DearImGui/imgui.h"
#include "Game/Framework/portable-file-dialogs.h"

//-----------------------------------------------------------------------------------------------
void ViewMode::Update( [[maybe_unused]] float deltaSeconds )
{
	Model* model = g_game->m_model;
	Timer* modelAnimTimer = g_game->m_modelAnimTimer;

	// Model
	//----------------------------------------------------------------------------------------------- MOVE TO ANIM MODE
	if( modelAnimTimer )
	{
		modelAnimTimer->DecrementPeriodIfElapsed();
		model->EvaluateAnimAtTime( modelAnimTimer->GetElaspedTime() );
	}
	//-----------------------------------------------------------------------------------------------
	
	if( model && model->m_skeleton )
	{
		//m_model->m_skeleton->SetToBindPose();
		model->m_skeleton->EvaluateBones();
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius, g_game->m_selectedBoneIndex );
	}

	//----------------------------------------------------------------------------------------------- MOVE TO ANIM MODE
	if( model && model->m_currentAnimation )
	{
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius, g_game->m_selectedBoneIndex );
	}
	//-----------------------------------------------------------------------------------------------
}

//-----------------------------------------------------------------------------------------------
void ViewMode::Render() const
{
	Model* model = g_game->m_model;

	if( model && model->m_mesh )
	{
		Shader* skinningShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/Skinning", VertexType::VERTEX_SKINNED );
		Shader* wireframeSkinShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/VertexGeo", VertexType::VERTEX_SKINNED, true );

		if( model->m_skeleton )
		{
			std::vector<Mat44> skinningMatrices = GetSkinningMatrices( model->m_skeleton );
			SetBoneConstants( skinningMatrices );
		}

		g_engine->m_render->BindShader( skinningShader );
		if( g_game->m_showModel )
		{
			model->m_mesh->Render();
		}

		g_engine->m_render->BindShader( wireframeSkinShader );
		if( g_game->m_showWireframe )
		{
			model->m_mesh->RenderWireframe();
		}

		g_engine->m_render->BindDefaultShader();
	}

	if( model && g_game->m_showBones && model->m_skeleton )
	{
		Shader* blinnPhongShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/BlinnPhong", VertexType::VERTEX_PCUTBN );
		g_engine->m_render->BindShader( blinnPhongShader );
		model->m_skeleton->Render();
		g_engine->m_render->BindDefaultShader();
	}
}

//-----------------------------------------------------------------------------------------------
void ViewMode::UpdateGUI()
{
	Model* model = g_game->m_model;	

	ImGui::SetNextWindowSize( ImVec2( 440.f, 1050.f ), ImGuiCond_FirstUseEver );

	ImGuiIO& io = ImGui::GetIO();
	io.FontGlobalScale = 1.2f;
	ImGui::Begin( "Settings", &g_game->m_showGUI );

	ImGui::Text( "View Mode" );

	if( ImGui::Button( "Open File" ) )
	{
		g_game->LoadModel();
	}

	if( ImGui::Button( "Pose Mode" ) )
	{
		g_game->m_currentMode = Mode::POSE_MODE;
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
		if( ImGui::SliderInt( "Debug int", &g_game->m_debugID, 0, 13 ) )
		{
			g_engine->m_render->SetPerFrameConstants( g_game->m_debugID, g_game->m_worldCamera->GetPosition() );
		}
	}

	if( ImGui::CollapsingHeader( "Model Options", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( model )
		{
			std::string modelNameString = "Model Name: " + model->GetModelName();
			ImGui::Text( modelNameString.c_str() );
		}

		if( ImGui::RadioButton( "Show Model", g_game->m_showModel ) )
		{
			g_game->m_showModel = !g_game->m_showModel;
		}
		if( ImGui::RadioButton( "Show Bones", g_game->m_showBones ) )
		{
			g_game->m_showBones = !g_game->m_showBones;
		}
		if( ImGui::RadioButton( "Draw Wireframe", g_game->m_showWireframe ) )
		{
			g_game->m_showWireframe = !g_game->m_showWireframe;
		}
	}

	//----------------------------------------------------------------------------------------------- MOVE TO ANIM MODE
	if( ImGui::CollapsingHeader( "Animation Options", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( model )
		{
			ImGui::Text( "Switch Animation:" );
			std::string animNameString = "Current Animation: " + model->GetCurrentAnimationName();
			ImGui::Text( animNameString.c_str() );

			ImGui::SameLine();
			if( ImGui::ArrowButton( "##left", ImGuiDir_Left ) )
			{
				model->SwitchAnimation( model->m_animationIndex - 1 );

				delete g_game->m_modelAnimTimer;
				g_game->m_modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
				g_game->m_modelAnimTimer->Start();
			}
			float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
			ImGui::SameLine( 0.0f, spacing );
			if( ImGui::ArrowButton( "##right", ImGuiDir_Right ) )
			{
				model->SwitchAnimation( model->m_animationIndex + 1 );

				delete g_game->m_modelAnimTimer;
				g_game->m_modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
				g_game->m_modelAnimTimer->Start();
			}
		}
	}
	//-----------------------------------------------------------------------------------------------

	if( ImGui::CollapsingHeader( "Transform Settings", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( model )
		{
			Mat44& meshMToWTransform = model->m_mesh->m_modelToWorldTransform;
			Mat44& skelMToWTransform = model->m_skeleton->m_modelToWorldTransform;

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

			EulerAngles modelRotation =  g_game->m_modelRotation;
			float rotationFloats[ 3 ] = { modelRotation.m_rollDegrees, modelRotation.m_pitchDegrees, modelRotation.m_yawDegrees };
			if( ImGui::InputFloat3( "Rotation", rotationFloats ) )
			{
				if( ImGui::IsItemDeactivatedAfterEdit() )
				{
					modelRotation.m_rollDegrees = rotationFloats[ 0 ];
					modelRotation.m_pitchDegrees = rotationFloats[ 1 ];
					modelRotation.m_yawDegrees = rotationFloats[ 2 ];

					Mat44 newMatrix;
					EulerAngles newAngles = EulerAngles( modelRotation.m_yawDegrees, modelRotation.m_pitchDegrees, modelRotation.m_rollDegrees );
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
		if( ImGui::RadioButton( "Select Verts", g_game->m_selectVerts ) )
		{
			g_game->m_selectVerts = !g_game->m_selectVerts;

			if( g_game->m_selectVerts )
			{
				g_game->m_selectBones = !g_game->m_selectVerts;
			}
		}
		if( ImGui::RadioButton( "Select Bones", g_game->m_selectBones ) )
		{
			g_game->m_selectBones = !g_game->m_selectBones;

			if( g_game->m_selectBones )
			{
				g_game->m_selectVerts = !g_game->m_selectBones;
			}
		}

		Bone* selectedBone = g_game->m_selectedBone;
		if( selectedBone )
		{
			ImGui::Text( "" );
			std::string boneString = "Selected Bone: " + selectedBone->m_name;
			ImGui::Text( boneString.c_str() );

			EulerAngles localRotation = selectedBone->m_localTransform.GetEulerAngles();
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

					float xScale = selectedBone->m_localTransform.GetIBasis3D().GetLength();
					float yScale = selectedBone->m_localTransform.GetJBasis3D().GetLength();
					float zScale = selectedBone->m_localTransform.GetKBasis3D().GetLength();
					Vec3 translation = selectedBone->m_localTransform.GetTranslation3D();

					newMatrix.SetIJKT3D( iBasis, jBasis, kBasis, translation );
					newMatrix.AppendScaleNonUniform3D( Vec3( xScale, yScale, zScale ) );

					selectedBone->m_localTransform = newMatrix;
				}
			}
		}
	}
	//-----------------------------------------------------------------------------------------------

	ImGui::End();
}