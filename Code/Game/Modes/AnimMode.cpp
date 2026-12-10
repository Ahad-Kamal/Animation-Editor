#include "Game/Modes/AnimMode.hpp"
#include "Game/Gameplay/Game.hpp"
#include "Game/Framework/AnimSequencer.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Timer.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/3DAnimation/Model.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "ThirdParty/DearImGui/imgui.h"
#include "ThirdParty/DearImGui/imgui_stdlib.h"


//-----------------------------------------------------------------------------------------------
void AnimMode::Reset()
{
	Model* model = g_game->m_model;

	m_vertexOffsetsPerAnim.clear();

	if( model && model->m_mesh )
	{
		m_vertexOffsetsPerAnim.resize( model->m_animations.size() );
		size_t vertexCount = model->m_mesh->m_vertices.size();

		for( unsigned int animIndex = 0; animIndex < m_vertexOffsetsPerAnim.size(); animIndex++ )
		{
			AnimationClip* animation = model->m_animations[ animIndex ];
			AnimationOffsets& animOffsets = m_vertexOffsetsPerAnim[ animIndex ];
			animOffsets.resize( animation->m_frameCount );

			for( unsigned int frameIndex = 0; frameIndex < animation->m_frameCount; frameIndex++ )
			{
				animOffsets[ frameIndex ].resize( vertexCount );
			}
		}

		m_storedAnimations = model->m_animations;
		m_currentAnimIndex = 0;
	}
	else
	{
		m_currentAnimIndex = -1;
	}

	if( m_currentAnimIndex != -1 )
	{
		SetVertexOffsetBuffer();
	}
}

//-----------------------------------------------------------------------------------------------
void AnimMode::Shutdown()
{
	delete m_vertexOffsetBuffer;
	m_vertexOffsetBuffer = nullptr;
}

//-----------------------------------------------------------------------------------------------
void AnimMode::Update( [[maybe_unused]] float deltaSeconds )
{
	Model* model = g_game->m_model;
	Timer* modelAnimTimer = g_game->m_modelAnimTimer;

	// Update Model Pose
	if( model && modelAnimTimer && m_isPlayback )
	{
		modelAnimTimer->DecrementPeriodIfElapsed();
		double time = modelAnimTimer->GetElaspedTime();

		model->EvaluateAnimAtTime( time );
		m_currentFrame = model->m_currentAnimation->GetKeyframeAtTime( time ).m_frame;

		if( m_isUnpausing )
		{
			m_isUnpausing = false;
		}
	}
	else if( model && model->m_skeleton && modelAnimTimer )
	{
		model->EvaluateAnimAtFrameNum( m_currentFrame );
	}
	else if( model && model->m_skeleton )
	{
		model->m_skeleton->SetToBindPose();
	}

	// Set Constants
	unsigned int nextFrame = m_currentFrame + 1;

	if( !m_storedAnimations.empty() && m_currentAnimIndex >= 0 )
	{
		if( nextFrame == m_storedAnimations[ m_currentAnimIndex ]->m_frameCount )
		{
			nextFrame = 0;
		}
	}
	SetFrameConstants( m_currentFrame, nextFrame, 0.f );

	// Create Pose
	if( model && model->m_skeleton )
	{
		model->m_skeleton->EvaluateBones();
		model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius );
	}

	//if( model && model->m_currentAnimation )
	//{
	//	model->m_skeleton->CreateJointsAndBones( g_game->m_jointRadius, g_game->m_boneRadius, g_game->m_selectedBoneIndex );
	//}
}

//-----------------------------------------------------------------------------------------------
void AnimMode::Render() const
{
	Model* model = g_game->m_model;

	if( model && model->m_mesh )
	{
		Shader* skinningShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/SkinningAnim", VertexType::VERTEX_SKINNED );
		Shader* wireframeSkinShader = g_engine->m_render->CreateOrGetShader( "Data/Shaders/VertexGeoAnim", VertexType::VERTEX_SKINNED, true );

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
		model->m_skeleton->Render();
		g_engine->m_render->BindDefaultShader();
	}
}

