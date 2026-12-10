#include "Game/Modes/DemoMode.hpp"
#include "Game/Modes/AnimMode.hpp"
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

	if( m_mode == Mode::POSE_MODE )
	{
		g_game->UpdatePoseMode( deltaSeconds );
	}

	if( m_mode == Mode::ANIM_MODE )
	{
		g_game->UpdateAnimMode( deltaSeconds );
	}
}

//-----------------------------------------------------------------------------------------------
void DemoMode::Render() const
{
	if( m_mode == Mode::VIEW_MODE )
	{
		g_game->RenderViewMode();
	}

	if( m_mode == Mode::POSE_MODE )
	{
		g_game->RenderPoseMode();
	}

	if( m_mode == Mode::ANIM_MODE )
	{
		g_game->RenderAnimMode();
	}
}

//-----------------------------------------------------------------------------------------------
void DemoMode::UpdateGUI()
{
	//Model* model = g_game->m_model;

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
	if( ImGui::Button( "Show Skeletal Animation" ) )
	{
		DemoMakeSkeletalAnimation();
	}

	//---------------------------------------
	if( ImGui::Button( "Show Vertex Animation" ) )
	{
		DemoMakeVertexAnimation();
	}

	//---------------------------------------
	if( ImGui::Button( "Make Blend" ) )
	{
		DemoMakeBlend();
	}

	//---------------------------------------
	if( ImGui::Button( "Export" ) )
	{
		DemoExport();
	}

	ImGui::Text( "" );
	//---------------------------------------
	if( ImGui::Button( "Go To View Mode" ) )
	{
		g_game->m_currentMode = Mode::VIEW_MODE;
	}
	
	//---------------------------------------
	if( ImGui::Button( "Go To Pose Mode" ) )
	{
		g_game->m_currentMode = Mode::POSE_MODE;
	}

	//---------------------------------------
	if( ImGui::Button( "Go To Anim Mode" ) )
	{
		g_game->m_currentMode = Mode::ANIM_MODE;
	}

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void DemoMode::DemoLoadModel()
{
	Model*& model = g_game->m_model;

	delete g_game->m_modelAnimTimer;
	g_game->m_modelAnimTimer = nullptr;
	delete model;
	model = nullptr;

	g_game->m_savedPoses.clear();

	std::string fbxModelPath = "Data/Models/AnimatedWoman.fbx";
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

		// Demo Only
		model->m_mesh->m_modelToWorldTransform.AppendXRotation( 90.f );
		model->m_skeleton->m_modelToWorldTransform.AppendXRotation( 90.f );
	}

	g_game->m_poseMode.Reset();
	g_game->m_animMode.Reset();

	m_mode = Mode::VIEW_MODE;
}

//-----------------------------------------------------------------------------------------------
void DemoMode::DemoMakeSkeletalAnimation()
{
	Model*& model = g_game->m_model;
	if( !model )
	{
		return;
	}

	if( m_mode == Mode::VIEW_MODE )
	{
		model->m_mesh->m_modelToWorldTransform = Mat44();
		model->m_skeleton->m_modelToWorldTransform = Mat44();

		model->m_mesh->m_modelToWorldTransform.AppendZRotation( 90.f );
		model->m_skeleton->m_modelToWorldTransform.AppendZRotation( 90.f );
	}

	m_mode = Mode::ANIM_MODE;
	AnimMode& animMode = g_game->m_animMode;

	model->SwitchAnimation( 6 );
	animMode.m_currentAnimIndex = 6;
	animMode.m_currentFrame = 0;

	animMode.SetVertexOffsetBuffer();
	
	Timer*& modelAnimTimer = g_game->m_modelAnimTimer;

	delete modelAnimTimer;
	modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
	modelAnimTimer->Start();

	animMode.m_isPlayback = true;
	if( modelAnimTimer && model )
	{
		modelAnimTimer->Unpause();
		animMode.m_isUnpausing = true;
	}

	if( model && model->m_skeleton )
	{
		modelAnimTimer->DecrementPeriodIfElapsed();
		double time = modelAnimTimer->GetElaspedTime();

		model->EvaluateAnimAtTime( time );
		animMode.m_currentFrame = model->m_currentAnimation->GetKeyframeAtTime( time ).m_frame;

		if( animMode.m_isUnpausing )
		{
			animMode.m_isUnpausing = false;
		}

		model->m_skeleton->EvaluateBones();
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius );
	}
}

