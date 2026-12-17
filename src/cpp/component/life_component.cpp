//=========================================================
//
// 寿命コンポーネント [ life_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/life_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"

//=========================================================
// コンストラクタ
//=========================================================
CLifeComponent::CLifeComponent(int nLife, std::function<void(void)> onDeath) : CComponent(),
m_onDeath(std::move(onDeath)),
m_nLife(nLife),
m_nMaxLife(nLife),
m_isPause(false)
{
	// 他のコンポーネントの更新が終わってから減らす
	SetPriority(PRIORITY_POSTCOLLISION);
}
//=========================================================
// デストラクタ
//=========================================================
CLifeComponent::~CLifeComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CLifeComponent::Init(void)
{
	if (m_nLife <= 0)
	{
		OutputDebugStringA("[CLifeComponent] 寿命は1以上にしてください\n");
		return E_FAIL;
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CLifeComponent::Uninit(void)
{
	m_onDeath = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CLifeComponent::Update(void)
{
	CGameObject* pOwner = GetOwner();
	if (m_isPause || pOwner->IsDeath()) return;

	m_nLife--;
	if (m_nLife > 0) return;

	// 寿命が尽きた
	m_nLife = 0;
	if (m_onDeath) m_onDeath();
	pOwner->SetDeath();
}
//=========================================================
// 寿命を決め直す
//=========================================================
void CLifeComponent::SetLife(int nLife)
{
	m_nLife = nLife;
	m_nMaxLife = nLife;
}
//=========================================================
// 残りの割合
//=========================================================
float CLifeComponent::GetRate(void) const
{
	if (m_nMaxLife <= 0) return 0.0f;
	return (std::max)(0.0f, static_cast<float>(m_nLife) / static_cast<float>(m_nMaxLife));
}