//-----------------------------------------------------------------------------------------------
void AnimMode::UpdateGUI()
{
	Model* model = g_game->m_model;
	Timer* modelAnimTimer = g_game->m_modelAnimTimer;

	ImGui::SetNextWindowSize( ImVec2( 440.f, 820.f ), ImGuiCond_FirstUseEver );
	ImGui::Begin( "Settings", &g_game->m_showGUI );
	ImGui::Text( "Anim Mode" );

	//---------------------------------------
	if( ImGui::Button( "Pose Mode" ) )
	{
		g_game->m_currentMode = Mode::POSE_MODE;

		model->m_skeleton->SetToBindPose();
		if( model->m_mesh )
		{
			model->m_mesh->m_modelToWorldTransform = Mat44();
			model->m_mesh->m_modelToWorldTransform.AppendXRotation( 90.f );
			g_game->m_modelRotation = EulerAngles( 0.f, 0.f, 90.f );
		}
		if( model->m_skeleton )
		{
			model->m_skeleton->m_modelToWorldTransform = Mat44();
			model->m_skeleton->m_modelToWorldTransform.AppendXRotation( 90.f );
		}
	}
	if( ImGui::Button( "Export To New File" ) )
	{
		ExportFBX();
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
	bool skipFrameCheck = false;
	if( ImGui::CollapsingHeader( "Animation Options", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		if( model )
		{
			ImGui::Text( "Switch Animation:" );
			std::string animNameString = "Current Animation: " + model->GetCurrentAnimationName();
			ImGui::Text( animNameString.c_str() );
			ImGui::SameLine();

			//---------------------------------------
			if( ImGui::ArrowButton( "##left", ImGuiDir_Left ) )
			{
				m_currentAnimIndex = model->SwitchAnimation( model->m_animationIndex - 1 );				
				m_currentFrame = 0;

				SetVertexOffsetBuffer();

				delete g_game->m_modelAnimTimer;
				g_game->m_modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
				g_game->m_modelAnimTimer->Start();

				skipFrameCheck = true;
			}
			float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
			ImGui::SameLine( 0.0f, spacing );

			//---------------------------------------
			if( ImGui::ArrowButton( "##right", ImGuiDir_Right ) )
			{
				m_currentAnimIndex = model->SwitchAnimation( model->m_animationIndex + 1 );
				m_currentFrame = 0;

				SetVertexOffsetBuffer();

				delete g_game->m_modelAnimTimer;
				g_game->m_modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
				g_game->m_modelAnimTimer->Start();
			}
		}

		if( m_isPlayback )
		{
			if( ImGui::Button( "Pause" ) )
			{
				m_isPlayback = false;
				if( modelAnimTimer && model )
				{
					modelAnimTimer->Pause();
				}
			}
		}
		else
		{
			if( ImGui::Button( "Unpause" ) )
			{
				m_isPlayback = true;
				if( modelAnimTimer && model )
				{
					modelAnimTimer->Unpause();
					m_isUnpausing = true;
				}
			}
		}
	}

	//---------------------------------------
	ImGui::Text( "" );
	static int currentPoseIndex = -1; 
	ImGui::Text( "Saved Poses" );
	ImGui::ListBox( "##Poses", &currentPoseIndex, PoseGetter, g_game->m_savedPoses.data(), static_cast<int>( g_game->m_savedPoses.size() ) );

	//---------------------------------------
	static std::string poseName;
	if( currentPoseIndex >= 0 && !g_game->m_savedPoses.empty() )
	{
		poseName = g_game->m_savedPoses[ currentPoseIndex ].m_poseName;
	}
	//ImGui::InputText( "Pose Name", &poseName );
	//if( ImGui::Button( "Load Pose" ) )
	//{
	//	if( poseName.empty() )
	//	{
	//		SystemDialogue_Okay( "Empty Pose Name", "No name was given for the pose, please provide a name", MsgSeverityLevel::WARNING );
	//	}
	//	else
	//	{
	//		LoadPose( poseName );
	//	}
	//}
	ImGui::Text( "" );

	//---------------------------------------
	static std::string animationName;
	ImGui::Text( "Animation Name" );
	ImGui::InputText( "##AnimName", &animationName );

	if( ImGui::Button( "Create Animation" ) )
	{
		if( animationName.empty() )
		{
			SystemDialogue_Okay( "Empty Animation Name", "No name was given for the animation, please provide a name", MsgSeverityLevel::WARNING );
		}
		else
		{
			CreateAnimation( animationName );
			SetVertexOffsetBuffer();
			animationName = "";
		}
	}

	//---------------------------------------
	ImGui::Text( "Saved Animations" );
	ImGui::ListBox( "##Animations", &m_currentAnimIndex, AnimGetter, m_storedAnimations.data(), static_cast<int>( m_storedAnimations.size() ) );

	if( m_currentAnimIndex != static_cast<int>( model->m_animationIndex ) )
	{
		model->m_mesh->m_modelToWorldTransform = Mat44();
		model->m_skeleton->m_modelToWorldTransform = Mat44();


		model->SwitchAnimation( m_currentAnimIndex );
		m_currentFrame = 0;

		SetVertexOffsetBuffer();

		delete g_game->m_modelAnimTimer;
		g_game->m_modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
		g_game->m_modelAnimTimer->Start();

		skipFrameCheck = true;
		Update( 0.f );
	}

	////---------------------------------------
	//ImGui::Text( "" );
	//if( ImGui::Button( "Add Keyframe" ) )
	//{
	//	AddKeyframe();
	//	SetVertexOffsetBuffer();
	//}

	ImGui::Text( "" );
	if( ImGui::Button( "Add Keyframe From Selected Pose" ) )
	{
		AddKeyframeFromPose( currentPoseIndex );
		SetVertexOffsetBuffer();
	}

	////---------------------------------------
	//ImGui::Text( "" );
	//static int keyframeNum;
	//ImGui::InputInt( "Keyframe Num", &keyframeNum );
	//if( ImGui::Button( "Delete Keyframe" ) )
	//{
	//	DeleteKeyframe( keyframeNum );
	//}

	//---------------------------------------
	ImGui::Text( "" );
	ImGui::Text( "Interpolate Frames" );
	if( m_selectedFrames.size() != 2 )
	{
		ImGui::Text( "Select 2 Frames" );
	}
	else
	{
		int frame1 = m_selectedFrames[ 0 ];
		int frame2 = m_selectedFrames[ 1 ];

		ImGui::Text( "Frame 1: %d", frame1 );
		ImGui::Text( "Frame 2: %d", frame2 );

		static int numFrames = 1;
		ImGui::SliderInt( "Number of frames to insert:", &numFrames, 1, 10 );

		if( ImGui::Button( "Interpolate" ) )
		{
			CreateInterpolatedFrames( frame1, frame2, numFrames );
			SetVertexOffsetBuffer();
		}
	}

	//---------------------------------------
	if( ImGui::CollapsingHeader( "Blending", ImGuiTreeNodeFlags_DefaultOpen ) )
	{
		ImGui::Text( "Animation to Blend From:" );
		ImGui::ListBox( "##BlendAnimations1", &m_blendIndexFrom, AnimGetter, m_storedAnimations.data(), static_cast<int>( m_storedAnimations.size() ) );
		ImGui::Text( "" );

		ImGui::Text( "Animation to Blend To:" );
		ImGui::ListBox( "##BlendAnimations2", &m_blendIndexTo, AnimGetter, m_storedAnimations.data(), static_cast<int>( m_storedAnimations.size() ) );

		ImGui::Text( "" );
		static int numFrames = 1;
		ImGui::SliderInt( "Number of frames to blend between:", &numFrames, 1, 10 );

		if( ImGui::Button( "Create Blend" ) )
		{
			AnimationClip* clipIn = m_storedAnimations[ m_blendIndexFrom ];
			AnimationClip* clipOut = m_storedAnimations[ m_blendIndexTo ];

			CreateBlend( clipIn, clipOut, m_blendIndexFrom, m_blendIndexTo, numFrames );
		}
	}

	//---------------------------------------
	static AnimSequence sequencer;
	if( !( m_currentAnimIndex < 0 || m_currentAnimIndex >= m_storedAnimations.size() ) )
	{
		sequencer.m_animation = m_storedAnimations[ m_currentAnimIndex ];
		sequencer.m_skeleton = model->m_skeleton;
		sequencer.m_endFrame = static_cast<int>( sequencer.m_animation->m_frameCount );
	}
	static int selectedEntry = -1;
	static int firstFrame = 0;
	static bool expanded = true;

	sequencer.m_currentFrame = m_currentFrame;

	if( !m_vertexOffsetsPerAnim.empty() )
	{
		sequencer.m_currentOffsets = &m_vertexOffsetsPerAnim[ m_currentAnimIndex ];
	}

	int sequencerSettings = ImSequencer::SEQUENCER_CHANGE_FRAME |
		ImSequencer::SEQUENCER_ADD |
		ImSequencer::SEQUENCER_DEL;

	ImGui::End();

	//---------------------------------------
	ImGui::SetNextWindowSize( ImVec2( 1100.f, 400.f ), ImGuiCond_FirstUseEver );
	ImGui::SetNextWindowPos( ImVec2( 630.f, 700.f ), ImGuiCond_FirstUseEver );
	ImGui::Begin( "Sequencer", &g_game->m_showGUI );

	ImSequencer::Sequencer( &sequencer, &m_currentFrame, &expanded, &selectedEntry, &firstFrame, sequencerSettings );
	m_selectedFrames = sequencer.m_selectedFrames;

	if( g_engine->m_input->WasKeyJustPressed( KEYCODE_DELETE ) )
	{
		sequencer.Del();
	}

	if( modelAnimTimer )
	{
		double time = modelAnimTimer->GetElaspedTime();
		int playbackFrame = model->m_currentAnimation->GetKeyframeAtTime( time ).m_frame;

		if( !skipFrameCheck && m_currentFrame != playbackFrame )
		{
			if( !m_isUnpausing )
			{
				m_isPlayback = false;
			}
		}
	}

	if( m_currentAnimIndex > -1 && m_currentAnimIndex < m_storedAnimations.size() )
	{
		m_currentFrame = GetClamped( m_currentFrame, 0, m_storedAnimations[ m_currentAnimIndex ]->m_frameCount );
	}

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void AnimMode::LoadPose( std::string poseName )
{
	Pose pose;
	if( g_game->DoesPoseExist( poseName ) )
	{
		pose = g_game->GetPose( poseName );
	}
	else
	{
		SystemDialogue_Okay( "Pose not found", "A pose with that name could not be found", MsgSeverityLevel::WARNING );
		return;
	}

	Skeleton* skeleton = g_game->m_model->m_skeleton;
	
	for( Bone* bone : skeleton->m_boneList )
	{
		for( JointPose jointPose : pose.m_keyframe.m_jointPoses )
		{
			if( bone->m_name == jointPose.m_name )
			{
				Mat44 newLocalTransform = jointPose.GetAsMatrix();
				bone->m_localTransform = newLocalTransform;
				continue;
			}
		}
	}
}

//-----------------------------------------------------------------------------------------------
void AnimMode::CreateAnimation( std::string const& animationName )
{
	Model* model = g_game->m_model;
	if( !model )
	{
		return;
	}

	if( animationName.empty() )
	{
		SystemDialogue_Okay( "Empty Animation Name", "No name was given for the animation, please provide a name", MsgSeverityLevel::WARNING );
		return;
	}

	std::vector<JointPose> jointPoses;

	if( model->m_skeleton )
	{
		for( Bone* bone : model->m_skeleton->m_boneList )
		{
			Mat44 localTransform = bone->m_localTransform;
			JointPose newJointPose = JointPose( bone->m_name, localTransform.GetTranslation3D(),
				localTransform.GetQuaternion(), localTransform.GetUniformScale() );

			jointPoses.push_back( newJointPose );
		}
	}

	Keyframes keyframes;
	Keyframe newKeyframe = Keyframe( jointPoses );
	newKeyframe.m_frame = 0;
	newKeyframe.m_endFrame =  1;
	keyframes.push_back( newKeyframe );

	AnimationClip* animClip = new AnimationClip( animationName, keyframes, 30, 1 );
	animClip->m_needsExporting = true;
	m_storedAnimations.push_back( animClip );

	AnimationOffsets animOffsets;
	size_t vertexCount = model->m_mesh->m_vertices.size();
	animOffsets.resize( 1 );
	animOffsets[ 0 ].resize( vertexCount );
	m_vertexOffsetsPerAnim.push_back( animOffsets );

	model->m_animations.push_back( animClip );

	m_currentAnimIndex = static_cast<int>( m_storedAnimations.size() - 1 );
	ChangeAnimation( m_currentAnimIndex );
}

//-----------------------------------------------------------------------------------------------
void AnimMode::CreateAnimation( std::string const& animationName, Pose const& initialPose )
{
	Model* model = g_game->m_model;
	if( !model || !model->m_skeleton )
	{
		return;
	}

	if( animationName.empty() )
	{
		SystemDialogue_Okay( "Empty Animation Name", "No name was given for the animation, please provide a name", MsgSeverityLevel::WARNING );
		return;
	}

	Keyframes keyframes;
	Keyframe newKeyframe = initialPose.m_keyframe;
	newKeyframe.m_frame = 0;
	newKeyframe.m_endFrame = 1;
	keyframes.push_back( newKeyframe );

	AnimationClip* animClip = new AnimationClip( animationName, keyframes, 30, 1 );
	animClip->m_needsExporting = true;
	m_storedAnimations.push_back( animClip );

	AnimationOffsets animOffsets;
	animOffsets.resize( 1 );
	animOffsets[ 0 ] = initialPose.m_vertexOffsets;
	m_vertexOffsetsPerAnim.push_back( animOffsets );

	model->m_animations.push_back( animClip );
}

//-----------------------------------------------------------------------------------------------
void AnimMode::ChangeAnimation( int animToSwitchTo )
{
	Model* model = g_game->m_model;
	m_currentAnimIndex = model->SwitchAnimation( animToSwitchTo );
	m_currentFrame = 0;

	SetVertexOffsetBuffer();

	delete g_game->m_modelAnimTimer;
	g_game->m_modelAnimTimer = new Timer( model->GetCurrentAnimPeriod(), g_game->m_gameClock );
	g_game->m_modelAnimTimer->Start();
}

//-----------------------------------------------------------------------------------------------
void AnimMode::AddKeyframe()
{
	if( m_currentAnimIndex == -1 )
	{
		SystemDialogue_Okay( "No Animation Selected", "No animation has been selected, please select an animation", MsgSeverityLevel::WARNING );
		return;
	}

	Model* model = g_game->m_model;
	std::vector<JointPose> jointPoses;

	for( Bone* bone : model->m_skeleton->m_boneList )
	{
		Mat44 localTransform = bone->m_localTransform;
		JointPose newJointPose = JointPose( bone->m_name, localTransform.GetTranslation3D(),
											localTransform.GetQuaternion(), localTransform.GetUniformScale() );

		jointPoses.push_back( newJointPose );
	}

	AnimationClip* animation = m_storedAnimations[ m_currentAnimIndex ];

	Keyframe newKeyframe = Keyframe( jointPoses );
	newKeyframe.m_frame = animation->m_keyframes.back().m_frame + 1;
	newKeyframe.m_endFrame = newKeyframe.m_frame + 1;

	animation->m_keyframes.push_back( newKeyframe );
	animation->m_frameCount++;
	animation->m_needsExporting = true;

	double newPeriod = model->GetCurrentAnimPeriod();
	g_game->m_modelAnimTimer->SetPeriod( newPeriod );
}

//-----------------------------------------------------------------------------------------------
void AnimMode::AddKeyframeFromPose( int poseIndex )
{
	if( poseIndex == -1 )
	{
		SystemDialogue_Okay( "No Pose Selected", "No pose has been selected, please select a pose", MsgSeverityLevel::WARNING );
		return;
	}
	if( m_currentAnimIndex == -1 )
	{
		SystemDialogue_Okay( "No Animation Selected", "No animation has been selected, please select an animation", MsgSeverityLevel::WARNING );
		return;
	}

	Model* model = g_game->m_model;
	AnimationClip* animation = m_storedAnimations[ m_currentAnimIndex ];
	Pose pose = g_game->m_savedPoses[ poseIndex ];

	Keyframe newKeyframe = pose.m_keyframe;
	auto animIter = animation->m_keyframes.begin() + m_currentFrame;
	newKeyframe.m_frame = animIter->m_frame;
	newKeyframe.m_endFrame = animIter->m_endFrame;

	animation->m_frameCount++;
	animation->m_needsExporting = true;
	animIter = animation->m_keyframes.insert( animIter, newKeyframe );
	animIter++;

	while( animIter != animation->m_keyframes.end() )
	{
		animIter->m_frame++;
		animIter->m_endFrame++;
		animIter++;
	}

	double newPeriod = model->GetCurrentAnimPeriod();
	g_game->m_modelAnimTimer->SetPeriod( newPeriod );

	// Set vertex offset information
	AnimationOffsets& animOffsets = m_vertexOffsetsPerAnim[ m_currentAnimIndex ];
	animOffsets.insert( animOffsets.begin() + m_currentFrame, pose.m_vertexOffsets );
}

//-----------------------------------------------------------------------------------------------
void AnimMode::AddKeyframeFromPose( Pose const& pose )
{
	Model* model = g_game->m_model;
	AnimationClip* animation = m_storedAnimations[ m_currentAnimIndex ];

	Keyframe newKeyframe = pose.m_keyframe;
	auto animIter = animation->m_keyframes.begin() + m_currentFrame;
	newKeyframe.m_frame = animIter->m_frame;
	newKeyframe.m_endFrame = animIter->m_endFrame;

	animation->m_frameCount++;
	animation->m_needsExporting = true;
	animIter = animation->m_keyframes.insert( animIter, newKeyframe );
	animIter++;

	while( animIter != animation->m_keyframes.end() )
	{
		animIter->m_frame++;
		animIter->m_endFrame++;
		animIter++;
	}

	double newPeriod = model->GetCurrentAnimPeriod();
	g_game->m_modelAnimTimer->SetPeriod( newPeriod );

	// Set vertex offset information
	AnimationOffsets& animOffsets = m_vertexOffsetsPerAnim[ m_currentAnimIndex ];
	animOffsets.insert( animOffsets.begin() + m_currentFrame, pose.m_vertexOffsets );
}

//-----------------------------------------------------------------------------------------------
void AnimMode::DeleteKeyframe( int frameNum )
{
	AnimationClip* animation = m_storedAnimations[ m_currentAnimIndex ];
	if( frameNum < 0 || frameNum > animation->m_keyframes.size() )
	{
		SystemDialogue_Okay( "Invalid Keyframe", "No keyframe exists at this index", MsgSeverityLevel::WARNING );
		return;
	}

	auto iter = animation->m_keyframes.begin() + frameNum;
	animation->m_keyframes.erase( iter );
	animation->m_needsExporting = true;
	m_storedAnimations[ m_currentAnimIndex ]->m_frameCount--;
}

//-----------------------------------------------------------------------------------------------
void AnimMode::CreateInterpolatedFrames( int frameStartIndex, int frameEndIndex, int numFramesToCreate /*= 1*/ )
{
	AnimationClip* animation = m_storedAnimations[ m_currentAnimIndex ];
	AnimationOffsets& vertexOffsetsPerFrame = m_vertexOffsetsPerAnim[ m_currentAnimIndex ];
	Skeleton* skeleton = g_game->m_model->m_skeleton;
	Mesh* mesh = g_game->m_model->m_mesh;

	if( !mesh || !animation )
	{
		return;
	}

	Keyframe frameStart = animation->m_keyframes[ frameStartIndex ];
	Keyframe frameEnd = animation->m_keyframes[ frameEndIndex ];

	std::vector<Vec3> frameStartVertexOffsets = vertexOffsetsPerFrame[ frameStartIndex ];
	std::vector<Vec3> frameEndVertexOffsets = vertexOffsetsPerFrame[ frameEndIndex ];

	float interpFraction = 1.f / ( static_cast<float>( numFramesToCreate + 1 ) );
	float t = interpFraction;
	int insertIndex = frameStartIndex + 1;

	for( int frameIndex = 0; frameIndex < numFramesToCreate; frameIndex++ )
	{
		Keyframe newKeyframe;
		if( skeleton )
		{
			for( unsigned int jointIndex = 0; jointIndex < skeleton->m_boneList.size(); jointIndex++ )
			{
				JointPose startingPose = frameStart.m_jointPoses[ jointIndex ];
				JointPose endingPose = frameEnd.m_jointPoses[ jointIndex ];

				Vec3 startingPosition = startingPose.m_position;
				Quaternion startingRotation = startingPose.m_orientation;
				float startingScale = startingPose.m_scale;

				Vec3 endingPosition = endingPose.m_position;
				Quaternion endingRotation = endingPose.m_orientation;
				float endingScale = endingPose.m_scale;

				Vec3 newPosition = Interpolate( startingPosition, endingPosition, t );
				Quaternion newRotation = NInterpolate( startingRotation, endingRotation, t );
				float newScale = Interpolate( startingScale, endingScale, t );

				JointPose newPose = JointPose( skeleton->m_boneList[ jointIndex ]->m_name, newPosition, newRotation, newScale );
				newKeyframe.m_jointPoses.push_back( newPose );
			}
		}

		std::vector<Vec3> newVertexOffsets;
		for( unsigned int vertexIndex = 0; vertexIndex < mesh->m_vertices.size(); vertexIndex++ )
		{
			Vec3 startingOffset = frameStartVertexOffsets[ vertexIndex ];
			Vec3 endingOffset = frameEndVertexOffsets[ vertexIndex ];

			Vec3 newOffset = Interpolate( startingOffset, endingOffset, t );
			newVertexOffsets.push_back( newOffset );
		}

		vertexOffsetsPerFrame.insert( vertexOffsetsPerFrame.begin() + insertIndex, newVertexOffsets );

		auto animIter = animation->m_keyframes.begin() + insertIndex;

		if( animIter != animation->m_keyframes.end() )
		{
			newKeyframe.m_frame = animIter->m_frame;
			newKeyframe.m_endFrame = animIter->m_endFrame;
		}
		else
		{
			newKeyframe.m_frame = animation->m_keyframes.back().m_frame + 1;
			newKeyframe.m_endFrame = newKeyframe.m_frame + 1;
		}

		animIter = animation->m_keyframes.insert( animIter, newKeyframe );
		animIter++;
		while( animIter != animation->m_keyframes.end() )
		{
			animIter->m_frame++;
			animIter->m_endFrame++;
			animIter++;
		}

		animation->m_frameCount++;
		t += interpFraction;
		insertIndex++;
	}

	animation->m_needsExporting = true;
}

//-----------------------------------------------------------------------------------------------
void AnimMode::CreateInterpolatedFrames( AnimationClip* animation, Pose const& startPose, Pose const& endPose, unsigned int animIndex, int numFramesToCreate /*= 1 */ )
{
	AnimationOffsets& vertexOffsetsPerFrame = m_vertexOffsetsPerAnim[ animIndex ];
	Skeleton* skeleton = g_game->m_model->m_skeleton;
	Mesh* mesh = g_game->m_model->m_mesh;

	if( !skeleton || !mesh || !animation )
	{
		return;
	}

	Keyframe frameStart = startPose.m_keyframe;
	Keyframe frameEnd = endPose.m_keyframe;

	std::vector<Vec3> frameStartVertexOffsets = startPose.m_vertexOffsets;
	std::vector<Vec3> frameEndVertexOffsets = endPose.m_vertexOffsets;

	float interpFraction = 1.f / ( static_cast<float>( numFramesToCreate + 1 ) );
	float t = interpFraction;
	int insertIndex = frameStart.m_frame + 1;

	for( int frameIndex = 0; frameIndex < numFramesToCreate; frameIndex++ )
	{
		Keyframe newKeyframe;
		for( unsigned int jointIndex = 0; jointIndex < skeleton->m_boneList.size(); jointIndex++ )
		{
			JointPose startingPose = frameStart.m_jointPoses[ jointIndex ];
			JointPose endingPose = frameEnd.m_jointPoses[ jointIndex ];

			Vec3 startingPosition = startingPose.m_position;
			Quaternion startingRotation = startingPose.m_orientation;
			float startingScale = startingPose.m_scale;

			Vec3 endingPosition = endingPose.m_position;
			Quaternion endingRotation = endingPose.m_orientation;
			float endingScale = endingPose.m_scale;

			Vec3 newPosition = Interpolate( startingPosition, endingPosition, t );
			Quaternion newRotation = NInterpolate( startingRotation, endingRotation, t );
			float newScale = Interpolate( startingScale, endingScale, t );

			JointPose newPose = JointPose( skeleton->m_boneList[ jointIndex ]->m_name, newPosition, newRotation, newScale );
			newKeyframe.m_jointPoses.push_back( newPose );
		}

		std::vector<Vec3> newVertexOffsets;
		for( unsigned int vertexIndex = 0; vertexIndex < mesh->m_vertices.size(); vertexIndex++ )
		{
			Vec3 startingOffset = frameStartVertexOffsets[ vertexIndex ];
			Vec3 endingOffset = frameEndVertexOffsets[ vertexIndex ];

			Vec3 newOffset = Interpolate( startingOffset, endingOffset, t );
			newVertexOffsets.push_back( newOffset );
		}

		vertexOffsetsPerFrame.insert( vertexOffsetsPerFrame.begin() + insertIndex, newVertexOffsets );

		auto animIter = animation->m_keyframes.begin() + insertIndex;

		if( animIter != animation->m_keyframes.end() )
		{
			newKeyframe.m_frame = animIter->m_frame;
			newKeyframe.m_endFrame = animIter->m_endFrame;
		}
		else
		{
			newKeyframe.m_frame = animation->m_keyframes.back().m_frame + 1;
			newKeyframe.m_endFrame = newKeyframe.m_frame + 1;
		}

		animIter = animation->m_keyframes.insert( animIter, newKeyframe );
		animIter++;
		while( animIter != animation->m_keyframes.end() )
		{
			animIter->m_frame++;
			animIter->m_endFrame++;
			animIter++;
		}

		animation->m_frameCount++;
		t += interpFraction;
		insertIndex++;
	}

	animation->m_needsExporting = true;
}

//-----------------------------------------------------------------------------------------------
void AnimMode::CreateBlend( AnimationClip const* clipIn, AnimationClip const* clipOut, int inIndex, int outIndex, int inBetweenFrames /*= 5 */ )
{
	std::string blendName = clipIn->m_name + "_To_" + clipOut->m_name + "_Blend";

	Keyframe inFrame = clipIn->m_keyframes.back();
	inFrame.m_frame = 0;
	inFrame.m_endFrame = 1;
	AnimationOffsets inOffsets = m_vertexOffsetsPerAnim[ inIndex ];
	std::vector<Vec3> inVertexOffsets = inOffsets.back();
	Pose inPose( inFrame, "in", inVertexOffsets );

	Keyframe outFrame = clipOut->m_keyframes[ 0 ];
	outFrame.m_frame = 1;
	outFrame.m_endFrame = 2;
	AnimationOffsets outOffsets = m_vertexOffsetsPerAnim[ outIndex ];
	std::vector<Vec3> outVertexOffsets = outOffsets[ 0 ];
	Pose outPose( outFrame, "out", outVertexOffsets );

	CreateAnimation( blendName, inPose );
	unsigned int blendIndex = static_cast<unsigned int>( m_storedAnimations.size() ) - 1;
	AnimationClip* blendClip = m_storedAnimations[ blendIndex ];
	CreateInterpolatedFrames( blendClip, inPose, outPose, blendIndex, inBetweenFrames );
}

//-----------------------------------------------------------------------------------------------
bool AnimMode::ExportFBX()
{
	Model* model = g_game->m_model;
	if( !model || !model->m_mesh )
	{
		return false;
	}
	Mesh* mesh = model->m_mesh;
	Skeleton* skeleton = model->m_skeleton;

	std::string filePath = g_game->m_model->GetFilePath();
	if( filePath.empty() )
	{
		filePath = g_game->m_model->m_mesh->m_name;
	}

	FbxScene* scene = g_engine->m_render->CreateOrGetFbxScene( filePath.c_str() );
	if( !scene )
	{
		ERROR_RECOVERABLE( "Error: Fbx scene could not be found" );
		return false;
	}

	FbxMesh* fbxMesh = mesh->GetNode()->GetMesh();
	// Create blend shape; Note: Do I need to clear any existing blends? probably. //---------------------------------------
	/*FbxBlendShape* blendShape = FbxBlendShape::Create( scene, "VertexAnimations" );
	fbxMesh->AddDeformer( blendShape );*/

	//// Store channels for each animation
	//std::vector<std::vector<FbxBlendShapeChannel*>> channelsPerAnimation;
	//channelsPerAnimation.resize( m_storedAnimations.size() );

	// Create anim stacks
	for( unsigned int animIndex = 0; animIndex < m_storedAnimations.size(); animIndex++ )
	{
		AnimationClip& currentAnim = *m_storedAnimations[ animIndex ];
		if( currentAnim.m_needsExporting )
		{
			std::string deformerName = currentAnim.m_name + "_VertexAnimations";
			FbxBlendShape* blendShape = FbxBlendShape::Create( scene, deformerName.c_str() );
			fbxMesh->AddDeformer( blendShape );

			ExportAnimation( scene, blendShape, mesh, skeleton, currentAnim, animIndex );
		}
	}

	//	Create the Exporter
	FbxManager* fbxManager = g_engine->m_render->GetFbxManager();
	FbxExporter* fbxExporter = FbxExporter::Create( fbxManager, "Exporter" );
	std::string exportPath = "Data/Models/Demo.fbx";

	int fileFormat = fbxManager->GetIOPluginRegistry()->GetNativeWriterFormat();
	if( !fbxExporter->Initialize( exportPath.c_str(), fileFormat, fbxManager->GetIOSettings() ) )
	{
		fbxExporter->Destroy();
		return false;
	}

	// Export
	bool result = fbxExporter->Export( scene );

	// Check result TO-DO: Add a success message? //--------------------------------------- 
	if( !result )
	{
		ERROR_RECOVERABLE( fbxExporter->GetStatus().GetErrorString() );
	}

	fbxExporter->Destroy();
	return result;
}

//-----------------------------------------------------------------------------------------------
bool AnimMode::ExportAnimation( FbxScene* scene, FbxBlendShape* blendShape, Mesh* mesh, Skeleton* skeleton, AnimationClip& animation, unsigned int animIndex )
{
	FbxAnimStack* animStack = FbxAnimStack::Create( scene, animation.m_name.c_str() );
	FbxAnimLayer* animLayer = FbxAnimLayer::Create( scene, "Base" );
	if( !animStack )
	{
		ERROR_RECOVERABLE( "Error: Something went wrong with the creating of the FbxAnimStack" );
		return false;
	}
	if( !animLayer )
	{
		ERROR_RECOVERABLE( "Error: Something went wrong with the creating of the FbxAnimLayer" );
		return false;
	}

	animStack->AddMember( animLayer );
	scene->SetCurrentAnimationStack( animStack );

	FbxTime startTime;
	startTime.SetSecondDouble( 0.0 );
	FbxTime endTime;
	endTime.SetSecondDouble( 0.0 );

	FbxMesh* fbxMesh = mesh->GetNode()->GetMesh();
	if( !fbxMesh )
	{
		ERROR_RECOVERABLE( "Error: FbxMesh could not be found" );
		return false;
	}

	if( animation.m_framesPerSecond > 0 )
	{
		// Export keyframes
		std::vector<FbxBlendShapeChannel*> channels;
		
		// First Pass: Export all skeletal animation and create all blend shape channels
		for( unsigned int frameIndex = 0; frameIndex < animation.m_keyframes.size(); frameIndex++ )
		{
			// Adds a keyframe and writes skeletal animation information
			Keyframe& keyframe = animation.m_keyframes[ frameIndex ];
			if( skeleton )
			{
				AddFbxKeyframe( animLayer, skeleton, keyframe, animation.m_framesPerSecond );
			}

			// Create blend shape channel
			std::string channelName = "Anim_" + std::to_string( animIndex ) + "_Frame_" + std::to_string( keyframe.m_frame );
			FbxBlendShapeChannel* blendShapeChannel = FbxBlendShapeChannel::Create( scene, channelName.c_str() );
			blendShape->AddBlendShapeChannel( blendShapeChannel );
			channels.push_back( blendShapeChannel );

			// Create vertex animation information (target shape)
			AddMorphTarget( scene, fbxMesh, blendShapeChannel, keyframe, animIndex );
		}

		// Second Pass: Animate every channel for each frame
		for( unsigned int frameIndex = 0; frameIndex < animation.m_keyframes.size(); frameIndex++ )
		{
			FbxTime time;
			double timeAtFrame = static_cast<double>( frameIndex ) / static_cast<double>( animation.m_framesPerSecond );
			time.SetSecondDouble( timeAtFrame );

			for( unsigned int channelIndex = 0; channelIndex < channels.size(); channelIndex++ )
			{
				FbxAnimCurve* curve = channels[ channelIndex ]->DeformPercent.GetCurve( animLayer, true );

				if( !curve )
				{
					continue;
				}

				// Set the channel to be active only for its corresponding frame
				float weight = 0.f;

				if( channelIndex == frameIndex )
				{
					weight = 100.f;
				}

				curve->KeyModifyBegin();
				int keyIndex = curve->KeyAdd( time );
				curve->KeySetValue( keyIndex, weight );
				curve->KeySetInterpolation( keyIndex, FbxAnimCurveDef::eInterpolationConstant );
				curve->KeyModifyEnd();
			}
		}

		double time = static_cast<double>( animation.m_frameCount - 1 ) / static_cast<double>( animation.m_framesPerSecond );
		endTime.SetSecondDouble( time );

		DisableBlendShapeInOtherStacks( scene, blendShape, animStack );
	}

	// Set animation time span
	FbxTimeSpan timeSpan = FbxTimeSpan( startTime, endTime );
	animStack->SetLocalTimeSpan( timeSpan );

	animation.SetAnimStack( animStack );

	return true;
}

//-----------------------------------------------------------------------------------------------
void AnimMode::AddFbxKeyframe( FbxAnimLayer* layer, Skeleton* skeleton, Keyframe const& keyframe, unsigned int const& fps )
{
	for( JointPose jointPose : keyframe.m_jointPoses )
	{
		Bone* bone = skeleton->GetBoneByName( jointPose.m_name );
		if( !bone )
		{
			continue;
		}

		FbxNode* node = bone->GetNode();
		if( !node )
		{
			continue;
		}

		FbxTime time;
		double timeAtFrame = static_cast<double>( keyframe.m_frame ) / static_cast<double>( fps );
		time.SetSecondDouble( timeAtFrame );

		Vec3 position = jointPose.m_position;
		Quaternion rotation = jointPose.m_orientation;
		float scale = jointPose.m_scale;

		FbxAnimCurve* translationX = node->LclTranslation.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_X, true );
		FbxAnimCurve* translationY = node->LclTranslation.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_Y, true );
		FbxAnimCurve* translationZ = node->LclTranslation.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_Z, true );
		FbxAnimCurve* rotationX = node->LclRotation.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_X, true );
		FbxAnimCurve* rotationY = node->LclRotation.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_Y, true );
		FbxAnimCurve* rotationZ = node->LclRotation.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_Z, true );
		FbxAnimCurve* scaleX = node->LclScaling.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_X, true );
		FbxAnimCurve* scaleY = node->LclScaling.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_Y, true );
		FbxAnimCurve* scaleZ = node->LclScaling.GetCurve( layer, FBXSDK_CURVENODE_COMPONENT_Z, true );

		// Position Curves
		AddFbxKey( translationX, time, position.x );
		AddFbxKey( translationY, time, position.y );
		AddFbxKey( translationZ, time, position.z );

		// Rotation Curves
		Vec3 reorderedRotation = ConvertQuatToEulerWithFBXAMatrix( rotation );
		AddFbxKey( rotationX, time, reorderedRotation.x );
		AddFbxKey( rotationY, time, reorderedRotation.y );
		AddFbxKey( rotationZ, time, reorderedRotation.z );

		// Scaling Curves
		AddFbxKey( scaleX, time, scale );
		AddFbxKey( scaleY, time, scale );
		AddFbxKey( scaleZ, time, scale );
	}
}