//-----------------------------------------------------------------------------------------------
void DemoMode::DemoMakeVertexAnimation()
{
	Model*& model = g_game->m_model;

	if( !model )
	{
		return;
	}

	if( m_mode == Mode::VIEW_MODE )
	{
		model->m_mesh->m_modelToWorldTransform = Mat44();
		model->m_skeleton->m_modelToWorldTransform = Mat44();
	}

	AnimMode& animMode = g_game->m_animMode;
	//PoseMode& poseMode = g_game->m_poseMode;

	Timer*& modelAnimTimer = g_game->m_modelAnimTimer;
	animMode.m_isPlayback = false;
	if( modelAnimTimer )
	{
		modelAnimTimer->Pause();
		delete modelAnimTimer;
		modelAnimTimer = nullptr;
	}

	model->SwitchAnimation( 1 );
	animMode.m_currentAnimIndex = 1;
	animMode.m_currentFrame = 0;

	modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
	modelAnimTimer->Start();
	animMode.m_isPlayback = true;

	modelAnimTimer->DecrementPeriodIfElapsed();
	double time = modelAnimTimer->GetElaspedTime();

	model->EvaluateAnimAtTime( time );
	animMode.m_currentFrame = model->m_currentAnimation->GetKeyframeAtTime( time ).m_frame;

	model->m_skeleton->EvaluateBones();
	model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius );
	
	animMode.CreateAnimation( "SinWave" );
	animMode.m_currentAnimIndex = static_cast<int>( animMode.m_storedAnimations.size() ) - 1;
	model->SwitchAnimation( animMode.m_currentAnimIndex );
	animMode.m_currentFrame = 0;	

	for( int frameIndex = 0; frameIndex < 38; frameIndex++ )
	{
		animMode.AddKeyframe();
	}

	AnimationOffsets& animOffsets = animMode.m_vertexOffsetsPerAnim.back();
	for( int frameIndex = 0; frameIndex < 39; frameIndex++ )
	{
		std::vector<Vec3> vertexOffsets;

		for( unsigned int offsetIndex = 0; offsetIndex < model->m_mesh->m_vertices.size(); offsetIndex++ )
		{
			SkinnedVertex vertex = model->m_mesh->m_vertices[ offsetIndex ];
			float zPos = vertex.m_position.z;
			float xOffset = sinf( zPos + frameIndex * 0.5f );

			Vec3 vertexOffset = Vec3( xOffset, 0.f, 0.f );
			vertexOffsets.push_back( vertexOffset );
		}

		if( frameIndex != 0 )
		{
			animOffsets.push_back( vertexOffsets );
		}
		else
		{
			animOffsets[ 0 ] = vertexOffsets;
		}
	}
	animMode.SetVertexOffsetBuffer();

	if( modelAnimTimer && model )
	{
		modelAnimTimer->Unpause();
		animMode.m_isUnpausing = true;
	}

	if( model && model->m_skeleton )
	{
		modelAnimTimer->DecrementPeriodIfElapsed();
		time = modelAnimTimer->GetElaspedTime();

		model->EvaluateAnimAtTime( time );
		animMode.m_currentFrame = model->m_currentAnimation->GetKeyframeAtTime( time ).m_frame;

		model->m_skeleton->EvaluateBones();
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius );
	}

	if( m_mode == Mode::VIEW_MODE )
	{
		model->m_mesh->m_modelToWorldTransform.AppendZRotation( 90.f );
		model->m_skeleton->m_modelToWorldTransform.AppendZRotation( 90.f );
	}

	m_mode = Mode::ANIM_MODE;
}

