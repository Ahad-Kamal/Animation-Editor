#include "Game/Gameplay/Game.hpp"
#include "Game/Framework/AnimSequencer.hpp"
#include "Engine/Core/Engine.hpp"
#include <algorithm>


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

	return static_cast<int>( m_animation->m_frameCount - 1 );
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

	if( m_selectedFrames.empty() )
	{
		return;
	}

	std::sort( m_selectedFrames.begin(), m_selectedFrames.end() );
	for( int i = static_cast<int>( m_selectedFrames.size() ) - 1; i >= 0; i-- )
	{
		// Erase frame
		auto animIter = m_animation->m_keyframes.erase( m_animation->m_keyframes.begin() + m_selectedFrames[ i ] );
		
		// Erase vertex offset
		if( m_currentOffsets )
		{
			m_currentOffsets->erase( m_currentOffsets->begin() + m_selectedFrames[ i ] );
		}

		// Decrement frames, increment iterator
		while( animIter != m_animation->m_keyframes.end() )
		{
			animIter->m_frame--;
			animIter->m_endFrame--;
			animIter++;
		}
	}

	m_animation->m_frameCount -= static_cast<unsigned int>( m_selectedFrames.size() );
	m_animation->m_needsExporting = true;
	m_selectedFrames.clear();

	// Update Buffer
	g_game->m_animMode.SetVertexOffsetBuffer();
}

//-----------------------------------------------------------------------------------------------
void AnimSequence::Duplicate( [[maybe_unused]] int index /*= 0*/ )
{
	if( !m_animation || !m_skeleton )
	{
		return;
	}

	Keyframe newFrame = CreateKeyframeFromPose( m_skeleton );

	auto animIter = m_animation->m_keyframes.begin() + m_currentFrame;
	newFrame.m_frame = animIter->m_frame;
	newFrame.m_endFrame = animIter->m_endFrame;

	// Insert new frame
	animIter = m_animation->m_keyframes.insert( animIter, newFrame );

	// Insert vertex offsets
	if( m_currentOffsets )
	{
		std::vector<Vec3> newOffsets = ( *m_currentOffsets )[ m_currentFrame ];
		m_currentOffsets->insert( m_currentOffsets->begin() + m_currentFrame, newOffsets );
	}

	// Update frame numbers for all subsequent frames
	animIter++;
	while( animIter != m_animation->m_keyframes.end() )
	{
		animIter->m_frame++;
		animIter->m_endFrame++;
		animIter++;
	}

	m_selectedFrames.push_back( newFrame.m_frame );
	m_animation->m_frameCount++;
	m_animation->m_needsExporting = true;

	// Update Buffer
	g_game->m_animMode.SetVertexOffsetBuffer();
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
void AnimSequence::CustomDraw( int index, ImDrawList* draw_list, const ImRect& rc, [[maybe_unused]] const ImRect& legendRect, const ImRect& clippingRect, [[maybe_unused]] const ImRect& legendClippingRect )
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

	draw_list->PushClipRect(
		ImVec2( clippingRect.Min.x, -FLT_MAX  ),
		ImVec2( clippingRect.Max.x, FLT_MAX  ),
		true
	);

	for( int frameIndex = 0; frameIndex < static_cast<int>( m_animation->m_keyframes.size() ); frameIndex++ )
	{
		Keyframe const& keyframe = m_animation->m_keyframes[ frameIndex ];

		float markerXPos = rc.Min.x + ( keyframe.m_frame - GetFrameMin() ) * frameWidth;
		Vec2 markerCenter( markerXPos, centerYPos );

		float markerSize = ( frameWidth * 0.4f < 6.f ) ? frameWidth * 0.4f : 6.f;

		// Marker selection
		ImU32 markerColor;
		auto animIter = std::find( m_selectedFrames.begin(), m_selectedFrames.end(), frameIndex );
		bool indexFound = ( animIter != m_selectedFrames.end() ) ? true : false;

		ImGuiIO& io = ImGui::GetIO();
		float mouseDistance = sqrtf( ( io.MousePos.x - markerCenter.x ) * ( io.MousePos.x - markerCenter.x ) +
			( io.MousePos.y - markerCenter.y ) * ( io.MousePos.y - markerCenter.y ) );

		InputSystem* input = g_engine->m_input;
		bool isCtrlDown = input->IsKeyDown( KEYCODE_CTRL );
		bool isShiftDown = input->IsKeyDown( KEYCODE_SHIFT );

		if( mouseDistance <= markerSize + 1.f && ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
		{
			if( isCtrlDown && isShiftDown )
			{
				m_selectedFrames.clear();
				m_selectedFrames.push_back( frameIndex );
			}
			else if( m_selectedFrames.size() == 1 && isShiftDown )
			{
				int selectedFrame = m_selectedFrames[ 0 ];
				if( frameIndex < selectedFrame )
				{
					m_selectedFrames.clear();
					for( int i = frameIndex; i <= selectedFrame; i++ )
					{
						m_selectedFrames.push_back( i );
					}
				}
				else if( frameIndex > selectedFrame )
				{
					m_selectedFrames.clear();
					for( int i = selectedFrame; i <= frameIndex; i++ )
					{
						m_selectedFrames.push_back( i );
					}
				}
			}
			else if( indexFound && isCtrlDown )
			{
				m_selectedFrames.erase( animIter );
				markerColor = IM_COL32( 0, 255, 255, 255 );
			}
			else if( indexFound )
			{
				m_selectedFrames.clear();
				m_selectedFrames.push_back( frameIndex );
				markerColor = IM_COL32( 0, 255, 255, 255 );
			}
			else if( isCtrlDown )
			{
				m_selectedFrames.push_back( frameIndex );
			}
			else
			{
				m_selectedFrames.clear();
				m_selectedFrames.push_back( frameIndex );
			}
		}
		markerColor = ( indexFound ) ? IM_COL32( 255, 200, 50, 255 ) : IM_COL32( 0, 255, 255, 255 );

		// Marker drawing
		draw_list->AddQuadFilled( ImVec2( markerCenter.x, markerCenter.y + markerSize ),
			ImVec2( markerCenter.x + markerSize, markerCenter.y ),
			ImVec2( markerCenter.x, markerCenter.y - markerSize ),
			ImVec2( markerCenter.x - markerSize, markerCenter.y ),
			markerColor );
	}

	draw_list->PopClipRect();
}
