//=========================================================
//
// メッシュシリンダーのコンポーネント [ mesh_cylinder_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/mesh_cylinder_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CMeshCylinderComponent::CMeshCylinderComponent(const Mesh::CylinderParam& cylinder, const Mesh::Desc& desc) : CMeshComponent(desc),
m_cylinder(cylinder)
{
	// 周りは3つ以上ないと筒にならない
	m_cylinder.nDivRound = (std::max)(Mesh::ClampDiv(m_cylinder.nDivRound), 3);
	m_cylinder.nDivHeight = Mesh::ClampDiv(m_cylinder.nDivHeight);
}
//=========================================================
// デストラクタ
//=========================================================
CMeshCylinderComponent::~CMeshCylinderComponent()
{

}
//=========================================================
// 分割数の設定
//=========================================================
void CMeshCylinderComponent::SetDiv(int nDivRound, int nDivHeight)
{
	m_cylinder.nDivRound = (std::max)(Mesh::ClampDiv(nDivRound), 3);
	m_cylinder.nDivHeight = Mesh::ClampDiv(nDivHeight);
	RequestRebuild();
}
//=========================================================
// 半径の設定
//=========================================================
void CMeshCylinderComponent::SetRadius(float fRadius)
{
	m_cylinder.fRadius = fRadius;
	RequestRebuild();
}
//=========================================================
// 高さの設定
//=========================================================
void CMeshCylinderComponent::SetHeight(float fHeight)
{
	m_cylinder.fHeight = fHeight;
	RequestRebuild();
}
//=========================================================
// 形の頂点とインデックスを作る
//=========================================================
void CMeshCylinderComponent::BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx)
{
	const int nDivRound = m_cylinder.nDivRound;
	const int nDivHeight = m_cylinder.nDivHeight;
	const int nNumRound = nDivRound + 1;	// 周りの頂点数 ( つなぎ目は UV のために2つ置く )
	const int nNumHeight = nDivHeight + 1;	// 縦の頂点数

	// 頂点 ( 上の段から下へ / 外から見て左から右へ )
	outVtx.resize(static_cast<size_t>(nNumRound) * nNumHeight);
	for (int nV = 0; nV < nNumHeight; nV++)
	{
		const float fRateV = static_cast<float>(nV) / nDivHeight;
		const float fY = m_cylinder.fHeight * (1.0f - fRateV);

		for (int nH = 0; nH < nNumRound; nH++)
		{
			const float fRateH = static_cast<float>(nH) / nDivRound;
			const float fAngle = D3DX_PI * 2.0f * fRateH;

			// 外向きの法線
			const D3DXVECTOR3 nor(-sinf(fAngle), 0.0f, cosf(fAngle));

			VERTEX_3D& vtx = outVtx[static_cast<size_t>(nV) * nNumRound + nH];
			vtx.pos = D3DXVECTOR3(nor.x * m_cylinder.fRadius, fY, nor.z * m_cylinder.fRadius);
			vtx.nor = nor;
			vtx.tex = D3DXVECTOR2(fRateH, fRateV);
		}
	}

	// インデックス ( 外から見て時計回り )
	outIdx.reserve(static_cast<size_t>(nDivRound) * nDivHeight * 6);
	for (int nV = 0; nV < nDivHeight; nV++)
	{
		for (int nH = 0; nH < nDivRound; nH++)
		{
			const UINT nLT = static_cast<UINT>(nV * nNumRound + nH);	// 上の左
			const UINT nRT = nLT + 1;									// 上の右
			const UINT nLB = nLT + nNumRound;							// 下の左
			const UINT nRB = nLB + 1;									// 下の右

			outIdx.push_back(nLT);
			outIdx.push_back(nRT);
			outIdx.push_back(nLB);

			outIdx.push_back(nRT);
			outIdx.push_back(nRB);
			outIdx.push_back(nLB);
		}
	}
}
