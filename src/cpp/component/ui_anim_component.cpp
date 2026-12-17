//=========================================================
//
// 2Dのアニメーションコンポーネント [ ui_anim_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/ui_anim_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/polygon_2d_component.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// 持ち主から探す ( 無ければ出力ウィンドウに出す )
	template<class T>
	HRESULT FindTarget(CGameObject* pOwner, T*& pTarget, const char* pName, const char* pNeed)
	{
		if (pOwner->TryGetComponent(pTarget)) return S_OK;

		OutputDebugStringA(pName);
		OutputDebugStringA(" : ");
		OutputDebugStringA(pNeed);
		OutputDebugStringA(" を先に付けてください\n");
		return E_FAIL;
	}
}

//=========================================================
// 位置 : コンストラクタ
//=========================================================
CUIPositionAnimComponent::CUIPositionAnimComponent() : CAnimComponent(),
m_pTransform(nullptr)
{

}
//=========================================================
// 位置 : デストラクタ
//=========================================================
CUIPositionAnimComponent::~CUIPositionAnimComponent()
{

}
//=========================================================
// 位置 : 初期化処理
//=========================================================
HRESULT CUIPositionAnimComponent::Init(void)
{
	return FindTarget(GetOwner(), m_pTransform, "[CUIPositionAnimComponent]", "CTransformComponent");
}
//=========================================================
// 位置 : 今の値
//=========================================================
D3DXVECTOR2 CUIPositionAnimComponent::GetCurrent(void) const
{
	if (m_pTransform == nullptr) return D3DXVECTOR2(0.0f, 0.0f);

	const D3DXVECTOR3& pos = m_pTransform->GetPos();
	return D3DXVECTOR2(pos.x, pos.y);
}
//=========================================================
// 位置 : 書き込む
//=========================================================
void CUIPositionAnimComponent::Apply(const D3DXVECTOR2& value)
{
	if (m_pTransform == nullptr) return;

	// Z ( 重なり順に使う場合など ) はそのまま
	m_pTransform->SetPosition(D3DXVECTOR3(value.x, value.y, m_pTransform->GetPos().z), false);
}

//=========================================================
// 向き : コンストラクタ
//=========================================================
CUIRotationAnimComponent::CUIRotationAnimComponent() : CAnimComponent(),
m_pTransform(nullptr),
m_isShortest(true)
{

}
//=========================================================
// 向き : デストラクタ
//=========================================================
CUIRotationAnimComponent::~CUIRotationAnimComponent()
{

}
//=========================================================
// 向き : 初期化処理
//=========================================================
HRESULT CUIRotationAnimComponent::Init(void)
{
	return FindTarget(GetOwner(), m_pTransform, "[CUIRotationAnimComponent]", "CTransformComponent");
}
//=========================================================
// 向き : 今の値
//=========================================================
float CUIRotationAnimComponent::GetCurrent(void) const
{
	return m_pTransform ? AnimHelper::QuaternionToEuler(m_pTransform->GetParameter().quaternion).z : 0.0f;
}
//=========================================================
// 向き : 書き込む
//=========================================================
void CUIRotationAnimComponent::Apply(const float& value)
{
	if (m_pTransform) m_pTransform->QuaternionYawPitchRoll(D3DXVECTOR3(0.0f, 0.0f, value));
}
//=========================================================
// 向き : 近い方へ回るように目標を直す
//=========================================================
float CUIRotationAnimComponent::AdjustTo(const float& from, const float& to) const
{
	return m_isShortest ? from + AnimHelper::NormalAngle(to - from) : to;
}

