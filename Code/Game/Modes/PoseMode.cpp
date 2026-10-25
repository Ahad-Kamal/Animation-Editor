#include "Game/Modes/PoseMode.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/3DAnimation/Model.hpp"
#include "ThirdParty/DearImGui/imgui.h"
#include "ThirdParty/DearImGui/imgui_stdlib.h"


//-----------------------------------------------------------------------------------------------
void PoseMode::Update( [[maybe_unused]] float deltaSeconds )
{
	Model* model = g_game->m_model;
	m_debugVerts.clear();

	if( model && model->m_skeleton )
	{
		Bone* selectedBone = g_game->m_selectedBone;

		if( selectedBone )
		{
			if( m_toggleIK )
			{
				g_game->m_selectedBone->m_ikTarget->Solve( model->m_skeleton );
			}

			Bone* parentBone = selectedBone->m_parentBone;
			if( parentBone && m_drawDebug )
			{
				Vec3 boneFwd = selectedBone->m_ikTarget->m_storedFwd.GetForwardDir_IFwd_JLeft_KUp();
				Vec3 arrowStart = parentBone->m_globalTransform.GetTranslation3D();
				Vec3 arrowEnd = arrowStart + ( boneFwd * 30.f );

				AddVertsForArrow3D( m_debugVerts, arrowStart, arrowEnd, g_game->m_boneRadius, 16, Rgba8::RED );
			}
		}

		//m_model->m_skeleton->SetToBindPose();
		model->m_skeleton->EvaluateBones();
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius, g_game->m_selectedBoneIndex, m_showIK );
	}
}

