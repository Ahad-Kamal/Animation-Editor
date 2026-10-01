#include "Game/Modes/PoseMode.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/3DAnimation/Model.hpp"
#include "ThirdParty/DearImGui/imgui.h"


//-----------------------------------------------------------------------------------------------
void PoseMode::Update( [[maybe_unused]] float deltaSeconds )
{
	Model* model = g_game->m_model;

	if( model && model->m_skeleton )
	{
		//m_model->m_skeleton->SetToBindPose();
		model->m_skeleton->EvaluateBones();
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius, g_game->m_selectedBoneIndex );
	}
}

//-----------------------------------------------------------------------------------------------
void PoseMode::Render() const
{
	Model* model = g_game->m_model;

	if( model && model->m_mesh )
	{
		Shader* skinningShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/Skinning", VertexType::VERTEX_SKINNED );
		Shader* wireframeSkinShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/NoLightSkinning", VertexType::VERTEX_SKINNED );

		std::vector<Mat44> skinningMatrices = GetSkinningMatrices( model->m_skeleton );
		SetBoneConstants( skinningMatrices );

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
		g_engine->m_render->ChangeDepthMode( DepthMode::READ_ONLY_ALWAYS );
		model->m_skeleton->Render();
		g_engine->m_render->ChangeDepthMode( DepthMode::READ_WRITE_LESS_EQUAL );
		g_engine->m_render->BindDefaultShader();
	}
}

//-----------------------------------------------------------------------------------------------
void PoseMode::UpdateGUI()
{
	Model* model = g_game->m_model;

	ImGui::SetNextWindowSize( ImVec2( 440.f, 820.f ), ImGuiCond_FirstUseEver );
	ImGui::Begin( "Settings", &g_game->m_showGUI );
	ImGui::Text( "Pose Mode" );

	if( ImGui::Button( "View Mode" ) )
	{
		g_game->m_currentMode = Mode::VIEW_MODE;
	}

	if( ImGui::CollapsingHeader( "Skeleton Hierarchy" ) )
	{
		if( model && model->m_skeleton )
		{
			Bone* rootBone = model->m_skeleton->GetRootBone();
			if( rootBone )
			{
				g_game->AddBoneNodeGUI( rootBone );
			}
		}
	}

	ImGui::End();
}