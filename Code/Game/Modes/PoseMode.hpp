#pragma once
#include "Engine/3DAnimation/Animation.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
class StructuredBuffer;

//-----------------------------------------------------------------------------------------------
class PoseMode
{
public:
	PoseMode() = default;
	~PoseMode() = default;

	void Reset();
	void Shutdown();

	void Update( float deltaSeconds );
	void Render() const;
	void UpdateGUI();

	void SavePose( std::string poseName );

	//---------------------------------------
	void MakeSelection();
	std::vector<int> GetSelectedVertsIndices();
	int GetSelectedBoneIndex();

	//SkinnedVertex* GetSelectedVertex();
	//int GetSelectedVertexIndex();
	//Bone* GetSelectedBone();

	//---------------------------------------
	void SetVertexOffsetBuffer();

public:
	bool m_showIK = true;
	bool m_toggleIK = false;
	bool m_drawDebug = false;
	int	m_selectedBoneIndex = -1;

	std::vector<Vec3> m_poseVertexOffsets;

private:
	VertexList m_debugVerts;
	StructuredBuffer* m_vertexOffsetBuffer = nullptr;

	std::vector<SkinnedVertex*>	m_selectedVerticies;
	std::vector<int>			m_selectedVertIndicies;
	Bone* m_selectedBone = nullptr;
};