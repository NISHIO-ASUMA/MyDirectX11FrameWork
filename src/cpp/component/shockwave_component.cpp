//=========================================================
//
// 衝撃波のコンポーネント [ shockwave_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/shockwave_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/mesh_ring_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CShockwaveComponent::CShockwaveComponent() : CShockwaveComponent(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CShockwaveComponent::CShockwaveComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pRing(nullptr),
m_nTime(0)
{
	// 寿命は1以上
	m_desc.nLife = (std::max)(m_desc.nLife, 1);
}
//=========================================================
// デストラクタ
//=========================================================
CShockwaveComponent::~CShockwaveComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CShockwaveComponent::Init(void)
{
	// リングが無いと広げられない
	if (!GetOwner()->TryGetComponent(m_pRing)) return E_FAIL;

	// 始めの形にしておく
	Apply(0.0f);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CShockwaveComponent::Uninit(void)
{
	m_pRing = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CShockwaveComponent::Update(void)
{
	if (IsEnd()) return;

	m_nTime++;
	Apply(GetRate());

	// 終わったら消す
	if (IsEnd() && m_desc.isDeathOnEnd)
	{
		GetOwner()->SetDeath();
	}
}
//=========================================================
// 最初からやり直す
//=========================================================
void CShockwaveComponent::Restart(void)
{
	m_nTime = 0;
	Apply(0.0f);
}
//=========================================================
// 進み具合
//=========================================================
float CShockwaveComponent::GetRate(void) const
{
	return (std::min)(static_cast<float>(m_nTime) / m_desc.nLife, 1.0f);
}
//=========================================================
// 進み具合をリングへ入れる
//=========================================================
void CShockwaveComponent::Apply(float fRate)
{
	if (m_pRing == nullptr) return;

	// 広げながら細くする
	const float fEase = Tween::Ease(m_desc.ease, fRate);
	const float fOuter = Tween::Lerp(m_desc.fStartRadius, m_desc.fEndRadius, fEase);
	const float fWidth = Tween::Lerp(m_desc.fStartWidth, m_desc.fEndWidth, fEase);
	m_pRing->SetRadius((std::max)(fOuter - fWidth, 0.0f), fOuter);

	// だんだん薄くする ( 加算なので光も一緒に弱くなる )
	const float fAlpha = m_desc.col.a * (1.0f - Tween::Ease(m_desc.fadeEase, fRate));
	m_pRing->SetColor(D3DXCOLOR(m_desc.col.r, m_desc.col.g, m_desc.col.b, fAlpha));
	m_pRing->SetEmissive(D3DXCOLOR(m_desc.col.r * m_desc.fEmissive, m_desc.col.g * m_desc.fEmissive, m_desc.col.b * m_desc.fEmissive, 0.0f));
}
