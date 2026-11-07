#include "Game/Framework/AnimSequencer.hpp"


//-----------------------------------------------------------------------------------------------
// AnimSequence
int AnimSequence::GetFrameMin() const
{
	return 0;
}

//-----------------------------------------------------------------------------------------------
int AnimSequence::GetFrameMax() const
{
	if( !m_animation )
	{
		return 0;
	}

	return static_cast<int>( m_animation->m_frameCount );
}

//-----------------------------------------------------------------------------------------------
int AnimSequence::GetItemCount() const
{
	return m_animation ? 1 : 0;
}

//-----------------------------------------------------------------------------------------------
int AnimSequence::GetItemTypeCount() const
{
	return 0;
}

//-----------------------------------------------------------------------------------------------
const char* AnimSequence::GetItemLabel( [[maybe_unused]] int index ) const
{
	return "Skeleton";
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Get( int index, int** start, int** end, int* type, unsigned int* color )
{
	if( !m_animation || index < 0 || index >= GetItemCount() )
	{
		*start = nullptr;
		*end = nullptr;
		return;
	}

	//Keyframe& keyframe = m_animation->m_keyframes[ index ];

	if( start )
	{
		*start = &m_startFrame;
	}

	if( end )
	{
		*end = &m_endFrame;
	}

	if( type )
	{
		*type = 0;
	}

	if( color )
	{
		*color = 0x0F0F0F;
	}
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Add( [[maybe_unused]] int type )
{
	// This function does NOT add keyframes, that would be AnimSequence::Duplicate
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Del( int index )
{
	if( !m_animation || index < 0 || index >= GetItemCount() )
	{
		return;
	}

	if( m_selectedFrame < 0 || m_selectedFrame >= static_cast<int>( m_animation->m_keyframes.size() ) )
	{
		return;
	}

	auto animIter = m_animation->m_keyframes.erase( m_animation->m_keyframes.begin() + m_selectedFrame );
	m_animation->m_frameCount--;

	while( animIter != m_animation->m_keyframes.end() )
	{
		animIter->m_frame--;
		animIter->m_endFrame--;
		animIter++;
	}

	m_selectedFrame = -1;
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Duplicate( [[maybe_unused]] int index )
{
	if( !m_animation || !m_skeleton )
	{
		return;
	}

	Keyframe newFrame = CreateKeyframeFromPose( m_skeleton );

	auto animIter = m_animation->m_keyframes.begin() + m_currentFrame;
	newFrame.m_frame = animIter->m_frame;
	newFrame.m_endFrame = animIter->m_endFrame;

	animIter = m_animation->m_keyframes.insert( animIter, newFrame );
	animIter++;
	while( animIter != m_animation->m_keyframes.end() )
	{
		animIter->m_frame++;
		animIter->m_endFrame++;
		animIter++;
	}

	m_selectedFrame = newFrame.m_frame;
}

//-----------------------------------------------------------------------------------------------
size_t AnimSequence::GetCustomHeight( int index )
{
	if( !m_animation || index != 0 )
	{
		return 0;
	}

	return 20;
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::CustomDraw( int index, ImDrawList* draw_list, const ImRect& rc, [[maybe_unused]] const ImRect& legendRect, [[maybe_unused]] const ImRect& clippingRect, [[maybe_unused]] const ImRect& legendClippingRect )
{
	if( !m_animation || index != 0 )
	{
		return;
	}

	float timelineWidth = rc.Max.x - rc.Min.x;
	int frameRange = m_endFrame - m_startFrame;

	if( frameRange <= 0 )
	{
		return;
	}

	float frameWidth = timelineWidth / static_cast<float>( frameRange );
	float rowHeight = rc.GetHeight() - static_cast<float>( GetCustomHeight( index ) );
	//float centerYPos = ( rc.Min.y + rc.Max.y ) * 0.5f;
	float centerYPos = rc.Min.y + ( rowHeight * 0.5f );

	for( int frameIndex = 0; frameIndex < static_cast<int>( m_animation->m_keyframes.size() ); frameIndex++ )
	{
		Keyframe const& keyframe = m_animation->m_keyframes[ frameIndex ];

		float markerXPos = rc.Min.x + ( keyframe.m_frame - GetFrameMin() ) * frameWidth;
		Vec2 markerCenter( markerXPos, centerYPos );

		float markerSize = ( frameWidth * 0.4f < 6.f ) ? frameWidth * 0.4f : 6.f;
		ImU32 markerColor = ( frameIndex == m_selectedFrame ) ? IM_COL32( 255, 200, 50, 255 ) : IM_COL32( 0, 255, 255, 255 );

		// Marker selection
		ImGuiIO& io = ImGui::GetIO();
		float mouseDistance = sqrtf( ( io.MousePos.x - markerCenter.x ) * ( io.MousePos.x - markerCenter.x ) +
			( io.MousePos.y - markerCenter.y ) * ( io.MousePos.y - markerCenter.y ) );

		if( mouseDistance <= markerSize + 3.f && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
		{
			m_selectedFrame = frameIndex;
		}

		// Marker drawing
		draw_list->AddQuadFilled( ImVec2( markerCenter.x, markerCenter.y + markerSize ),
			ImVec2( markerCenter.x + markerSize, markerCenter.y ),
			ImVec2( markerCenter.x, markerCenter.y - markerSize ),
			ImVec2( markerCenter.x - markerSize, markerCenter.y ),
			markerColor );
	}
}
