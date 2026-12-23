//=========================================================
//
// 画面のブラーコンポーネント [ blur_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/blur_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/camera.h"
#include "core/blur_renderer.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "utility/tween.h"

//=========================================================
// コンストラクタ
//=========================================================
CBlurComponent::CBlurComponent(const Desc& desc) : CComponent(),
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
CBlurComponent::~CBlurComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CBlurComponent::Init(void)
{
	// 位置を中心にする時だけ空間情報が必要
	GetOwner()->TryGetComponent(m_pTransform);
	if (m_desc.isUseWorldPos && m_pTransform == nullptr)
	{
		OutputDebugStringA("[CBlurComponent] 位置を中心にする時は CTransformComponent を先に付けてください\n");
		return E_FAIL;
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CBlurComponent::Uninit(void)
{
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CBlurComponent::Update(void)
{
	CGameObject* pOwner = GetOwner();
	if (pOwner->IsDeath()) return;

	m_nTime++;

	// 時間が来たら消える
	if (m_desc.nLife > 0 && m_nTime > m_desc.nLife)
	{
		pOwner->SetDeath();
		return;
	}

	// 今の強さ ( 始まりと終わりはだんだん変わる )
	const float fRate = GetRate();
	if (fRate <= 0.0f) return;

	CBlurRenderer::Param param;
	param.fAlpha = m_desc.fAlpha * fRate;
	param.fScale = 1.0f + (m_desc.fScale - 1.0f) * fRate;
	param.center = m_desc.center;

	// 持ち主の位置を中心にする ( 画面に映らない時は決めた中心のまま )
	if (m_desc.isUseWorldPos)
	{
		D3DXVECTOR2 center;
		if (CalcScreenPos(m_pTransform, center)) param.center = center;
	}

	// 一番強い頼みが使われる
	CBlurRenderer::GetInstance()->Request(param);
}
//=========================================================
// 今からだんだん弱くして消す
//=========================================================
void CBlurComponent::FadeOut(void)
{
	// 残りの時間を、弱くなる時間ちょうどにする
	const int nFadeOut = (std::max)(1, m_desc.nFadeOut);
	m_desc.nLife = m_nTime + nFadeOut;
	m_desc.nFadeOut = nFadeOut;
}
//=========================================================
// 今の強さの割合
//=========================================================
float CBlurComponent::GetRate(void) const
{
	float fRate = 1.0f;

	// だんだん強く
	if (m_desc.nFadeIn > 0 && m_nTime < m_desc.nFadeIn)
	{
		fRate = Tween::Ease(Tween::EASE_OUT_QUAD, static_cast<float>(m_nTime) / static_cast<float>(m_desc.nFadeIn));
	}

	// だんだん弱く
	if (m_desc.nLife > 0 && m_desc.nFadeOut > 0)
	{
		const int nRemain = m_desc.nLife - m_nTime;
		if (nRemain < m_desc.nFadeOut)
		{
			const float fOut = Tween::Ease(Tween::EASE_IN_QUAD, static_cast<float>((std::max)(nRemain, 0)) / static_cast<float>(m_desc.nFadeOut));
			fRate = (std::min)(fRate, fOut);
		}
	}

	return fRate;
}
//=========================================================
// 位置が画面のどこに映るかを計算する
//=========================================================
bool CBlurComponent::CalcScreenPos(const CTransformComponent* pTransform, D3DXVECTOR2& outPos)
{
	if (pTransform == nullptr) return false;

	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr) return false;

	// 親も含めた位置
	const D3DXMATRIX& mtxOwner = pTransform->GetMtx();
	const D3DXVECTOR3 pos(mtxOwner._41, mtxOwner._42, mtxOwner._43);

	// カメラの後ろは使わない
	const D3DXMATRIX& mtxView = pCamera->GetView();
	const float fDepth = pos.x * mtxView._13 + pos.y * mtxView._23 + pos.z * mtxView._33 + mtxView._43;
	if (fDepth <= 0.0f) return false;

	// 画面の座標 ( -1～1 ) にする
	D3DXMATRIX mtxViewProj;
	D3DXMatrixMultiply(&mtxViewProj, &mtxView, &pCamera->GetProjection());
	D3DXVECTOR3 screen;
	D3DXVec3TransformCoord(&screen, &pos, &mtxViewProj);

	// 左上 0,0 / 右下 1,1 にする ( 画面の外でも少しはみ出すくらいまで使う )
	outPos.x = screen.x * 0.5f + 0.5f;
	outPos.y = 0.5f - screen.y * 0.5f;
	outPos.x = (std::min)(1.5f, (std::max)(-0.5f, outPos.x));
	outPos.y = (std::min)(1.5f, (std::max)(-0.5f, outPos.y));
	return true;
}
