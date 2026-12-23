//=========================================================
//
// 画面全体の演出コンポーネント [ screen_effect_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/screen_effect_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include "component/blur_component.h"
#include "component/transform_component.h"
#include "object/game_object.h"

//=========================================================
// コンストラクタ
//=========================================================
CScreenEffectComponent::CScreenEffectComponent() : CScreenEffectComponent(Desc())
{

}
//=========================================================
// コンストラクタ
//=========================================================
CScreenEffectComponent::CScreenEffectComponent(const Desc& desc) : CComponent(),
m_pTransform(nullptr),
m_desc(desc),
m_nTime(0)
{
	// 空間情報の行列ができてから中心を決める
	SetPriority(PRIORITY_POSTTRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CScreenEffectComponent::~CScreenEffectComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CScreenEffectComponent::Init(void)
{
	return GetOwner()->TryGetComponent(m_pTransform) ? S_OK : E_FAIL;
}
//=========================================================
// 終了処理
//=========================================================
void CScreenEffectComponent::Uninit(void)
{
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CScreenEffectComponent::Update(void)
{
	m_nTime++;

	// 色も線も終わったら消える
	if (m_nTime > (std::max)(m_desc.nColorLife, m_desc.nLineLife))
	{
		GetOwner()->SetDeath();
		return;
	}

	CScreenEffectRenderer::Param param = m_desc.param;
	param.fColorRate *= GetColorRate();
	param.fLineRate *= GetLineRate();

	// 何フレームかごとに線の並びを変えて、流れているように見せる
	param.nLineSeed = m_nTime / (std::max)(m_desc.nLineChange, 1);

	// 持ち主の位置から線を出す ( 画面に映らない時は決めた中心のまま )
	CBlurComponent::CalcScreenPos(m_pTransform, param.center);

	CScreenEffectRenderer::GetInstance()->Request(param);
}
//=========================================================
// 今の色の割合
//=========================================================
float CScreenEffectComponent::GetColorRate(void) const
{
	// 始まりは 0→1、終わりは 1→0。小さい方を使えば両方をまとめて計算できる
	const float fIn = static_cast<float>(m_nTime) / (std::max)(m_desc.nColorFadeIn, 1);
	const float fOut = static_cast<float>(m_desc.nColorLife - m_nTime) / (std::max)(m_desc.nColorFadeOut, 1);
	return std::clamp((std::min)(fIn, fOut), 0.0f, 1.0f);
}
//=========================================================
// 今の線の割合
//=========================================================
float CScreenEffectComponent::GetLineRate(void) const
{
	// 始めが一番強く、だんだん消える
	return std::clamp(1.0f - static_cast<float>(m_nTime) / (std::max)(m_desc.nLineLife, 1), 0.0f, 1.0f);
}