//-----------------------------------------------------------------------------------------------
void AnimMode::AddFbxKey( FbxAnimCurve* curve, FbxTime const& time, float value )
{
	if( !curve )
	{
		return;
	}

	int keyIndex = curve->KeyAdd( time );

	curve->KeySetValue( keyIndex, value );
	curve->KeySetInterpolation( keyIndex, FbxAnimCurveDef::eInterpolationLinear );
}

//-----------------------------------------------------------------------------------------------
void AnimMode::AddMorphTarget( FbxScene* scene, FbxMesh* mesh, FbxBlendShapeChannel* blendShapeChannel, Keyframe const& keyframe, unsigned int animIndex )
{
	std::string shapeName = "Anim_" + std::to_string( animIndex ) +	"_FrameShape_" + std::to_string( keyframe.m_frame );
	FbxShape* shape = FbxShape::Create( scene, shapeName.c_str() );
	//shape->SetLegacyStyle( false );
	//shape->SetAbsoluteMode( true );
	shape->SetLegacyStyle( true );
	shape->SetAbsoluteMode( false );

	// Note: Change to use my Mesh instead of FbxMesh? //---------------------------------------
	int vertexCount = mesh->GetControlPointsCount();
	shape->InitControlPoints( vertexCount );
	FbxVector4* controlPoints = mesh->GetControlPoints();

	int frameIndex = keyframe.m_frame;
	std::vector<Vec3> const& vertexOffsetsIn = m_vertexOffsetsPerAnim[ animIndex ][ frameIndex ];
	std::vector<Vec3> vertexOffsets;
	MakeIndexifiedOffsets( vertexOffsets, vertexOffsetsIn );

	if( vertexOffsets.size() != vertexCount )
	{
		ERROR_RECOVERABLE( "Vertex offset count does not match FBX control point count" );
		return;
	}

	// Set target positions
	for( int vertexIndex = 0; vertexIndex < vertexCount; vertexIndex++ )
	{
		FbxVector4 basePosition = controlPoints[ vertexIndex ];
		Vec3 offset = vertexOffsets[ vertexIndex ];
		offset *= 0.053f; // Editor to shader offset conversion

		FbxVector4 targetPosition( basePosition[ 0 ] + offset.x, basePosition[ 1 ] + offset.y, basePosition[ 2 ] + offset.z, 0.f );

		shape->SetControlPointAt( targetPosition, vertexIndex );
	}

	// Add the target to the blend shape channel
	blendShapeChannel->AddTargetShape( shape, 100.0 );
}

