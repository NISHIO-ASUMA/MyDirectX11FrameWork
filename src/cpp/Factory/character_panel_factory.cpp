//=========================================================
//
// キャラクターパネルのファクトリー [ character_panel_factory.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/character_panel_factory.h"
#include "Factory/charactor_factory.h"
#include "Factory/object_2d_factory.h"
#include "component/motion_component.h"
#include "component/transform_component.h"
#include "component/ui_anim_component.h"
#include "scene/load_list.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// パネルを画面の外から滑り込ませる
	void StartSlide(CGameObject* pPanel, const D3DXVECTOR3& pos, const CharacterPanelFactory::Desc& desc)
	{
		if (desc.nSlideFrame <= 0) return;

		CUIPositionAnimComponent* pMove = pPanel->AddComponent<CUIPositionAnimComponent>();
		if (pMove == nullptr) return;

		// 速く入ってきて、ゆっくり止まる
		Tween::Setting setting;
		setting.nFrame = desc.nSlideFrame;
		setting.nDelay = desc.nSlideDelay;
		setting.ease = Tween::EASE_OUT_CUBIC;

		const D3DXVECTOR2 goal(pos.x, pos.y);
		pMove->PlayFromTo(goal + desc.slideOffset, goal, setting);
	}

	// 名前をパネルの上に作る
	CGameObject* CreateName(CGameObject* pPanel, const CharacterPanelFactory::Desc& desc)
	{
		if (desc.nameTexName.empty()) return nullptr;

		// 位置はパネルの中心から見た値 ( 下で親子にするため )
		CGameObject* pName = Object2DFactory::CreatePolygon(D3DXVECTOR3(desc.nameOffset.x, desc.nameOffset.y, 0.0f),
			desc.nameSize, COLOR_WHITE, desc.nameTexName.c_str());
		if (pName == nullptr) return nullptr;

		// パネルの子にすると、滑り込む時も一緒に動く
		CTransformComponent* pParent = nullptr;
		CTransformComponent* pChild = nullptr;
		if (pPanel->TryGetComponent(pParent) && pName->TryGetComponent(pChild)) pChild->SetParent(pParent);

		return pName;
	}
}

//=========================================================
// キャラクターパネルを生成する ( 名前なし )
//=========================================================
CharacterPanelFactory::PANEL CharacterPanelFactory::Create(const D3DXVECTOR3& pos, const char* pMotionFile)
{
	Desc desc;
	desc.motionFile = pMotionFile ? pMotionFile : "";
	return Create(pos, desc);
}
//=========================================================
// キャラクターパネルを生成する
//=========================================================
CharacterPanelFactory::PANEL CharacterPanelFactory::Create(const D3DXVECTOR3& pos, const Desc& desc)
{
	PANEL panel;

	// 映すキャラクター ( 普通の画面には出ないので、何体作っても同じ場所でいい )
	panel.pCharactor = CharactorFactory::SimpleCharactor(VECTOR3_NULL, VECTOR3_NULL, desc.motionFile.c_str());
	if (panel.pCharactor == nullptr) return PANEL();

	CMotionComponent* pMotion = nullptr;
	if (panel.pCharactor->TryGetComponent(pMotion)) pMotion->SetMotion(desc.nMotion);

	// パネルの土台に、見た目とモデルを映す部品を付ける
	panel.pPanel = Object2DFactory::CreatePolygon(pos, desc.size);
	CModelViewComponent* pView = nullptr;
	if (panel.pPanel && panel.pPanel->AddComponent<CCharacterPanelComponent>(desc.panel))
	{
		pView = panel.pPanel->AddComponent<CModelViewComponent>(desc.view);
	}

	// 途中で失敗したら、作った物を消す
	if (pView == nullptr)
	{
		panel.pCharactor->SetDeath();
		if (panel.pPanel) panel.pPanel->SetDeath();
		return PANEL();
	}

	pView->AddObject(panel.pCharactor);

	// 名前 ( 2D は作った順に重なるので、パネルの後に作る )
	panel.pName = CreateName(panel.pPanel, desc);

	// 滑り込ませる
	StartSlide(panel.pPanel, pos, desc);

	return panel;
}
//=========================================================
// パネルを選んだ状態にする・戻す
//=========================================================
void CharacterPanelFactory::SetSelect(const PANEL& panel, bool isSelect)
{
	CCharacterPanelComponent* pPanel = nullptr;
	if (panel.pPanel && panel.pPanel->TryGetComponent(pPanel)) pPanel->SetSelect(isSelect);
}
//=========================================================
// パネルで使う物を読み込みリストに書く
//=========================================================
void CharacterPanelFactory::SetupLoad(CLoadList& list, const Desc& desc)
{
	list.AddMotion(desc.motionFile.c_str());
	if (!desc.panel.backTexName.empty()) list.AddTexture(desc.panel.backTexName.c_str());
	if (!desc.nameTexName.empty()) list.AddTexture(desc.nameTexName.c_str());
}
