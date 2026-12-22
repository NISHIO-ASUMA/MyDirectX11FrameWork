//=========================================================
//
// メニューボタンのファクトリー [ menu_button_factory.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/menu_button_factory.h"
#include "Factory/object_2d_factory.h"
#include "component/collision_mouse_2d_component.h"
#include "component/transform_component.h"
#include "component/ui_anim_component.h"
#include "scene/load_list.h"

//*********************************************************
// このファイル内だけで使う値と処理
//*********************************************************
namespace
{
	constexpr const char* FrameTex = "Menu/button_frame.png";	// 枠の画像
	constexpr const char* FillTex = "Menu/button_fill.png";		// 中の光の画像
	constexpr int SelectFrame = 10;								// 見た目が変わりきるまでの時間
	constexpr float SelectScale = 1.08f;						// 選んだ時の大きさ

	// 選んだ時と選んでいない時の色
	const D3DXCOLOR FrameOn = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
	const D3DXCOLOR FrameOff = D3DXCOLOR(0.6f, 0.7f, 0.8f, 0.55f);
	const D3DXCOLOR FillOn = D3DXCOLOR(0.35f, 0.65f, 1.0f, 0.75f);
	const D3DXCOLOR FillOff = D3DXCOLOR(0.35f, 0.65f, 1.0f, 0.0f);
	const D3DXCOLOR TextOn = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
	const D3DXCOLOR TextOff = D3DXCOLOR(0.6f, 0.7f, 0.8f, 0.8f);

	// 枠の子になる四角形を作る
	CGameObject* CreateChild(CGameObject* pFrame, const D3DXVECTOR2& size, const D3DXCOLOR& col, const char* pTexName, CGameObject::PRIORITY priority)
	{
		// 位置は枠の中心から見た値なので 0
		CGameObject* pChild = Object2DFactory::CreatePolygon(VECTOR3_NULL, size, col, pTexName, priority);
		if (pChild == nullptr) return nullptr;

		CTransformComponent* pParentTransform = nullptr;
		CTransformComponent* pChildTransform = nullptr;
		if (pFrame->TryGetComponent(pParentTransform) && pChild->TryGetComponent(pChildTransform))
		{
			pChildTransform->SetParent(pParentTransform);
		}

		// 色を変えるアニメーション
		pChild->AddComponent<CUIColorAnimComponent>();
		return pChild;
	}

	// 色を少しずつ変える
	void ChangeColor(CGameObject* pObject, const D3DXCOLOR& col)
	{
		CUIColorAnimComponent* pColor = nullptr;
		if (pObject && pObject->TryGetComponent(pColor)) pColor->PlayTo(col, SelectFrame, Tween::EASE_OUT_QUAD);
	}
}

//=========================================================
// ボタンを生成する
//=========================================================
MenuButtonFactory::BUTTON MenuButtonFactory::Create(const D3DXVECTOR3& pos, const Desc& desc)
{
	BUTTON button;

	// 枠
	button.pFrame = Object2DFactory::CreatePolygon(pos, desc.size, FrameOff, FrameTex, desc.priority);
	if (button.pFrame == nullptr) return BUTTON();

	button.pFrame->AddComponent<CUIColorAnimComponent>();
	button.pFrame->AddComponent<CUIScaleAnimComponent>();

	// 中の光と文字 ( 2D は作った順に重なる )
	button.pFill = CreateChild(button.pFrame, desc.size, FillOff, FillTex, desc.priority);
	button.pText = CreateChild(button.pFrame, desc.size, TextOff, desc.textTexName.c_str(), desc.priority);

	// マウス
	if (CCollisionMouse2DComponent* pMouse = button.pFrame->AddComponent<CCollisionMouse2DComponent>())
	{
		pMouse->SetHitSize(desc.hitSize);
		pMouse->SetOnEnter(desc.onEnter);
		pMouse->SetOnClick(desc.onClick);
	}

	// 画面の外から滑り込ませる
	if (desc.nSlideFrame > 0)
	{
		if (CUIPositionAnimComponent* pMove = button.pFrame->AddComponent<CUIPositionAnimComponent>())
		{
			Tween::Setting setting;
			setting.nFrame = desc.nSlideFrame;
			setting.nDelay = desc.nSlideDelay;
			setting.ease = Tween::EASE_OUT_CUBIC;

			const D3DXVECTOR2 goal(pos.x, pos.y);
			pMove->PlayFromTo(goal + desc.slideOffset, goal, setting);
		}
	}

	return button;
}
//=========================================================
// 選んだ見た目にする・戻す
//=========================================================
void MenuButtonFactory::SetSelect(const BUTTON& button, bool isSelect)
{
	ChangeColor(button.pFrame, isSelect ? FrameOn : FrameOff);
	ChangeColor(button.pFill, isSelect ? FillOn : FillOff);
	ChangeColor(button.pText, isSelect ? TextOn : TextOff);

	// 枠の大きさを変えると、子の光と文字も一緒に変わる
	CUIScaleAnimComponent* pScale = nullptr;
	if (button.pFrame && button.pFrame->TryGetComponent(pScale))
	{
		const float fScale = isSelect ? SelectScale : 1.0f;
		pScale->PlayTo(D3DXVECTOR2(fScale, fScale), SelectFrame, Tween::EASE_OUT_BACK);
	}
}
//=========================================================
// ボタンで使う画像を読み込みリストに書く
//=========================================================
void MenuButtonFactory::SetupLoad(CLoadList& list)
{
	list.AddTexture(FrameTex);
	list.AddTexture(FillTex);
}
