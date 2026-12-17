//=========================================================
//
// マウスと2Dポリゴンの当たり判定処理 [ collision_mouse_2d_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/collision_mouse_2d_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "core/manager.h"
#include "core/input.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/polygon_2d_component.h"
#include "component/ui_anim_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CCollisionMouse2DComponent::CCollisionMouse2DComponent() : CComponent(),
m_pTransform(nullptr),
m_pPolygon(nullptr),
m_pColorAnim(nullptr),
m_pScaleAnim(nullptr),
m_onClick(nullptr),
m_onEnter(nullptr),
m_onExit(nullptr),
m_hoverCol(COLOR_WHITE),
m_baseCol(COLOR_WHITE),
m_hoverScale(1.0f, 1.0f),
m_baseScale(1.0f, 1.0f),
m_nColorFrame(0),
m_nScaleFrame(0),
m_scaleEase(Tween::EASE_OUT_BACK),
m_hitSize(0.0f, 0.0f),
m_nButton(CInputMouse::MOUSE_LEFT),
m_isUseHoverColor(false),
m_isUseHoverScale(false),
m_isEnable(true),
m_isHover(false),
m_isEnter(false),
m_isExit(false),
m_isClick(false),
m_isPress(false)
{
	// 空間情報の行列ができた後に調べる
	SetPriority(PRIORITY_POSTTRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CCollisionMouse2DComponent::~CCollisionMouse2DComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CCollisionMouse2DComponent::Init(void)
{
	// 位置と大きさが必要 ( 先に付けておく )
	if (!GetOwner()->TryGetComponent(m_pTransform) || !GetOwner()->TryGetComponent(m_pPolygon))
	{
		OutputDebugStringA("[CCollisionMouse2DComponent] CTransformComponent と CPolygon2DComponent を先に付けてください\n");
		return E_FAIL;
	}

	m_baseCol = m_pPolygon->GetColor();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CCollisionMouse2DComponent::Uninit(void)
{
	m_onClick = nullptr;
	m_onEnter = nullptr;
	m_onExit = nullptr;
	m_pTransform = nullptr;
	m_pPolygon = nullptr;
	m_pColorAnim = nullptr;
	m_pScaleAnim = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CCollisionMouse2DComponent::Update(void)
{
	m_isEnter = false;
	m_isExit = false;
	m_isClick = false;
	m_isPress = false;

	if (!m_isEnable || m_pTransform == nullptr || m_pPolygon == nullptr) return;

	CInputMouse* pMouse = CManager::GetInstance()->GetMouse();
	if (pMouse == nullptr) return;

	// 乗った・外れた
	ChangeHover(IsHit(pMouse->GetMousePos()));
	if (!m_isHover) return;

	// クリック
	m_isPress = pMouse->GetPress(m_nButton);
	if (pMouse->GetTriggerDown(m_nButton))
	{
		m_isClick = true;
		if (m_onClick) m_onClick();
	}
}
//=========================================================
// カーソルが乗っている間の色
//=========================================================
void CCollisionMouse2DComponent::SetHoverColor(const D3DXCOLOR& col, int nFrame)
{
	if (m_pPolygon == nullptr) return;

	// 戻す先は今の色 ( 乗る度に取ると、戻る途中の色を拾ってずれていくため )
	if (!m_isHover) m_baseCol = m_pPolygon->GetColor();

	m_hoverCol = col;
	m_nColorFrame = (std::max)(nFrame, 0);
	m_isUseHoverColor = true;

	// すっと変える時は色のアニメーションを使う ( 無ければ付ける )
	if (m_nColorFrame > 0 && m_pColorAnim == nullptr && !GetOwner()->TryGetComponent(m_pColorAnim))
	{
		m_pColorAnim = GetOwner()->AddComponent<CUIColorAnimComponent>();
	}

	// 今乗っていればすぐに変える
	if (m_isHover) ApplyHoverColor(true);
}
//=========================================================
// カーソルが乗っている間の拡大率
//=========================================================
void CCollisionMouse2DComponent::SetHoverScale(const D3DXVECTOR2& scale, int nFrame, Tween::EASE ease)
{
	if (m_pTransform == nullptr) return;

	// 戻す先は今の拡大率
	if (!m_isHover)
	{
		const D3DXVECTOR3& now = m_pTransform->GetParameter().scale;
		m_baseScale = D3DXVECTOR2(now.x, now.y);
	}

	m_hoverScale = scale;
	m_nScaleFrame = (std::max)(nFrame, 1);
	m_scaleEase = ease;
	m_isUseHoverScale = true;

	// 拡大率のアニメーションを使う ( 無ければ付ける )
	if (m_pScaleAnim == nullptr && !GetOwner()->TryGetComponent(m_pScaleAnim))
	{
		m_pScaleAnim = GetOwner()->AddComponent<CUIScaleAnimComponent>();
	}

	// 今乗っていればすぐに変える
	if (m_isHover) ApplyHoverScale(true);
}
//=========================================================
// 判定するか
//=========================================================
void CCollisionMouse2DComponent::SetEnable(bool isEnable)
{
	m_isEnable = isEnable;

	// 止めた時は外れた扱いにして色も戻す
	if (!m_isEnable) ChangeHover(false);
}
//=========================================================
// カーソルがポリゴンの中か
//=========================================================
bool CCollisionMouse2DComponent::IsHit(const D3DXVECTOR2& mousePos) const
{
	// 当たりの大きさ
	const D3DXVECTOR2 size = (m_hitSize.x > 0.0f && m_hitSize.y > 0.0f) ? m_hitSize : m_pPolygon->GetSize();

	// カーソルをポリゴンから見た位置に直す
	D3DXMATRIX mtxInv;
	if (D3DXMatrixInverse(&mtxInv, nullptr, &m_pTransform->GetMtx()) == nullptr) return false;

	const D3DXVECTOR3 mouse(mousePos.x, mousePos.y, 0.0f);
	D3DXVECTOR3 local;
	D3DXVec3TransformCoord(&local, &mouse, &mtxInv);

	// ポリゴンは中心から半分ずつ広がっている
	return fabsf(local.x) <= size.x * HALF && fabsf(local.y) <= size.y * HALF;
}
//=========================================================
// 乗った・外れたの切り替え
//=========================================================
void CCollisionMouse2DComponent::ChangeHover(bool isHover)
{
	if (isHover == m_isHover) return;

	m_isHover = isHover;

	if (m_isHover)
	{
		// 乗った
		m_isEnter = true;

		ApplyHoverColor(true);
		ApplyHoverScale(true);

		if (m_onEnter) m_onEnter();
	}
	else
	{
		// 外れた
		m_isExit = true;

		ApplyHoverColor(false);
		ApplyHoverScale(false);

		if (m_onExit) m_onExit();
	}
}
//=========================================================
// 乗った・外れた時の色
//=========================================================
void CCollisionMouse2DComponent::ApplyHoverColor(bool isHover)
{
	if (!m_isUseHoverColor || m_pPolygon == nullptr) return;

	const D3DXCOLOR& col = isHover ? m_hoverCol : m_baseCol;

	// 途中からでも今の色から目標へ向かう
	if (m_nColorFrame > 0 && m_pColorAnim)
	{
		m_pColorAnim->PlayTo(col, m_nColorFrame, Tween::EASE_OUT_QUAD);
		return;
	}

	m_pPolygon->SetColor(col);
}
//=========================================================
// 乗った・外れた時の拡大率
//=========================================================
void CCollisionMouse2DComponent::ApplyHoverScale(bool isHover)
{
	if (!m_isUseHoverScale || m_pScaleAnim == nullptr) return;

	// 戻る時はゆっくり戻す
	if (isHover)
	{
		m_pScaleAnim->PlayTo(m_hoverScale, m_nScaleFrame, m_scaleEase);
	}
	else
	{
		m_pScaleAnim->PlayTo(m_baseScale, m_nScaleFrame, Tween::EASE_OUT_QUAD);
	}
}