//-----------------------------------------------------------------------------------------------
void AnimMode::DisableBlendShapeInOtherStacks( FbxScene* scene, FbxBlendShape* blendShape, FbxAnimStack* currentStack )
{
	FbxBlendShapeChannel* channel = nullptr;

	for( int channelIndex = 0; channelIndex < blendShape->GetBlendShapeChannelCount(); channelIndex++ )
	{
		channel = blendShape->GetBlendShapeChannel( channelIndex );

		int stackCount = scene->GetSrcObjectCount<FbxAnimStack>();

		for( int stackIndex = 0; stackIndex < stackCount; stackIndex++ )
		{
			FbxAnimStack* stack = scene->GetSrcObject<FbxAnimStack>( stackIndex );

			if( stack == currentStack )
			{
				continue;
			}

			FbxAnimLayer* layer = stack->GetMember<FbxAnimLayer>( 0 );
			if( !layer )
			{
				continue;
			}

			FbxAnimCurve* curve =
				channel->DeformPercent.GetCurve( layer, true );

			if( !curve )
			{
				continue;
			}

			FbxTime startTime;
			startTime.SetSecondDouble( 0.0 );

			curve->KeyModifyBegin();

			int keyIndex = curve->KeyAdd( startTime );
			curve->KeySetValue( keyIndex, 0.f );
			curve->KeySetInterpolation(
				keyIndex,
				FbxAnimCurveDef::eInterpolationConstant );

			curve->KeyModifyEnd();
		}
	}
}

