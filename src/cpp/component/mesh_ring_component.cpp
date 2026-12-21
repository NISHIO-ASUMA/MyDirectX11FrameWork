//=========================================================
//
// メッシュリングのコンポーネント [ mesh_ring_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/mesh_ring_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/mesh_field_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CMeshRingComponent::CMeshRingComponent(const Mesh::RingParam& ring, const Mesh::Desc& desc) : CMeshComponent(desc),
m_ring(ring),
m_fGroundOffset(2.0f),
m_isFollowGround(false)
{
	// 周りは3つ以上ないと輪にならない
	m_ring.nDivRound = (std::max)(Mesh::ClampDiv(m_ring.nDivRound), 3);
	m_ring.nDivWidth = Mesh::ClampDiv(m_ring.nDivWidth);
}
//=========================================================
// デストラクタ
//=========================================================
CMeshRingComponent::~CMeshRingComponent()
{

}
//=========================================================
// 分割数の設定
//=========================================================
void CMeshRingComponent::SetDiv(int nDivRound, int nDivWidth)
{
	m_ring.nDivRound = (std::max)(Mesh::ClampDiv(nDivRound), 3);
	m_ring.nDivWidth = Mesh::ClampDiv(nDivWidth);
	RequestRebuild();
}
//=========================================================
// 内側・外側の半径の設定
//=========================================================
void CMeshRingComponent::SetRadius(float fInnerRadius, float fOuterRadius)
{
	m_ring.fInnerRadius = fInnerRadius;
	m_ring.fOuterRadius = fOuterRadius;
	RequestRebuild();
}
//=========================================================
// 地面の起伏・波に沿わせるか
//=========================================================
void CMeshRingComponent::SetFollowGround(bool isFollow, float fOffset)
{
	m_isFollowGround = isFollow;
	m_fGroundOffset = fOffset;
	RequestRebuild();
}
//=========================================================
// 更新処理
//=========================================================
void CMeshRingComponent::Update(void)
{
	// UV を流すなど共通の更新
	CMeshComponent::Update();

	// 地面は波や自分の移動で変わるので毎フレーム作り直す
	if (m_isFollowGround) RequestRebuild();
}
//=========================================================
// 形の頂点とインデックスを作る
//=========================================================
void CMeshRingComponent::BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx)
{
	const int nDivRound = m_ring.nDivRound;
	const int nDivWidth = m_ring.nDivWidth;
	const int nNumRound = nDivRound + 1;	// 周りの頂点数 ( つなぎ目は UV のために2つ置く )
	const int nNumWidth = nDivWidth + 1;	// 幅の頂点数

	// 頂点 ( 外側の段から内側へ / 上から見て時計回り )
	outVtx.resize(static_cast<size_t>(nNumRound) * nNumWidth);
	for (int nV = 0; nV < nNumWidth; nV++)
	{
		const float fRateV = static_cast<float>(nV) / nDivWidth;
		const float fRadius = m_ring.fOuterRadius + (m_ring.fInnerRadius - m_ring.fOuterRadius) * fRateV;

		for (int nH = 0; nH < nNumRound; nH++)
		{
			const float fRateH = static_cast<float>(nH) / nDivRound;
			const float fAngle = D3DX_PI * 2.0f * fRateH;

			VERTEX_3D& vtx = outVtx[static_cast<size_t>(nV) * nNumRound + nH];
			vtx.pos = D3DXVECTOR3(sinf(fAngle) * fRadius, 0.0f, cosf(fAngle) * fRadius);
			vtx.nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
			vtx.tex = D3DXVECTOR2(fRateH, fRateV);
		}
	}

	// インデックス ( 上から見て時計回り )
	outIdx.reserve(static_cast<size_t>(nDivRound) * nDivWidth * 6);
	for (int nV = 0; nV < nDivWidth; nV++)
	{
		for (int nH = 0; nH < nDivRound; nH++)
		{
			const UINT nLT = static_cast<UINT>(nV * nNumRound + nH);	// 外の左
			const UINT nRT = nLT + 1;									// 外の右
			const UINT nLB = nLT + nNumRound;							// 内の左
			const UINT nRB = nLB + 1;									// 内の右

			outIdx.push_back(nLT);
			outIdx.push_back(nRT);
			outIdx.push_back(nLB);

			outIdx.push_back(nRT);
			outIdx.push_back(nRB);
			outIdx.push_back(nLB);
		}
	}

	// 地面に沿わせる
	if (m_isFollowGround)
	{
		FollowGround(outVtx);
		CalcNormal(outVtx, outIdx);
	}
}
//=========================================================
// 頂点を地面の高さに合わせる
//=========================================================
void CMeshRingComponent::FollowGround(std::vector<VERTEX_3D>& vtx) const
{
	CTransformComponent* pTransform = nullptr;
	if (GetOwner() == nullptr || !GetOwner()->TryGetComponent(pTransform)) return;

	const D3DXMATRIX& mtxWorld = pTransform->GetMtx();
	D3DXMATRIX mtxInv;
	D3DXMatrixInverse(&mtxInv, nullptr, &mtxWorld);

	for (VERTEX_3D& v : vtx)
	{
		// 頂点のワールドの位置
		D3DXVECTOR3 world;
		D3DXVec3TransformCoord(&world, &v.pos, &mtxWorld);

		// 下の地面の高さ ( 地面の外はそのまま )
		CMeshFieldComponent* pField = CMeshFieldComponent::FindField(world);
		float fHeight = 0.0f;
		if (pField == nullptr || !pField->GetHeightAt(world, fHeight)) continue;

		// 地面の少し上をローカルへ戻して高さだけ使う
		world.y = fHeight + m_fGroundOffset;
		D3DXVECTOR3 local;
		D3DXVec3TransformCoord(&local, &world, &mtxInv);
		v.pos.y = local.y;
	}
}
