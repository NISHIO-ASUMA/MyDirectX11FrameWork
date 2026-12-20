//=========================================================
//
// キャラクターが光るコンポーネント [ character_glow_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/character_glow_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "utility/tween.h"

//=========================================================
// コンストラクタ
//=========================================================
CCharacterGlowComponent::CCharacterGlowComponent(const CGhostRenderer::Style& style) : CComponent(),
m_style(style),
m_nTime(0),
m_nLife(0),
m_nFadeIn(0),
m_nFadeOut(0),
m_isGlow(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CCharacterGlowComponent::~CCharacterGlowComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CCharacterGlowComponent::Init(void)
{
	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CCharacterGlowComponent::Uninit(void)
{

}
//=========================================================
// 更新処理
//=========================================================
void CCharacterGlowComponent::Update(void)
{
	if (!m_isGlow) return;

	m_nTime++;

	// 時間が来たら消す
	if (m_nLife > 0 && m_nTime >= m_nLife) m_isGlow = false;
}
//=========================================================
// 描画処理 ( 動いた後の今の姿を渡す )
//=========================================================
void CCharacterGlowComponent::Draw(void)
{
	if (!m_isGlow) return;

	const float fRate = GetRate();
	if (fRate <= 0.0f) return;

	// 強さは透明度に掛ける ( 加算なので薄くなる )
	CGhostRenderer::Style style = m_style;
	style.col.a *= fRate;
	CGhostRenderer::GetInstance()->AddObject(GetOwner(), style);
}
//=========================================================
// 時間を決めて光らせる
//=========================================================
void CCharacterGlowComponent::Start(int nFrame, const D3DXCOLOR& col, int nFadeIn, int nFadeOut)
{
	m_style.col = col;
	m_nTime = 0;
	m_nLife = (std::max)(0, nFrame);
	m_nFadeIn = (std::max)(0, nFadeIn);
	m_nFadeOut = (std::max)(0, nFadeOut);
	m_isGlow = true;
}
//=========================================================
// 今からだんだん弱くして消す
//=========================================================
void CCharacterGlowComponent::Stop(void)
{
	if (!m_isGlow) return;

	// 弱くなる時間が無ければすぐ消す
	if (m_nFadeOut <= 0)
	{
		m_isGlow = false;
		return;
	}

	// 残りの時間を、弱くなる時間ちょうどにする ( 今の強さから下がり始めるように )
	const float fRate = GetRate();
	m_nLife = m_nTime + static_cast<int>(m_nFadeOut * fRate + 0.5f);
	if (m_nLife <= m_nTime) m_isGlow = false;
}
//=========================================================
// すぐに光らせる・消す
//=========================================================
void CCharacterGlowComponent::SetGlow(bool isGlow)
{
	m_isGlow = isGlow;
	m_nTime = 0;
	m_nLife = 0;
	m_nFadeIn = 0;
	m_nFadeOut = 0;
}
//=========================================================
// 今の強さの割合
//=========================================================
float CCharacterGlowComponent::GetRate(void) const
{
	if (!m_isGlow) return 0.0f;

	float fRate = 1.0f;

	// だんだん強く
	if (m_nFadeIn > 0 && m_nTime < m_nFadeIn)
	{
		fRate = Tween::Ease(Tween::EASE_OUT_QUAD, static_cast<float>(m_nTime) / static_cast<float>(m_nFadeIn));
	}

	// だんだん弱く
	if (m_nLife > 0 && m_nFadeOut > 0)
	{
		const int nRemain = m_nLife - m_nTime;
		if (nRemain < m_nFadeOut)
		{
			const float fOut = Tween::Ease(Tween::EASE_IN_QUAD, static_cast<float>((std::max)(nRemain, 0)) / static_cast<float>(m_nFadeOut));
			fRate = (std::min)(fRate, fOut);
		}
	}

	return fRate;
}
