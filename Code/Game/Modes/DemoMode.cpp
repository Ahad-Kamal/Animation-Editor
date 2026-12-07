#include "Game/Modes/DemoMode.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Framework/portable-file-dialogs.h"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/3DAnimation/Model.hpp"
#include "Engine/Core/Timer.hpp"


//-----------------------------------------------------------------------------------------------
void DemoMode::Update( float deltaSeconds )
{
	if( m_mode == Mode::VIEW_MODE )
	{
		g_game->UpdateViewMode( deltaSeconds );
	}
}

//-----------------------------------------------------------------------------------------------
void DemoMode::Render() const
{
	if( m_mode == Mode::VIEW_MODE )
	{
		g_game->RenderViewMode();
	}
}

//-----------------------------------------------------------------------------------------------
void DemoMode::UpdateGUI()
{
	Model* model = g_game->m_model;

	ImGui::SetNextWindowSize( ImVec2( 440.f, 1050.f ), ImGuiCond_FirstUseEver );

	ImGuiIO& io = ImGui::GetIO();
	io.FontGlobalScale = 1.2f;
	ImGui::Begin( "Settings", &g_game->m_showGUI );

	ImGui::Text( "Demo Mode" );
	ImGui::Text( "" );

	//---------------------------------------
	if( ImGui::Button( "Load Model" ) )
	{
		DemoLoadModel();
	}

	//---------------------------------------
	if( ImGui::Button( "Create Skeletal Animation" ) )
	{
		DemoMakeSkeletalAnimation();
	}

	//---------------------------------------
	if( ImGui::Button( "Create Vertex Animation" ) )
	{
		DemoMakeVertexAnimation();
	}

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void DemoMode::DemoLoadModel()
{
	Model*& model = g_game->m_model;
	auto file = pfd::open_file( "Select a model", ".", { "Fbx Files (.fbx)", "*.fbx", "All Files", "*" } ).result();

	if( !file.empty() )
	{
		delete g_game->m_modelAnimTimer;
		g_game->m_modelAnimTimer = nullptr;
		delete model;
		model = nullptr;

		g_game->m_savedPoses.clear();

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

		model = g_engine->m_render->CreateOrGetModel( fbxModelPath.c_str() );
		if( model && model->m_skeleton )
		{
			model->m_filePath = fbxModelPath;
			model->m_skeleton->SetToBindPose();
			model->m_skeleton->SetAllIKTargetsToJoint();

			if( model->m_mesh->m_vertices.size() > g_blackboard->GetValue( "maxVertexAmt", INT_MAX ) )
			{
				ERROR_RECOVERABLE( "WARNING: This model contains a large number of vertices, performance may be affected" );
			}
		}

		g_game->m_poseMode.Reset();
		g_game->m_animMode.Reset();
	}
}

//-----------------------------------------------------------------------------------------------
void DemoMode::DemoMakeSkeletalAnimation()
{

}

//-----------------------------------------------------------------------------------------------
void DemoMode::DemoMakeVertexAnimation()
{

}