//-----------------------------------------------------------------------------------------------
void AnimMode::SetVertexOffsetBuffer()
{
	if( m_storedAnimations.empty() )
	{
		return;
	}

	AnimationClip* animation = m_storedAnimations[ m_currentAnimIndex ];
	AnimationOffsets animOffsets = m_vertexOffsetsPerAnim[ m_currentAnimIndex ];

	if( m_vertexOffsetBuffer )
	{
		delete m_vertexOffsetBuffer;
		m_vertexOffsetBuffer = nullptr;
	}

	std::vector<Vec3> clipVertexOffsetBuffer;
	unsigned int frameCount = animation->m_frameCount;

	size_t fullSize = 0;
	for( unsigned int frameIndex = 0; frameIndex < frameCount; frameIndex++ )
	{
		fullSize += animOffsets[ frameIndex ].size();
	}
	clipVertexOffsetBuffer.reserve( fullSize );

	for( unsigned int frameIndex = 0; frameIndex < frameCount; frameIndex++ )
	{
		std::vector<Vec3> const& frameOffsets = animOffsets[ frameIndex ];

		clipVertexOffsetBuffer.insert( clipVertexOffsetBuffer.end(), 
										frameOffsets.begin(),
										frameOffsets.end() );
	}

	m_vertexOffsetBuffer = new StructuredBuffer( g_engine->m_render->GetDevice(),
													static_cast<unsigned int>( clipVertexOffsetBuffer.size() ),
													sizeof( Vec3 ) );

	m_vertexOffsetBuffer->Create( clipVertexOffsetBuffer.data() );
	g_engine->m_render->BindStructuredBuffer( 7, m_vertexOffsetBuffer );
}

