//=========================================================
//
// 残像コンポーネント [ afterimage_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/afterimage_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "utility/tween.h"

//=========================================================
// 残像の光り方の初期値
//=========================================================
CGhostRenderer::Style CAfterImageComponent::MakeDefaultStyle(void)
{
	CGhostRenderer::Style style;
	style.fInflate = 0.2f;	// 体と重なってもちらつかないように少しだけ膨らませる
	style.fBase = 0.35f;	// 真ん中も少し見えるように
	return style;
}
//=========================================================
// コンストラクタ
//=========================================================
CAfterImageComponent::CAfterImageComponent(const CGhostRenderer::Style& style) : CComponent(),
m_images(),
m_style(style),
m_numImage(0),
m_nTime(0),
m_nDuration(0),
m_nInterval(3),
m_nLife(18),
m_isEmitting(false),
m_isCapture(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CAfterImageComponent::~CAfterImageComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CAfterImageComponent::Init(void)
{
	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CAfterImageComponent::Uninit(void)
{
	m_images.clear();
	m_numImage = 0;
}
//=========================================================
// 更新処理 ( 時間を進めるのはここ。姿を写すのは動いた後の Draw )
//=========================================================
void CAfterImageComponent::Update(void)
{
	// 写した姿の寿命を減らす ( 消えた物は最後の物と入れ替える )
	for (int nCnt = 0; nCnt < m_numImage;)
	{
		IMAGE& image = m_images[nCnt];
		image.nLife--;
		if (image.nLife > 0)
		{
			nCnt++;
			continue;
		}

		m_numImage--;
		if (nCnt != m_numImage) std::swap(image, m_images[m_numImage]);
	}

	// このフレームに写すか ( 出し始めのフレームから間隔ごと )
	m_isCapture = false;
	if (!m_isEmitting) return;

	if (m_nTime % m_nInterval == 0) m_isCapture = true;
	m_nTime++;

	// 出す時間が過ぎたら止める
	if (m_nDuration > 0 && m_nTime >= m_nDuration) m_isEmitting = false;
}
//=========================================================
// 描画処理
//=========================================================
void CAfterImageComponent::Draw(void)
{
	// 動いた後の今の姿を写し取る ( 配列は使い回す )
	if (m_isCapture)
	{
		m_isCapture = false;

		if (m_numImage >= static_cast<int>(m_images.size())) m_images.emplace_back();

		IMAGE& image = m_images[m_numImage];
		image.pose.clear();
		CGhostRenderer::CollectPose(GetOwner(), image.pose);
		image.nLife = m_nLife;
		image.nMaxLife = m_nLife;
		m_numImage++;
	}

	if (m_numImage <= 0) return;

	CGhostRenderer* pGhost = CGhostRenderer::GetInstance();

	// 写した姿を描く ( 古いものほど薄い )
	for (int nCnt = 0; nCnt < m_numImage; nCnt++)
	{
		const IMAGE& image = m_images[nCnt];

		// 写したばかりの姿は体とぴったり重なるので描かない
		if (image.nLife >= image.nMaxLife) continue;

		const float fRate = static_cast<float>(image.nLife) / static_cast<float>((std::max)(1, image.nMaxLife));

		CGhostRenderer::Style style = m_style;
		style.col.a *= Tween::Ease(Tween::EASE_OUT_QUAD, fRate);

		for (const auto& model : image.pose) pGhost->Add(model.nModelIdx, model.mtxWorld, style);
	}
}
//=========================================================
// 残像を出し始める
//=========================================================
void CAfterImageComponent::Start(int nFrame, const D3DXCOLOR& col, int nInterval, int nLife)
{
	m_style.col = col;
	m_nDuration = (std::max)(0, nFrame);
	m_nInterval = (std::max)(1, nInterval);
	m_nLife = (std::max)(1, nLife);
	m_nTime = 0;
	m_isEmitting = true;
}
