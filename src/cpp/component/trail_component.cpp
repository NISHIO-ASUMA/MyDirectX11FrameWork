//=========================================================
//
// 軌跡のコンポーネント [ trail_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/trail_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/transform_component.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// 4つの位置を通る曲線 ( p1 → p2 の間を fT で )
	D3DXVECTOR3 CatmullRom(const D3DXVECTOR3& p0, const D3DXVECTOR3& p1, const D3DXVECTOR3& p2, const D3DXVECTOR3& p3, float fT)
	{
		const float fT2 = fT * fT;
		const float fT3 = fT2 * fT;
		return ((p1 * 2.0f) + (p2 - p0) * fT + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * fT2 + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * fT3) * 0.5f;
	}

	// 色の補間
	D3DXCOLOR LerpColor(const D3DXCOLOR& from, const D3DXCOLOR& to, float fRate)
	{
		return D3DXCOLOR(
			from.r + (to.r - from.r) * fRate,
			from.g + (to.g - from.g) * fRate,
			from.b + (to.b - from.b) * fRate,
			from.a + (to.a - from.a) * fRate);
	}
}

//*********************************************************
// 静的メンバ変数
//*********************************************************
std::vector<CTrailComponent*> CTrailComponent::m_trails;

//=========================================================
// コンストラクタ
//=========================================================
CTrailComponent::CTrailComponent(const Mesh::TrailParam& trail, const Mesh::Desc& desc) : CMeshComponent(desc),
m_trail(trail),
m_points(),
m_pTarget(nullptr),
m_pStopObject(nullptr),
m_base(VECTOR3_NULL),
m_tip(VECTOR3_NULL),
m_nEmitTime(0),
m_isEmit(false),
m_isDeathOnEnd(false)
{
	// 2つ以上ないと帯にならない
	m_trail.nMaxPoint = (std::max)(m_trail.nMaxPoint, 2);
	m_trail.nDiv = (std::max)(m_trail.nDiv, 1);
	m_points.reserve(m_trail.nMaxPoint);

	// 一覧に入れる
	m_trails.push_back(this);
}
//=========================================================
// デストラクタ
//=========================================================
CTrailComponent::~CTrailComponent()
{
	// 一覧から外す
	std::erase(m_trails, this);
}
//=========================================================
// 更新処理
//=========================================================
void CTrailComponent::Update(void)
{
	// UV を流すなど共通の更新
	CMeshComponent::Update();

	// 持ち主がヒットストップ中なら一緒に止まる
	if (m_isEmit && m_pStopObject && m_pStopObject->IsHitStop()) return;

	if (m_isEmit)
	{
		// 今の位置を記録
		AddPoint();

		// 時間が来たらやめる
		if (m_nEmitTime > 0 && --m_nEmitTime == 0) m_isEmit = false;
	}
	else if (!m_points.empty())
	{
		// 古い所から1つずつ消す
		m_points.pop_back();
	}
	else if (m_isDeathOnEnd)
	{
		// 消え終わった
		GetOwner()->SetDeath();
		return;
	}

	RequestRebuild();
}
//=========================================================
// 追いかける相手の設定
//=========================================================
void CTrailComponent::SetTarget(CTransformComponent* pTarget, const D3DXVECTOR3& base, const D3DXVECTOR3& tip)
{
	m_pTarget = pTarget;
	m_base = base;
	m_tip = tip;
}
//=========================================================
// 記録を始める
//=========================================================
void CTrailComponent::Start(int nFrame)
{
	// 消えかけの古い軌跡とつながらないように消してから始める
	if (!m_isEmit) m_points.clear();

	m_nEmitTime = (std::max)(nFrame, 0);
	m_isEmit = true;
}
//=========================================================
// 記録をやめる
//=========================================================
void CTrailComponent::Stop(void)
{
	m_isEmit = false;
	m_nEmitTime = 0;
}
//=========================================================
// 決めた相手の軌跡を全部やめる
//=========================================================
void CTrailComponent::StopAll(const CGameObject* pObject)
{
	for (CTrailComponent* pTrail : m_trails)
	{
		if (pTrail->m_pStopObject == pObject) pTrail->Stop();
	}
}
//=========================================================
// 全部消す
//=========================================================
void CTrailComponent::Clear(void)
{
	m_points.clear();
	RequestRebuild();
}
//=========================================================
// 今の相手の位置を記録
//=========================================================
void CTrailComponent::AddPoint(void)
{
	if (m_pTarget == nullptr) return;

	// 相手の行列で根元と先をワールドへ
	Point point;
	const D3DXMATRIX& mtx = m_pTarget->GetMtx();
	D3DXVec3TransformCoord(&point.base, &m_base, &mtx);
	D3DXVec3TransformCoord(&point.tip, &m_tip, &mtx);

	// 先頭に入れて、多すぎたら古い所を消す
	m_points.insert(m_points.begin(), point);
	if (static_cast<int>(m_points.size()) > m_trail.nMaxPoint) m_points.pop_back();
}
//=========================================================
// 形の頂点とインデックスを作る
//=========================================================
void CTrailComponent::BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx)
{
	const int nNumPoint = static_cast<int>(m_points.size());
	if (nNumPoint < 2) return;

	// 曲線で分けた後の数
	const int nDiv = m_trail.nDiv;
	const int nNumLine = (nNumPoint - 1) * nDiv + 1;

	outVtx.resize(static_cast<size_t>(nNumLine) * 2);
	for (int nCnt = 0; nCnt < nNumLine; nCnt++)
	{
		// どの位置の間か
		const int nSeg = (std::min)(nCnt / nDiv, nNumPoint - 2);
		const float fT = static_cast<float>(nCnt - nSeg * nDiv) / nDiv;

		// 前後の位置
		const Point& p0 = m_points[(std::max)(nSeg - 1, 0)];
		const Point& p1 = m_points[nSeg];
		const Point& p2 = m_points[nSeg + 1];
		const Point& p3 = m_points[(std::min)(nSeg + 2, nNumPoint - 1)];

		// 曲線でなめらかにつなぐ
		D3DXVECTOR3 base = CatmullRom(p0.base, p1.base, p2.base, p3.base, fT);
		const D3DXVECTOR3 tip = CatmullRom(p0.tip, p1.tip, p2.tip, p3.tip, fT);

		// 古い所ほど先の方へ細くする
		const float fRate = static_cast<float>(nCnt) / (nNumLine - 1);
		const float fWidth = 1.0f + (m_trail.fTailWidth - 1.0f) * fRate;
		base = tip + (base - tip) * fWidth;

		// 色 ( 新しい所 → 古い所 )
		const D3DXCOLOR col = LerpColor(m_trail.headCol, m_trail.tailCol, fRate);

		// 先と根元の2つ
		VERTEX_3D& vtxTip = outVtx[static_cast<size_t>(nCnt) * 2];
		vtxTip.pos = tip;
		vtxTip.nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
		vtxTip.col = col;
		vtxTip.tex = D3DXVECTOR2(fRate, 0.0f);

		VERTEX_3D& vtxBase = outVtx[static_cast<size_t>(nCnt) * 2 + 1];
		vtxBase.pos = base;
		vtxBase.nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
		vtxBase.col = col;
		vtxBase.tex = D3DXVECTOR2(fRate, 1.0f);
	}

	// インデックス ( 両面描くので向きは気にしない )
	outIdx.reserve(static_cast<size_t>(nNumLine - 1) * 6);
	for (int nCnt = 0; nCnt < nNumLine - 1; nCnt++)
	{
		const UINT nTip = static_cast<UINT>(nCnt * 2);
		const UINT nBase = nTip + 1;
		const UINT nNextTip = nTip + 2;
		const UINT nNextBase = nTip + 3;

		outIdx.push_back(nTip);
		outIdx.push_back(nNextTip);
		outIdx.push_back(nBase);

		outIdx.push_back(nNextTip);
		outIdx.push_back(nNextBase);
		outIdx.push_back(nBase);
	}
}