//-----------------------------------------------------------------------------------------------
void PoseMode::Render() const
{
	Model* model = g_game->m_model;

	if( model && model->m_mesh )
	{
		Shader* skinningShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/Skinning", VertexType::VERTEX_SKINNED );
		Shader* wireframeSkinShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/VertexGeo", VertexType::VERTEX_SKINNED, true );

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

	if( m_drawDebug )
	{
		g_engine->m_render->ChangeDepthMode( DepthMode::READ_ONLY_ALWAYS );
		g_engine->m_render->DrawVertexArray( m_debugVerts );
		g_engine->m_render->ChangeDepthMode( DepthMode::READ_WRITE_LESS_EQUAL );
	}
}

//-----------------------------------------------------------------------------------------------
void PoseMode::UpdateGUI()
{
	Model* model = g_game->m_model;

	ImGui::SetNextWindowSize( ImVec2( 440.f, 820.f ), ImGuiCond_FirstUseEver );
	ImGui::Begin( "Settings", &g_game->m_showGUI );
	ImGui::Text( "Pose Mode" );

	//---------------------------------------
	if( ImGui::Button( "View Mode" ) )
	{
		g_game->m_currentMode = Mode::VIEW_MODE;
	}
	if( ImGui::Button( "Anim Mode" ) )
	{
		g_game->m_currentMode = Mode::ANIM_MODE;
	}
	ImGui::Text( "" );

	//---------------------------------------
	if( ImGui::CollapsingHeader( "Model Options", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( model )
		{
			std::string modelNameString = "Model Name: " + model->GetModelName();
			ImGui::Text( modelNameString.c_str() );
		}

		//---------------------------------------
		if( ImGui::RadioButton( "Show Model", g_game->m_showModel ) )
		{
			g_game->m_showModel = !g_game->m_showModel;
		}
		//---------------------------------------
		if( ImGui::RadioButton( "Show Bones", g_game->m_showBones ) )
		{
			g_game->m_showBones = !g_game->m_showBones;
		}
		//---------------------------------------
		if( ImGui::RadioButton( "Draw Wireframe", g_game->m_showWireframe ) )
		{
			g_game->m_showWireframe = !g_game->m_showWireframe;
		}
	}

	//---------------------------------------
	if( ImGui::CollapsingHeader( "Selection Settings", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		//---------------------------------------
		if( ImGui::RadioButton( "Select Verts", g_game->m_selectVerts ) )
		{
			g_game->m_selectVerts = !g_game->m_selectVerts;

			if( g_game->m_selectVerts )
			{
				g_game->m_selectBones = !g_game->m_selectVerts;
				m_toggleIK = false;
			}
		}
		//---------------------------------------
		if( ImGui::RadioButton( "Select Bones", g_game->m_selectBones ) )
		{
			g_game->m_selectBones = !g_game->m_selectBones;

			if( g_game->m_selectBones )
			{
				g_game->m_selectVerts = !g_game->m_selectBones;
			}
			else
			{
				m_toggleIK = false;
			}
		}

		Skeleton* skeleton = nullptr;
		if( model )
		{
			skeleton = model->m_skeleton;
		}

		Bone* selectedBone = g_game->m_selectedBone;
		if( selectedBone )
		{
			ImGui::Text( "" );
			std::string boneString = "Selected Bone: " + selectedBone->m_name;
			ImGui::Text( boneString.c_str() );

			EulerAngles localRotation = selectedBone->m_localTransform.GetEulerAngles();
			float rotationFloats[ 3 ] = { localRotation.m_rollDegrees, localRotation.m_pitchDegrees, localRotation.m_yawDegrees };

			ImGui::Text( "Bone Rotation:" );
			ImGui::SameLine();
			//---------------------------------------
			if( ImGui::InputFloat3( "##BoneRotation", rotationFloats ) )
			{
				//---------------------------------------
				if( ImGui::IsItemDeactivatedAfterEdit() )
				{
					localRotation.m_rollDegrees = rotationFloats[ 0 ];
					localRotation.m_pitchDegrees = rotationFloats[ 1 ];
					localRotation.m_yawDegrees = rotationFloats[ 2 ];

					Mat44 newMatrix;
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

			//---------------------------------------
			if( ImGui::RadioButton( "Show IK Target", m_showIK ) )
			{
				m_showIK = !m_showIK;
			}

			//---------------------------------------
			if( ImGui::InputInt( "Chain Length", &selectedBone->m_ikTarget->m_chainLength ) )
			{				
			}

			if( m_showIK )
			{
				Vec3* ikTargetPos = &selectedBone->m_ikTarget->m_position;
				float ikTargetFloats[ 3 ] = { ikTargetPos->x, ikTargetPos->y, ikTargetPos->z };
				//---------------------------------------
				if( ImGui::InputFloat3( "Target Position", ikTargetFloats ) )
				{
					//---------------------------------------
					if( ImGui::IsItemDeactivatedAfterEdit() )
					{
						Vec3 newTargetPos = Vec3( ikTargetFloats[ 0 ], ikTargetFloats[ 1 ], ikTargetFloats[ 2 ] );
						*ikTargetPos = newTargetPos;
					}
				}
				
				EulerAngles* constraints = &selectedBone->m_ikTarget->m_boneConstraints;
				float constraintFloats[ 3 ] = { constraints->m_rollDegrees, constraints->m_pitchDegrees, constraints->m_yawDegrees };
				//---------------------------------------
				if( ImGui::InputFloat3( "Constraints", constraintFloats ) )
				{
					//---------------------------------------
					if( ImGui::IsItemDeactivatedAfterEdit() )
					{
						*constraints = EulerAngles( constraintFloats[ 2 ], constraintFloats[ 1 ], constraintFloats[ 0 ] );
					}
				}

				//---------------------------------------
				if( ImGui::Button( "Solve" ) )
				{
					selectedBone->m_ikTarget->Solve( skeleton );
				}

				if( ImGui::RadioButton( "Toggle IK", m_toggleIK ) )
				{
					m_toggleIK = !m_toggleIK;
				}
			}
		}
	}

	//---------------------------------------
	ImGui::Text( "" );
	static std::string poseName;
	ImGui::Text( "Pose Name" );
	ImGui::InputText( "##Name", &poseName );
	if( ImGui::Button( "Save Pose" ) )
	{
		if( poseName.empty() )
		{
			SystemDialogue_Okay( "Empty Pose Name", "No name was given for the pose, please provide a name", MsgSeverityLevel::WARNING );
		}
		else
		{
			SavePose( poseName );
			poseName = "";
		}

	}
	ImGui::Text( "" );

	//---------------------------------------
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

//-----------------------------------------------------------------------------------------------
void PoseMode::SavePose( std::string poseName )
{
	if( !g_game->m_model || !g_game->m_model->m_skeleton )
	{
		return;
	}

	// TO-DO: Add a better way to check if pose already exists, or alternatively avoid having to check this at all 
	if( g_game->DoesPoseExist( poseName ) )
	{
		SystemDialogue_Okay( "Duplicate Pose Name", "A pose with this name already exists", MsgSeverityLevel::WARNING );
	}

	Keyframe keyframe = CreateKeyframeFromPose( g_game->m_model->m_skeleton );
	Pose pose = Pose( keyframe, poseName );
	g_game->m_savedPoses.push_back( pose );
}