//-----------------------------------------------------------------------------------------------
void AnimMode::MakeIndexifiedOffsets( std::vector<Vec3>& vertexOffsetsOut, std::vector<Vec3> const& vertexOffsetsIn )
{
	/*Model* model = g_game->m_model;
	if( !model || !model->m_mesh )
	{
		return;
	}

	SkinVertexList vertsCopy = model->m_mesh->m_vertices;
	SkinVertexList newVertexList;

	if( vertsCopy.size() != vertexOffsetsIn.size() )
	{
		ERROR_RECOVERABLE( "Error: MakeIndexifiedOffsets; vertices and offsets mismatch" );
		return;
	}

	for( int i = 0; i < static_cast<int>( vertsCopy.size() ); i++ )
	{
		bool wasVertFound = false;

		for( int j = 0; j < static_cast<int>( newVertexList.size() ); j++ )
		{
			if( vertsCopy[ i ].ComparePosAndWeight( newVertexList[ j ] ) )
			{
				wasVertFound = true;
				break;
			}
		}

		if( !wasVertFound )
		{
			newVertexList.push_back( vertsCopy[ i ] );
			vertexOffsetsOut.push_back( vertexOffsetsIn[ i ] );
		}
	}*/

	Model* model = g_game->m_model;
	if( !model || !model->m_mesh )
	{
		return;
	}

	Mesh* mesh = model->m_mesh;

	FbxMesh* fbxMesh = mesh->GetNode()->GetMesh();
	if( !fbxMesh )
	{
		return;
	}

	int numControlPoints = fbxMesh->GetControlPointsCount();

	if( mesh->m_vertices.size() != vertexOffsetsIn.size() ||
		mesh->m_vertices.size() != mesh->m_fbxControlPointIndices.size() )
	{
		ERROR_RECOVERABLE( "Error: MakeIndexifiedOffsets; vertices and offsets mismatch" );
		return;
	}

	vertexOffsetsOut.assign( numControlPoints, Vec3() );

	std::vector<int> offsetCounts( numControlPoints, 0 );

	for( int vertexIndex = 0; vertexIndex < static_cast<int>( mesh->m_vertices.size() ); vertexIndex++ )
	{
		int controlPointIndex = mesh->m_fbxControlPointIndices[ vertexIndex ];

		vertexOffsetsOut[ controlPointIndex ] += vertexOffsetsIn[ vertexIndex ];
		offsetCounts[ controlPointIndex ]++;
	}

	for( int controlPointIndex = 0; controlPointIndex < numControlPoints; controlPointIndex++ )
	{
		if( offsetCounts[ controlPointIndex ] > 0 )
		{
			vertexOffsetsOut[ controlPointIndex ] /= static_cast<float>( offsetCounts[ controlPointIndex ] );
		}
	}

}