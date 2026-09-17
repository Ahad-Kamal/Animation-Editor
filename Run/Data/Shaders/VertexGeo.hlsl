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
};

//-----------------------------------------------------------------------------------------------
struct GeometryInput
{
    float4 clipPosition : SV_Position;
    float4 color : COLOR;
    float2 uv : TEXCOORD;
    float3 worldPosition : WORLD_POSITION;
    float3 worldTangent : TANGENT;
    float3 worldBitangent : BITANGENT;
    float3 worldNormal : NORMAL;
};

//------------------------------------------------------------------------------------------------
struct PixelInput
{
    float4 clipPosition : SV_Position;
    float4 color : COLOR;
    float2 uv : TEXCOORD;
    float3 worldPosition : WORLD_POSITION;
    float3 worldTangent : TANGENT;
    float3 worldBitangent : BITANGENT;
    float3 worldNormal : NORMAL;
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
cbuffer BoneConstants : register( b9 )
{
    float4x4 c_skinningMatrices[ MAX_BONES ];
    int c_numBones;
    float3 BONE_EMPTY_PADDING;
};

//------------------------------------------------------------------------------------------------
Texture2D diffuseTexture : register( t0 );
Texture2D normalTexture : register( t1 );
Texture2D specGlossEmitTexture : register( t2 );

//------------------------------------------------------------------------------------------------
SamplerState diffuseSampler : register( s0 );
SamplerState normalSampler : register( s1 );
SamplerState specGlossEmitSampler : register( s2 );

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

//------------------------------------------------------------------------------------------------
GeometryInput VertexMain( VertexInput input )
{
    float4 modelPosition = float4( input.modelPosition, 1.f );
    float4 modelTangent = float4( input.modelTangent, 0.0f );
    float4 modelBitangent = float4( input.modelBitangent, 0.0f );
    float4 modelNormal = float4( input.modelNormal, 0.0f );
	
    float4 jointIndices = input.jointIndices;
    float3 jointWeights = input.jointWeights;
	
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
            skinnedTangent += mul( c_skinningMatrices[ jointIndices.w ], modelTangent ) * fourthWeight;
            skinnedBitangent += mul( c_skinningMatrices[ jointIndices.w ], modelBitangent ) * fourthWeight;
            skinnedNormal += mul( c_skinningMatrices[ jointIndices.w ], modelNormal ) * fourthWeight;
        }
    }
	
    float4 worldPosition = mul( c_modelToWorldTransform, skinnedPosition );
    float4 cameraPosition = mul( c_worldToCameraTransform, worldPosition );
    float4 renderPosition = mul( c_cameraToRenderTransform, cameraPosition );
    float4 clipPosition = mul( c_renderToClipTransform, renderPosition );

    float3 worldTangent = mul( c_modelToWorldTransform, skinnedTangent ).xyz;
    float3 worldBitangent = mul( c_modelToWorldTransform, skinnedBitangent ).xyz;
    float3 worldNormal = mul( c_modelToWorldTransform, skinnedNormal ).xyz;

    GeometryInput vsOutput;
    vsOutput.clipPosition = clipPosition;
    vsOutput.color = input.color;
    vsOutput.uv = input.uv;
    vsOutput.worldPosition = worldPosition.xyz;
    vsOutput.worldTangent = worldTangent;
    vsOutput.worldBitangent = worldBitangent;
    vsOutput.worldNormal = worldNormal;
    return vsOutput;
}

//-----------------------------------------------------------------------------------------------


//------------------------------------------------------------------------------------------------
float4 PixelMain( PixelInput input ) : SV_Target0
{
	// Get samples
    float4 diffuseTexel = diffuseTexture.Sample( diffuseSampler, input.uv );
    float4 normalTexel = normalTexture.Sample( normalSampler, input.uv );
    float4 specGlossEmitTexel = specGlossEmitTexture.Sample( specGlossEmitSampler, input.uv );
	
	// Diffuse color
    float4 surfaceColor = input.color;
    float4 modelColor = c_modelColor;
    float4 diffuseColor = diffuseTexel * surfaceColor * modelColor;
	
    // Final Color
    float4 finalColor = diffuseColor;
    clip( finalColor.a - 0.01f );

    return finalColor;
}