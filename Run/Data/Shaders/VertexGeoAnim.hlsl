//------------------------------------------------------------------------------------------------
struct VertexInput
{
    float3 modelPosition : POSITION;
    float4 color : COLOR;
    float2 uv : TEXCOORD;
    float3 modelTangent : TANGENT;
    float3 modelBitangent : BITANGENT;
    float3 modelNormal : NORMAL;
    uint4 jointIndices : JOINT_INDICES;
    float3 jointWeights : JOINT_WEIGHTS;
	uint   id : SV_VertexID;
};

//-----------------------------------------------------------------------------------------------
struct GeometryInput
{
    float4 clipPosition : CLIP_POSITION;
    float4 color : COLOR;
};

//------------------------------------------------------------------------------------------------
struct PixelInput
{
    float4 clipPosition : SV_Position;
    float4 color : COLOR;
};

//-----------------------------------------------------------------------------------------------
struct Light
{
    float4 c_color;
    float3 c_position;
    float LIGHT_EMPTY_PADDING0;
    float3 c_fwdDirection;
    float c_ambience;
    float c_minRadius;
    float c_maxRadius;
    float c_innerConeThreshold;
    float c_outerConeThreshold;
};

//------------------------------------------------------------------------------------------------
cbuffer PerFrameConstants : register( b1 )
{
    float c_time;
    float3 c_cameraPosition;
    int c_debugID;
    float3 PER_FRAME_EMPTY_PADDING;
};

//------------------------------------------------------------------------------------------------
cbuffer CameraConstants : register( b2 )
{
    float4x4 c_worldToCameraTransform; // View transform
    float4x4 c_cameraToRenderTransform; // Non-standard transform from game to DirectX conventions
    float4x4 c_renderToClipTransform; // Projection transform
};

//------------------------------------------------------------------------------------------------
cbuffer ModelConstants : register( b3 )
{
    float4x4 c_modelToWorldTransform; // Model transform
    float4 c_modelColor;
};

//------------------------------------------------------------------------------------------------
#define MAX_LIGHTS 8
cbuffer LightConstants : register( b8 )
{
    float4 c_sunColor;
    float3 c_sunDirection;
    int c_numLights;
    Light c_lights[ MAX_LIGHTS ];
};

//-----------------------------------------------------------------------------------------------
#define MAX_BONES 256
cbuffer SkinningConstants : register( b9 )
{
    float4x4 c_skinningMatrices[ MAX_BONES ];
    uint c_numBones;
    uint c_vertexCount;
    float2 SKIN_EMPTY_PADDING;
};

//-----------------------------------------------------------------------------------------------
cbuffer FrameConstants : register( b10 )
{
    uint c_currentFrame;
    uint c_nextFrame;
    float c_fractionBetween;
    float FRAME_EMPTY_PADDING;
}

//-----------------------------------------------------------------------------------------------
cbuffer WindowConstants : register( b11 )
{
    float c_windowWidth;
    float c_windowHeight;
    float2 WINDOW_EMPTY_PADDING;
}

//-----------------------------------------------------------------------------------------------
StructuredBuffer<float3> s_vertexAnimBuffer : register( t7 );

//-----------------------------------------------------------------------------------------------
float3 EncodeXYZtoRGB( float3 xyzInput )
{
    return ( xyzInput + 1.f ) * 0.5f;
}

//-----------------------------------------------------------------------------------------------
float3 DecodeRGBtoXYZ( float3 rgbInput )
{
    return ( rgbInput * 2.f ) - 1.f;
}

//-----------------------------------------------------------------------------------------------
float RangeMap( float inValue, float inStart, float inEnd, float outStart, float outEnd )
{
    float valueFromZeroToOne = ( inValue - inStart ) / ( inEnd - inStart );
    float outValue = outStart + valueFromZeroToOne * ( outEnd - outStart );
    return outValue;
}

//-----------------------------------------------------------------------------------------------
float SmoothStep3( float t )
{
    float partC = 3 * ( t * t ) * ( 1 - t );
    float partD = t * t * t;
    return partC + partD;
}

//-----------------------------------------------------------------------------------------------
float3 GetVertexOffset( uint vertexID )
{
    uint currentIndex = ( c_currentFrame * c_vertexCount ) + vertexID;
    float3 currentOffset = s_vertexAnimBuffer[ currentIndex ];
	
    return currentOffset;
}

