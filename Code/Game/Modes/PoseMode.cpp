#include "Game/Modes/PoseMode.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Framework/GameCommon.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/3DAnimation/Model.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "ThirdParty/DearImGui/imgui.h"
#include "ThirdParty/DearImGui/imgui_stdlib.h"


//-----------------------------------------------------------------------------------------------
void PoseMode::Reset()
{
	m_poseVertexOffsets.clear();

	Model* model = g_game->m_model;

	if( model && model->m_mesh )
	{
		m_poseVertexOffsets.resize( model->m_mesh->m_vertices.size() );
	}

	SetVertexOffsetBuffer();
}

//-----------------------------------------------------------------------------------------------
void PoseMode::Shutdown()
{
	delete m_vertexOffsetBuffer;
	m_vertexOffsetBuffer = nullptr;
}

//-----------------------------------------------------------------------------------------------
void PoseMode::Update( [[maybe_unused]] float deltaSeconds )
{
	Model* model = g_game->m_model;
	m_debugVerts.clear();

	if( model && model->m_skeleton )
	{
		Bone* selectedBone = m_selectedBone;

		if( selectedBone )
		{
			if( m_toggleIK )
			{
				m_selectedBone->m_ikTarget->Solve( model->m_skeleton );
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
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius, m_selectedBoneIndex, m_showIK );
	}
}

//-----------------------------------------------------------------------------------------------
void PoseMode::Render() const
{
	Model* model = g_game->m_model;

	if( model && model->m_mesh )
	{
		Shader* skinningShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/SkinningPose", VertexType::VERTEX_SKINNED );
		Shader* wireframeSkinShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/VertexGeoPose", VertexType::VERTEX_SKINNED, true );

		std::vector<Mat44> skinningMatrices = GetSkinningMatrices( model->m_skeleton );
		unsigned int vertexCount = static_cast<unsigned int>( model->m_mesh->m_vertices.size() );
		SetSkinningConstants( skinningMatrices, vertexCount );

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
		
		if( !model->m_animations.empty() )
		{
			g_game->m_animMode.m_currentAnimIndex = 0;
		}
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

		if( g_game->m_selectBones && m_selectedBone )
		{
			ImGui::Text( "" );
			std::string boneString = "Selected Bone: " + m_selectedBone->m_name;
			ImGui::Text( boneString.c_str() );

			EulerAngles localRotation = m_selectedBone->m_localTransform.GetEulerAngles();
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

					float xScale = m_selectedBone->m_localTransform.GetIBasis3D().GetLength();
					float yScale = m_selectedBone->m_localTransform.GetJBasis3D().GetLength();
					float zScale = m_selectedBone->m_localTransform.GetKBasis3D().GetLength();
					Vec3 translation = m_selectedBone->m_localTransform.GetTranslation3D();

					newMatrix.SetIJKT3D( iBasis, jBasis, kBasis, translation );
					newMatrix.AppendScaleNonUniform3D( Vec3( xScale, yScale, zScale ) );

					m_selectedBone->m_localTransform = newMatrix;
				}
			}

			//---------------------------------------
			if( ImGui::RadioButton( "Show IK Target", m_showIK ) )
			{
				m_showIK = !m_showIK;
			}

			//---------------------------------------
			if( ImGui::InputInt( "Chain Length", &m_selectedBone->m_ikTarget->m_chainLength ) )
			{				
			}

			if( m_showIK )
			{
				Vec3* ikTargetPos = &m_selectedBone->m_ikTarget->m_position;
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
				
				EulerAngles* constraints = &m_selectedBone->m_ikTarget->m_boneConstraints;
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
					m_selectedBone->m_ikTarget->Solve( skeleton );
				}

				if( ImGui::RadioButton( "Toggle IK", m_toggleIK ) )
				{
					m_toggleIK = !m_toggleIK;
				}
			}
		}

		if( g_game->m_selectVerts && !m_selectedVerticies.empty() )
		{
			ImGui::Text( "" );
			int index = m_selectedVertIndicies[ 0 ];

			Vec3 vertexOffset = m_poseVertexOffsets[ index ];
			float offsets[ 3 ] = { vertexOffset.x, vertexOffset.y, vertexOffset.z };

			if( ImGui::InputFloat3( "Vertex Offset", offsets ) )
			{
				if( ImGui::IsItemDeactivatedAfterEdit() )
				{
					for( unsigned int i = 0; i < m_selectedVerticies.size(); i++ )
					{
						index = m_selectedVertIndicies[ i ];
						m_poseVertexOffsets[ index ] = Vec3( offsets[ 0 ], offsets[ 1 ], offsets[ 2 ] );
					}

					SetVertexOffsetBuffer();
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
	if( !g_game->m_model  )
	{
		return;
	}

	// TO-DO: Add a better way to check if pose already exists, or alternatively avoid having to check this at all 
	if( g_game->DoesPoseExist( poseName ) )
	{
		SystemDialogue_Okay( "Duplicate Pose Name", "A pose with this name already exists", MsgSeverityLevel::WARNING );
	}

	Keyframe keyframe;
	if( g_game->m_model->m_skeleton )
	{
		keyframe = CreateKeyframeFromPose( g_game->m_model->m_skeleton );
	}
	Pose pose = Pose( keyframe, poseName, m_poseVertexOffsets );
	g_game->m_savedPoses.push_back( pose );
}

//-----------------------------------------------------------------------------------------------
void PoseMode::MakeSelection()
{
	InputSystem* input = g_engine->m_input;
	Model* model = g_game->m_model;

	ImGuiIO& io = ImGui::GetIO();
	io.MouseDown[ 0 ] = input->IsKeyDown( KEYCODE_LEFT_MOUSE );
	if( !( ImGui::IsWindowHovered( ImGuiHoveredFlags_AnyWindow ) || io.WantCaptureMouse ) )
	{
		if( g_game->m_selectVerts && g_game->m_showWireframe )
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
						model->m_mesh->m_wireframeVerts[ i ].m_color = Rgba8::CYAN;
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
						model->m_mesh->m_wireframeVerts[ index ].m_color = Rgba8::CYAN;
					}
					m_selectedVertIndicies.clear();
					m_selectedVerticies.clear();
				}

				for( unsigned int i = 0; i < vertIndices.size(); i++ )
				{
					int index = vertIndices[ i ];
					model->m_mesh->m_wireframeVerts[ index ].m_color = Rgba8::ORANGE;
					m_selectedVertIndicies.push_back( index );
					m_selectedVerticies.push_back( &model->m_mesh->m_vertices[ index ] );
				}
			}
		}

		//----------------------------------------------------------------------------------------------- Bone Selection
		if( g_game->m_selectBones && g_game->m_showBones )
		{
			int boneIndex = GetSelectedBoneIndex();
			if( boneIndex == -1 )
			{
				if( m_selectedBoneIndex != -1 )
				{
					m_selectedBoneIndex = -1;
					//m_selectedBone->m_ikTarget->m_isActive = false;
					m_selectedBone = nullptr;
				}
			}
			else
			{
				//m_selectedBone->m_ikTarget->m_isActive = false;
				m_selectedBone = model->m_skeleton->m_boneList[ boneIndex ];
				m_selectedBoneIndex = boneIndex;
			}
			m_toggleIK = false;
		}
	}
}

