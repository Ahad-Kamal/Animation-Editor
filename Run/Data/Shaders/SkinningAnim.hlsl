// Guildhall-specific conventions we use for different CBO register numbers (b0 through b13):
//	register(b0) = Engine/System-Level constants (e.g. debug)	-- updated rarely
//	register(b1) = Per-Frame constants (e.g. time)				-- updated once per frame, maybe in Renderer::BeginFrame
//	register(b2) = Camera constants (e.g. view/proj matrices)	-- updated once in each Renderer::CameraBegin
//	register(b3) = Model constants (e.g. model matrix & tint)	-- updated once before each Renderer::DrawVertexBuffer call
//	register(b4) = Light constants (e.g. positions, colors)		-- updated typically when a Lit shader is bound
//	b5-b7 = Other Engine-reserved registers
//	b8-b13 = Other Game-specific registers

//------------------------------------------------------------------------------------------------
struct VertexInput
{
	float3 modelPosition : POSITION;
	float4 color : COLOR;
	float2 uv : TEXCOORD;
	float3 modelTangent : TANGENT;
	float3 modelBitangent : BITANGENT;
	float3 modelNormal : NORMAL;
	uint4  jointIndices : JOINT_INDICES;
	float3 jointWeights : JOINT_WEIGHTS;
	uint   id : SV_VertexID;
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
	float4x4 c_modelToWorldTransform;		// Model transform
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

//------------------------------------------------------------------------------------------------
Texture2D diffuseTexture : register( t0 );
Texture2D normalTexture : register( t1 );
Texture2D specGlossEmitTexture : register( t2 );

//-----------------------------------------------------------------------------------------------
StructuredBuffer<float3> s_vertexAnimBuffer : register( t7 );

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

//-----------------------------------------------------------------------------------------------
float3 GetVertexOffset( uint vertexID )
{
	uint currentIndex = ( c_currentFrame * c_vertexCount ) + vertexID;
	float3 currentOffset = s_vertexAnimBuffer[ currentIndex ];
	
	return currentOffset;
}

//------------------------------------------------------------------------------------------------
PixelInput VertexMain( VertexInput input )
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
        vsOutput.uv = input.uv;
        vsOutput.worldPosition = worldPosition.xyz;
        vsOutput.worldTangent = worldTangent;
        vsOutput.worldBitangent = worldBitangent;
        vsOutput.worldNormal = worldNormal;
        return vsOutput;
    }
	
	float4 skinnedPosition = 0.f;
	float4 skinnedTangent = 0.f;
	float4 skinnedBitangent = 0.f;
	float4 skinnedNormal = 0.f;
	
	for( int i = 0; i < 4; i++)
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

	float3 worldTangent = mul( c_modelToWorldTransform, skinnedTangent ).xyz;
	float3 worldBitangent = mul( c_modelToWorldTransform, skinnedBitangent ).xyz;
	float3 worldNormal = mul( c_modelToWorldTransform, skinnedNormal ).xyz;

	PixelInput vsOutput;
	vsOutput.clipPosition = clipPosition;
	vsOutput.color = input.color;
	vsOutput.uv = input.uv;
	vsOutput.worldPosition = worldPosition.xyz;
	vsOutput.worldTangent = worldTangent;
	vsOutput.worldBitangent = worldBitangent;
	vsOutput.worldNormal = worldNormal;
	return vsOutput;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( PixelInput input ) : SV_Target0
{
	// Get samples
	float4 diffuseTexel = diffuseTexture.Sample( diffuseSampler, input.uv );
    float4 normalTexel = normalTexture.Sample( normalSampler, input.uv );
	float4 specGlossEmitTexel = specGlossEmitTexture.Sample( specGlossEmitSampler, input.uv );
	float specularity = specGlossEmitTexel.r;
	float glossiness = specGlossEmitTexel.g;
	float emissive = specGlossEmitTexel.b;
	
	// Diffuse color
	float4 surfaceColor = input.color;
	float4 modelColor = c_modelColor;
	float4 diffuseColor = diffuseTexel * surfaceColor * modelColor;

	// TBN to World
	float3 worldPosition = input.worldPosition;
    float3 worldTangent = normalize( input.worldTangent );
    float3 worldBitangent = normalize( input.worldBitangent );
    float3 worldNormal = normalize( input.worldNormal );
    float3x3 tbnToWorld = float3x3( worldTangent, worldBitangent, worldNormal );

	// Micro normals
	float3 tbnMicroNormal = normalize( DecodeRGBtoXYZ( normalTexel.rgb ) );
    float3 worldMicroNormal = mul( tbnMicroNormal, tbnToWorld );	
	
	// Lighting Setup
	float3 pixelToCameraNormal = normalize( c_cameraPosition - worldPosition );
    float ambientLight = 0.1f;
    float3 ambientColor = float3( ambientLight, ambientLight, ambientLight );

    float3 totalDiffuseLighting = ambientColor;
    float3 totalSpecularLighting = float3( 0.f, 0.f, 0.f );
	float specularExponent = RangeMap( glossiness, 0.f, 1.f, 1.f, 32.f );
	float3 emissiveLighting = emissive * diffuseTexel.rgb;
	
	// Sunlight (Diffuse)
	float3 sunColor = c_sunColor.rgb;
	float sunIntensity = c_sunColor.a;
	float3 pixelToLightNormal = -c_sunDirection;
	float sunlightStrength = sunIntensity * saturate( dot( worldMicroNormal, pixelToLightNormal ) );
	
	if( c_debugID != 13 )
	{
		totalDiffuseLighting += sunColor * sunlightStrength;	  
	}
	
	// Sunlight (Specular)
	float3 halfNormal = normalize( pixelToLightNormal + pixelToCameraNormal );
    float sunSpecularDotProduct = saturate( dot( worldMicroNormal, halfNormal ) );
	float sunSpecularStrength = sunIntensity * glossiness * pow( sunSpecularDotProduct, specularExponent );
	
    if( c_debugID != 13 )
    {
        totalSpecularLighting += sunColor * sunSpecularStrength;
    }
	
    //float4 lightColor = float4( ( ambientLight + sunlightStrength ) * sunColor, 1 );
	
	int numLights = min( c_numLights, MAX_LIGHTS );
	// Point Lights and Spotlights
	for( int lightIndex = 0; lightIndex < numLights; lightIndex++ )
	{
		float3 lightPosition = c_lights[ lightIndex ].c_position;
		float4 lightColor = c_lights[ lightIndex ].c_color;
		float ambience = c_lights[ lightIndex ].c_ambience;
		float minRadius = c_lights[ lightIndex ].c_minRadius;
		float maxRadius = c_lights[ lightIndex ].c_maxRadius;
		float3 fwdDirection = c_lights[ lightIndex ].c_fwdDirection;
		float innerConeThreshold = c_lights[ lightIndex ].c_innerConeThreshold;
		float outerConeThreshold = c_lights[ lightIndex ].c_outerConeThreshold;
		
		// Diffuse
		float3 pixelToLight = lightPosition - worldPosition;
		float3 pixelToLightNormal = normalize( pixelToLight );
		float3 lightToPixelNormal = -pixelToLightNormal;
		
		float pixelToLightDistance = length( pixelToLight );
		float attenuationMultiplier = saturate( RangeMap( pixelToLightDistance, minRadius, maxRadius, 1.f, 0.f ) );
		attenuationMultiplier = SmoothStep3( attenuationMultiplier );
		float dirDotFwdValue = saturate( dot( lightToPixelNormal, fwdDirection ) );
		float penumbraMultiplier = saturate( RangeMap( dirDotFwdValue, innerConeThreshold, outerConeThreshold, 1.f, 0.f ) );
		penumbraMultiplier = SmoothStep3( penumbraMultiplier );
		
		float lightIntensity = attenuationMultiplier * penumbraMultiplier * lightColor.a;
		totalDiffuseLighting += lightColor.rgb * lightIntensity;
		
		// Specular
		float3 lightHalfNormal = normalize( pixelToLightNormal + pixelToCameraNormal );
		float lightSpecularDotProduct = saturate( dot( worldMicroNormal, lightHalfNormal ) );
		float lightSpecularStrength = lightColor.a * glossiness * pow( lightSpecularDotProduct, specularExponent );
		
		lightSpecularStrength *= attenuationMultiplier * penumbraMultiplier;
		totalSpecularLighting += lightColor.rgb * lightSpecularStrength;
	}
	
    // Final Color
    float3 finalColorRGB = ( diffuseColor.rgb * saturate( totalDiffuseLighting ) ) + ( sunColor * saturate( totalSpecularLighting ) ) + emissiveLighting;
    float4 finalColor = float4( finalColorRGB, diffuseColor.a );
	clip( finalColor.a - 0.01f );	
	
	// Debug modes
	if( c_debugID == 1 )
    {
		finalColor = diffuseTexel;
    }
    else if( c_debugID == 2 )
    {
		finalColor = normalTexel;
    }
    else if( c_debugID == 3 )
    {
        finalColor = specGlossEmitTexel;
    }
    else if( c_debugID == 4 )
    {
		finalColor.rgb = float3( input.uv.x, input.uv.y, 0 );
    }
    else if( c_debugID == 5 )
    {
		finalColor.rgb = EncodeXYZtoRGB( worldTangent.xyz );
    }
    else if( c_debugID == 6 )
    {
		finalColor.rgb = EncodeXYZtoRGB( worldBitangent.xyz );
    }
    else if( c_debugID == 7 )
    {
        finalColor.rgb = EncodeXYZtoRGB( worldNormal.xyz );
    }
    else if( c_debugID == 8 )
    {
        finalColor.rgb = EncodeXYZtoRGB( tbnMicroNormal.xyz );
    }
    else if( c_debugID == 9 )
    {
        float directionalLight = sunIntensity * saturate( dot( input.worldNormal, -c_sunDirection ) );
        float4 lightColor = float4( ( ambientLight + directionalLight ).xxx, 1 );
        finalColor.rgb = EncodeXYZtoRGB( lightColor.xyz );
    }
    else if( c_debugID == 10 )
    {
		float directionalLight = sunIntensity * saturate( dot( input.worldNormal, -c_sunDirection ) );
        finalColor.rgb = saturate( ambientColor + directionalLight );
    }
    else if( c_debugID == 11 )
    {
        finalColor.rgb = totalDiffuseLighting;
    }
	else if( c_debugID == 12 )
	{
		finalColor.rgb = totalSpecularLighting;
	}
	else if( c_debugID == 13 )
	{
		finalColor.rgb = totalDiffuseLighting + totalSpecularLighting;
	}
	
    return finalColor;
}