//------------------------------------------------------------------------------------------------
GeometryInput VertexMain( VertexInput input )
{
    float4 modelPosition = float4( input.modelPosition, 1.f );
    float4 modelTangent = float4( input.modelTangent, 0.0f );
    float4 modelBitangent = float4( input.modelBitangent, 0.0f );
    float4 modelNormal = float4( input.modelNormal, 0.0f );
	
    float3 offset = GetVertexOffset( input.id );
    offset *= float3( 0.053f, 0.053f, 0.053f ); // test offset conversion
    modelPosition.xyz += offset;
    
    uint4 jointIndices = input.jointIndices;
    float3 jointWeights = input.jointWeights;
	
    // Don't do skinning if the vertex is not skinned
    if( jointIndices.x == 0 && jointIndices.y == 0 && jointIndices.z == 0 && jointIndices.w == 0 &&
		jointWeights.x == 0 && jointWeights.y == 0 && jointWeights.z == 0 )
    {
        float4 worldPosition = mul( c_modelToWorldTransform, modelPosition );
        float4 cameraPosition = mul( c_worldToCameraTransform, worldPosition );
        float4 renderPosition = mul( c_cameraToRenderTransform, cameraPosition );
        float4 clipPosition = mul( c_renderToClipTransform, renderPosition );

        float3 worldTangent = mul( c_modelToWorldTransform, modelTangent ).xyz;
        float3 worldBitangent = mul( c_modelToWorldTransform, modelBitangent ).xyz;
        float3 worldNormal = mul( c_modelToWorldTransform, modelNormal ).xyz;

        PixelInput vsOutput;
        vsOutput.clipPosition = clipPosition;
        vsOutput.color = input.color;
        return vsOutput;
    }
    
    float4 skinnedPosition = 0.f;
    float4 skinnedTangent = 0.f;
    float4 skinnedBitangent = 0.f;
    float4 skinnedNormal = 0.f;
	
    for( int i = 0; i < 4; i++ )
    {
        if( i != 3 )
        {
            skinnedPosition += mul( c_skinningMatrices[ jointIndices[ i ] ], modelPosition ) * jointWeights[ i ];
            skinnedTangent += mul( c_skinningMatrices[ jointIndices[ i ] ], modelTangent ) * jointWeights[ i ];
            skinnedBitangent += mul( c_skinningMatrices[ jointIndices[ i ] ], modelBitangent ) * jointWeights[ i ];
            skinnedNormal += mul( c_skinningMatrices[ jointIndices[ i ] ], modelNormal ) * jointWeights[ i ];
        }
        else
        {
            float fourthWeight = 1.f - ( jointWeights.x + jointWeights.y + jointWeights.z );
            skinnedPosition += mul( c_skinningMatrices[ jointIndices.w ], modelPosition ) * fourthWeight; 
            skinnedTangent += mul( c_skinningMatrices[ jointIndices.w ], modelTangent ) * fourthWeight;
            skinnedBitangent += mul( c_skinningMatrices[ jointIndices.w ], modelBitangent ) * fourthWeight;
            skinnedNormal += mul( c_skinningMatrices[ jointIndices.w ], modelNormal ) * fourthWeight;
        }
    }
	
    float4 worldPosition = mul( c_modelToWorldTransform, skinnedPosition );
    float4 cameraPosition = mul( c_worldToCameraTransform, worldPosition );
    float4 renderPosition = mul( c_cameraToRenderTransform, cameraPosition );
    float4 clipPosition = mul( c_renderToClipTransform, renderPosition );

    GeometryInput vsOutput;
    vsOutput.clipPosition = clipPosition;
    vsOutput.color = input.color;
    
    return vsOutput;
}

//-----------------------------------------------------------------------------------------------
[ maxvertexcount( 4 ) ]
void GeometryMain( point GeometryInput input[ 1 ], inout TriangleStream<PixelInput> gsOutput )
{
    float4 clipPosition = input[ 0 ].clipPosition;
    float pixelSize = 8.f;
    float halfSizeX = ( pixelSize / c_windowWidth ) * clipPosition.w;
    float halfSizeY = ( pixelSize / c_windowHeight ) * clipPosition.w;
    
    float4 corners[ 4 ];
    corners[ 0 ] = clipPosition + float4( -halfSizeX, -halfSizeY, 0.f, 0.f );
    corners[ 1 ] = clipPosition + float4( -halfSizeX, halfSizeY, 0.f, 0.f );
    corners[ 2 ] = clipPosition + float4( halfSizeX, -halfSizeY, 0.f, 0.f );
    corners[ 3 ] = clipPosition + float4( halfSizeX, halfSizeY, 0.f, 0.f );
    
    PixelInput vertex = ( PixelInput )0;

    // Corner 1
    vertex.clipPosition = corners[ 0 ];
    vertex.color = input[ 0 ].color;
    gsOutput.Append( vertex );
    
    // Corner 2
    vertex.clipPosition = corners[ 1 ];
    vertex.color = input[ 0 ].color;
    gsOutput.Append( vertex );
    
    // Corner 3
    vertex.clipPosition = corners[ 2 ];
    vertex.color = input[ 0 ].color;
    gsOutput.Append( vertex );
    
    // Corner 4
    vertex.clipPosition = corners[ 3 ];
    vertex.color = input[ 0 ].color;
    gsOutput.Append( vertex );
    
    gsOutput.RestartStrip();    
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( PixelInput input ) : SV_Target0
{
	// Diffuse color
    float4 surfaceColor = input.color;
    float4 modelColor = c_modelColor;
    float4 diffuseColor = surfaceColor * modelColor;
	
    // Final Color
    float4 finalColor = diffuseColor;

    return finalColor;
}