//-----------------------------------------------------------------------------------------------
//SkinnedVertex* PoseMode::GetSelectedVertex()
//{
//	if( !m_model || !m_model->m_mesh )
//	{
//		return nullptr;
//	}
//
//	int index = -1;
//	float smallestDist = FLT_MAX;
//
//	SkinVertexList& verts = m_model->m_mesh->m_vertices;
//	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();
//
//	for( unsigned int vertIndex = 0; vertIndex < verts.size(); vertIndex++ )
//	{
//		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
//		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
//		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();
//
//		Vec4 camPos = worldToCamera.TransformHomogeneous3D( verts[ vertIndex ].m_position );
//		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
//		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
//		Vec2 screenPos;
//		screenPos.x = clipPos.x / clipPos.w;
//		screenPos.y = clipPos.y / clipPos.w;
//		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
//		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;
//
//		float distFromMouse = GetDistanceSquared2D( mousePos, screenPos );
//		if( distFromMouse < smallestDist )
//		{
//			smallestDist = distFromMouse;
//			index = vertIndex;
//		}
//	}
//
//	if( index == -1 )
//	{
//		return nullptr;
//	}
//
//	return &verts[ index ];
//}

//-----------------------------------------------------------------------------------------------
//int PoseMode::GetSelectedVertexIndex()
//{
//	int index = -1;
//	if( !m_model || !m_model->m_mesh )
//	{
//		return index;
//	}
//
//	float smallestDist = FLT_MAX;
//
//	SkinVertexList& verts = m_model->m_mesh->m_vertices;
//	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();
//
//	for( unsigned int vertIndex = 0; vertIndex < verts.size(); vertIndex++ )
//	{
//		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
//		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
//		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();
//
//		Vec4 camPos = worldToCamera.TransformHomogeneous3D( verts[ vertIndex ].m_position );
//		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
//		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
//		Vec2 screenPos;
//		screenPos.x = clipPos.x / clipPos.w;
//		screenPos.y = clipPos.y / clipPos.w;
//		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
//		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;
//
//		float distFromMouse = GetDistanceSquared2D( mousePos, screenPos );
//		if( distFromMouse < smallestDist )
//		{
//			smallestDist = distFromMouse;
//			index = vertIndex;
//		}
//	}
//
//	return index;
//}