//=========================================================
// 拡大率 : コンストラクタ
//=========================================================
CUIScaleAnimComponent::CUIScaleAnimComponent() : CAnimComponent(),
m_pTransform(nullptr)
{

}
//=========================================================
// 拡大率 : デストラクタ
//=========================================================
CUIScaleAnimComponent::~CUIScaleAnimComponent()
{

}
//=========================================================
// 拡大率 : 初期化処理
//=========================================================
HRESULT CUIScaleAnimComponent::Init(void)
{
	return FindTarget(GetOwner(), m_pTransform, "[CUIScaleAnimComponent]", "CTransformComponent");
}
//=========================================================
// 拡大率 : 今の値
//=========================================================
D3DXVECTOR2 CUIScaleAnimComponent::GetCurrent(void) const
{
	if (m_pTransform == nullptr) return D3DXVECTOR2(1.0f, 1.0f);

	const D3DXVECTOR3& scale = m_pTransform->GetParameter().scale;
	return D3DXVECTOR2(scale.x, scale.y);
}
//=========================================================
// 拡大率 : 書き込む
//=========================================================
void CUIScaleAnimComponent::Apply(const D3DXVECTOR2& value)
{
	if (m_pTransform) m_pTransform->SetScaling(D3DXVECTOR3(value.x, value.y, m_pTransform->GetParameter().scale.z));
}

//=========================================================
// 大きさ : コンストラクタ
//=========================================================
CUISizeAnimComponent::CUISizeAnimComponent() : CAnimComponent(),
m_pPolygon(nullptr)
{

}
//=========================================================
// 大きさ : デストラクタ
//=========================================================
CUISizeAnimComponent::~CUISizeAnimComponent()
{

}
//=========================================================
// 大きさ : 初期化処理
//=========================================================
HRESULT CUISizeAnimComponent::Init(void)
{
	return FindTarget(GetOwner(), m_pPolygon, "[CUISizeAnimComponent]", "CPolygon2DComponent");
}
//=========================================================
// 大きさ : 今の値
//=========================================================
D3DXVECTOR2 CUISizeAnimComponent::GetCurrent(void) const
{
	return m_pPolygon ? m_pPolygon->GetSize() : D3DXVECTOR2(0.0f, 0.0f);
}
//=========================================================
// 大きさ : 書き込む
//=========================================================
void CUISizeAnimComponent::Apply(const D3DXVECTOR2& value)
{
	if (m_pPolygon) m_pPolygon->SetSize(value);
}

//=========================================================
// 色 : コンストラクタ
//=========================================================
CUIColorAnimComponent::CUIColorAnimComponent() : CAnimComponent(),
m_pPolygon(nullptr)
{

}
//=========================================================
// 色 : デストラクタ
//=========================================================
CUIColorAnimComponent::~CUIColorAnimComponent()
{

}
//=========================================================
// 色 : 初期化処理
//=========================================================
HRESULT CUIColorAnimComponent::Init(void)
{
	return FindTarget(GetOwner(), m_pPolygon, "[CUIColorAnimComponent]", "CPolygon2DComponent");
}
//=========================================================
// 色 : 今の値
//=========================================================
D3DXCOLOR CUIColorAnimComponent::GetCurrent(void) const
{
	return m_pPolygon ? m_pPolygon->GetColor() : COLOR_WHITE;
}
//=========================================================
// 色 : 書き込む
//=========================================================
void CUIColorAnimComponent::Apply(const D3DXCOLOR& value)
{
	if (m_pPolygon) m_pPolygon->SetColor(value);
}

//=========================================================
// α : コンストラクタ
//=========================================================
CUIAlphaAnimComponent::CUIAlphaAnimComponent() : CAnimComponent(),
m_pPolygon(nullptr)
{

}
//=========================================================
// α : デストラクタ
//=========================================================
CUIAlphaAnimComponent::~CUIAlphaAnimComponent()
{

}
//=========================================================
// α : 初期化処理
//=========================================================
HRESULT CUIAlphaAnimComponent::Init(void)
{
	return FindTarget(GetOwner(), m_pPolygon, "[CUIAlphaAnimComponent]", "CPolygon2DComponent");
}
//=========================================================
// α : 今の値
//=========================================================
float CUIAlphaAnimComponent::GetCurrent(void) const
{
	return m_pPolygon ? m_pPolygon->GetColor().a : 1.0f;
}
//=========================================================
// α : 書き込む
//=========================================================
void CUIAlphaAnimComponent::Apply(const float& value)
{
	if (m_pPolygon == nullptr) return;

	// RGB はそのままで透明度だけ
	D3DXCOLOR col = m_pPolygon->GetColor();
	col.a = value;
	m_pPolygon->SetColor(col);
}
