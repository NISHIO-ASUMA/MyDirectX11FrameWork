//=========================================================
//
// ビルボードのアニメーションコンポーネント [ billboard_anim_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/billboard_anim_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/billboard_component.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// ビルボードを探す
	HRESULT FindBillboard(CGameObject* pOwner, CBillboardComponent*& pBillboard, const char* pName)
	{
		if (pOwner->TryGetComponent(pBillboard)) return S_OK;

		OutputDebugStringA(pName);
		OutputDebugStringA(" : CBillboardComponent を先に付けてください\n");
		return E_FAIL;
	}
}

//=========================================================
// 色
//=========================================================
CBillboardColorAnimComponent::CBillboardColorAnimComponent() : CAnimComponent(),
m_pBillboard(nullptr)
{

}
CBillboardColorAnimComponent::~CBillboardColorAnimComponent()
{

}
HRESULT CBillboardColorAnimComponent::Init(void)
{
	return FindBillboard(GetOwner(), m_pBillboard, "[CBillboardColorAnimComponent]");
}
D3DXCOLOR CBillboardColorAnimComponent::GetCurrent(void) const
{
	return m_pBillboard ? m_pBillboard->GetColor() : COLOR_WHITE;
}
void CBillboardColorAnimComponent::Apply(const D3DXCOLOR& value)
{
	if (m_pBillboard) m_pBillboard->SetColor(value);
}

//=========================================================
// 透明度
//=========================================================
CBillboardAlphaAnimComponent::CBillboardAlphaAnimComponent() : CAnimComponent(),
m_pBillboard(nullptr)
{

}
CBillboardAlphaAnimComponent::~CBillboardAlphaAnimComponent()
{

}
HRESULT CBillboardAlphaAnimComponent::Init(void)
{
	return FindBillboard(GetOwner(), m_pBillboard, "[CBillboardAlphaAnimComponent]");
}
float CBillboardAlphaAnimComponent::GetCurrent(void) const
{
	return m_pBillboard ? m_pBillboard->GetColor().a : 1.0f;
}
void CBillboardAlphaAnimComponent::Apply(const float& value)
{
	if (m_pBillboard == nullptr) return;

	// 色はそのままで透明度だけ変える
	D3DXCOLOR col = m_pBillboard->GetColor();
	col.a = value;
	m_pBillboard->SetColor(col);
}

//=========================================================
// 大きさ
//=========================================================
CBillboardSizeAnimComponent::CBillboardSizeAnimComponent() : CAnimComponent(),
m_pBillboard(nullptr)
{

}
CBillboardSizeAnimComponent::~CBillboardSizeAnimComponent()
{

}
HRESULT CBillboardSizeAnimComponent::Init(void)
{
	return FindBillboard(GetOwner(), m_pBillboard, "[CBillboardSizeAnimComponent]");
}
D3DXVECTOR2 CBillboardSizeAnimComponent::GetCurrent(void) const
{
	return m_pBillboard ? m_pBillboard->GetSize() : D3DXVECTOR2(0.0f, 0.0f);
}
void CBillboardSizeAnimComponent::Apply(const D3DXVECTOR2& value)
{
	if (m_pBillboard) m_pBillboard->SetSize(value);
}

//=========================================================
// 回転
//=========================================================
CBillboardRotationAnimComponent::CBillboardRotationAnimComponent() : CAnimComponent(),
m_pBillboard(nullptr)
{

}
CBillboardRotationAnimComponent::~CBillboardRotationAnimComponent()
{

}
HRESULT CBillboardRotationAnimComponent::Init(void)
{
	return FindBillboard(GetOwner(), m_pBillboard, "[CBillboardRotationAnimComponent]");
}
float CBillboardRotationAnimComponent::GetCurrent(void) const
{
	return m_pBillboard ? m_pBillboard->GetParameter().fRotation : 0.0f;
}
void CBillboardRotationAnimComponent::Apply(const float& value)
{
	if (m_pBillboard) m_pBillboard->SetRotation(value);
}