//-----------------------------------------------------------------------------------------------
std::vector<int> PoseMode::GetSelectedVertsIndices()
{
	std::vector<int> selectedVerts;
	Model* model = g_game->m_model;

	if( !model || !model->m_mesh )
	{
		return selectedVerts;
	}

	int index = -1;
	float smallestDist = FLT_MAX;

	SkinVertexList verts = SkinMesh( model );
	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();

	// Get the vertex closest to the mouse position
	Camera* worldCamera = g_game->m_worldCamera;
	for( unsigned int vertIndex = 0; vertIndex < verts.size(); vertIndex++ )
	{
		Mat44 modelToWorld = model->m_mesh->m_modelToWorldTransform;
		Mat44 worldToCamera = worldCamera->GetWorldToCameraTransform();
		Mat44 cameraToRender = worldCamera->GetCameraToRenderTransform();
		Mat44 renderToClip = worldCamera->GetRenderToClipTransform();

		Vec4 worldPos = modelToWorld.TransformHomogeneous3D( verts[ vertIndex ].m_position );
		Vec4 camPos = worldToCamera.TransformHomogeneous3D( worldPos );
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
										verts[ index ].m_jointIndices[ 2 ], verts[ index ].m_jointIndices[ 3 ] };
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
//Bone* PoseMode::GetSelectedBone()
//{
//	if( !m_model || !m_model->m_skeleton )
//	{
//		return nullptr;
//	}
//
//	int index = -1;
//	float smallestDist = FLT_MAX;
//
//	BoneList& bones = m_model->m_skeleton->m_boneList; 
//	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();
//
//	for( unsigned int boneIndex = 0; boneIndex < bones.size(); boneIndex++ )
//	{
//		Mat44 worldToCamera = m_worldCamera->GetWorldToCameraTransform();
//		Mat44 cameraToRender = m_worldCamera->GetCameraToRenderTransform();
//		Mat44 renderToClip = m_worldCamera->GetRenderToClipTransform();
//
//		Vec4 camPos = worldToCamera.TransformHomogeneous3D( bones[ boneIndex ]->m_globalTransform.GetTranslation4D() );
//		Vec4 renderPos = cameraToRender.TransformHomogeneous3D( camPos );
//		Vec4 clipPos = renderToClip.TransformHomogeneous3D( renderPos );
//		Vec2 screenPos;
//		screenPos.x = clipPos.x / clipPos.w;
//		screenPos.y = clipPos.y / clipPos.w;
//		screenPos.x = ( screenPos.x + 1.f ) * 0.5f;
//		screenPos.y = ( screenPos.y + 1.f ) * 0.5f;
//
//		float distFromMouse = GetDistanceSquared2D( mousePos, screenPos );
//		if( distFromMouse < smallestDist )
//		{
//			smallestDist = distFromMouse;
//			index = boneIndex;
//		}
//	}
//
//	if( index == -1 )
//	{
//		return nullptr;
//	}
//
//	return bones[ index ];
//}

//-----------------------------------------------------------------------------------------------
int PoseMode::GetSelectedBoneIndex()
{
	int index = -1;
	Model* model = g_game->m_model;
	if( !model || !model->m_skeleton )
	{
		return index;
	}

	float smallestDist = FLT_MAX;

	BoneList& bones = model->m_skeleton->m_boneList;
	Vec2 mousePos = g_engine->m_window->GetNormalizedMouseUV();

	Camera* worldCamera = g_game->m_worldCamera;
	for( unsigned int boneIndex = 0; boneIndex < bones.size(); boneIndex++ )
	{
		Mat44 modelToWorld = model->m_skeleton->m_modelToWorldTransform;
		Mat44 worldToCamera = worldCamera->GetWorldToCameraTransform();
		Mat44 cameraToRender = worldCamera->GetCameraToRenderTransform();
		Mat44 renderToClip = worldCamera->GetRenderToClipTransform();

		Vec4 worldPos = modelToWorld.TransformHomogeneous3D( bones[ boneIndex ]->m_globalTransform.GetTranslation4D() );
		Vec4 camPos = worldToCamera.TransformHomogeneous3D( worldPos );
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
void PoseMode::SetVertexOffsetBuffer()
{
	if( m_vertexOffsetBuffer )
	{
		delete m_vertexOffsetBuffer;
		m_vertexOffsetBuffer = nullptr;
	}

	m_vertexOffsetBuffer = new StructuredBuffer( g_engine->m_render->GetDevice(), 
								static_cast<unsigned int>( m_poseVertexOffsets.size() ), sizeof( Vec3 ) );
	m_vertexOffsetBuffer->Create( m_poseVertexOffsets.data() );
	g_engine->m_render->BindStructuredBuffer( 6, m_vertexOffsetBuffer );
}