//-----------------------------------------------------------------------------------------------
void DemoMode::DemoMakeBlend()
{
	Model*& model = g_game->m_model;

	if( !model )
	{
		return;
	}

	AnimMode& animMode = g_game->m_animMode;

	AnimationClip* idleClip = model->m_animations[ 1 ];
	AnimationClip* walkClip = model->m_animations[ 9 ];
	AnimationClip* runClip = model->m_animations[ 6 ];

	animMode.CreateBlend( idleClip, walkClip, 1, 6, 5 );
	animMode.m_currentAnimIndex = static_cast<int>( animMode.m_storedAnimations.size() ) - 1;
	AnimationClip* idleToWalkClip = model->m_animations[ animMode.m_currentAnimIndex ];

	animMode.CreateBlend( walkClip, runClip, 1, 6, 5 );
	animMode.m_currentAnimIndex += 1;
	AnimationClip* walkToRunClip = model->m_animations[ animMode.m_currentAnimIndex ];

	animMode.CreateBlend( runClip, idleClip, 6, 1, 5 );
	animMode.m_currentAnimIndex += 1;
	AnimationClip* runToIdleClip = model->m_animations[ animMode.m_currentAnimIndex ];

	animMode.CreateAnimation( "BlendedAnimation" );

	AnimationClip* blendedClip = animMode.m_storedAnimations[ animMode.m_currentAnimIndex ];
	blendedClip->m_keyframes = idleClip->m_keyframes;
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), idleToWalkClip->m_keyframes.begin(), idleToWalkClip->m_keyframes.end() );
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), walkClip->m_keyframes.begin(), walkClip->m_keyframes.end() );
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), walkClip->m_keyframes.begin(), walkClip->m_keyframes.end() );
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), walkClip->m_keyframes.begin(), walkClip->m_keyframes.end() );
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), walkToRunClip->m_keyframes.begin(), walkToRunClip->m_keyframes.end() );
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), runClip->m_keyframes.begin(), runClip->m_keyframes.end() );
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), runClip->m_keyframes.begin(), runClip->m_keyframes.end() );
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), runClip->m_keyframes.begin(), runClip->m_keyframes.end() );
	blendedClip->m_keyframes.insert( blendedClip->m_keyframes.end(), runToIdleClip->m_keyframes.begin(), runToIdleClip->m_keyframes.end() );

	blendedClip->m_frameCount = static_cast<unsigned int>( blendedClip->m_keyframes.size() );
	animMode.m_currentFrame = 0;

	for( unsigned int frameIndex = 0; frameIndex < blendedClip->m_frameCount; frameIndex++ )
	{
		blendedClip->m_keyframes[ frameIndex ].m_frame = frameIndex;
		blendedClip->m_keyframes[ frameIndex ].m_endFrame = frameIndex + 1;
	}

	AnimationOffsets& animOffsets = animMode.m_vertexOffsetsPerAnim.back();
	for( unsigned int frameIndex = 0; frameIndex < blendedClip->m_frameCount; frameIndex++ )
	{
		std::vector<Vec3> vertexOffsets;
		
		for( unsigned int offsetIndex = 0; offsetIndex < model->m_mesh->m_vertices.size(); offsetIndex++ )
		{
			vertexOffsets.push_back( Vec3() );
		}
		
		if( frameIndex != 0 )
		{
			animOffsets.push_back( vertexOffsets );
		}
		else
		{
			animOffsets[ 0 ] = vertexOffsets;
		}
	}

	animMode.SetVertexOffsetBuffer();

	Timer*& modelAnimTimer = g_game->m_modelAnimTimer;

	delete modelAnimTimer;
	modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
	modelAnimTimer->Start();

	animMode.m_isPlayback = true;
	if( modelAnimTimer && model )
	{
		modelAnimTimer->Unpause();
		animMode.m_isUnpausing = true;
	}

	if( model && model->m_skeleton )
	{
		modelAnimTimer->DecrementPeriodIfElapsed();
		double time = modelAnimTimer->GetElaspedTime();

		model->EvaluateAnimAtTime( time );
		animMode.m_currentFrame = model->m_currentAnimation->GetKeyframeAtTime( time ).m_frame;

		if( animMode.m_isUnpausing )
		{
			animMode.m_isUnpausing = false;
		}

		model->m_skeleton->EvaluateBones();
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius );

		if( m_mode == Mode::VIEW_MODE )
		{
			model->m_mesh->m_modelToWorldTransform = Mat44();
			model->m_skeleton->m_modelToWorldTransform = Mat44();

			model->m_mesh->m_modelToWorldTransform.AppendZRotation( 90.f );
			model->m_skeleton->m_modelToWorldTransform.AppendZRotation( 90.f );
		}
	}

	m_mode = Mode::ANIM_MODE;
}

//-----------------------------------------------------------------------------------------------
void DemoMode::DemoExport()
{
	Model*& model = g_game->m_model;

	if( !model )
	{
		return;
	}

	g_game->m_animMode.ExportFBX();
}
