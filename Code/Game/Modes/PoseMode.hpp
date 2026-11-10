#pragma once
#include "Engine/3DAnimation/Animation.hpp"
#include "Engine/Core/VertexUtils.hpp"


//-----------------------------------------------------------------------------------------------
class PoseMode
{
public:
	PoseMode() = default;
	~PoseMode() = default;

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

public:
	bool m_showIK = true;
	bool m_toggleIK = false;
	bool m_drawDebug = false;
	int	m_selectedBoneIndex = -1;

	std::vector<Vec3> m_vertexOffsets;

private:
	VertexList m_debugVerts;

	std::vector<SkinnedVertex*>	m_selectedVerticies;
	std::vector<int>			m_selectedVertIndicies;
	Bone* m_selectedBone = nullptr;
};