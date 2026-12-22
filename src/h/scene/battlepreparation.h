//=========================================================
//
// 戦闘準備シーン処理 [ battlepreparation.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "scene/scene.h"
#include "scene/menu_list.h"
#include "Factory/character_panel_factory.h"

//*********************************************************
// 戦闘準備シーンクラスを定義
//*********************************************************
class CBattlePreparation final : public CScene
{
public:

	CBattlePreparation();
	~CBattlePreparation() override;

	void SetupLoad(CLoadList& list) override;
	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

private:

	CharacterPanelFactory::Desc MakePanelDesc(void) const;	// パネルの設定を作る
	void CreateButton(void);		// 出撃・戻るボタンを作る
	void RotateCharactor(void);		// 左右キーでキャラクターを回す

	CMenuList m_menu;						// ボタンの一覧
	CharacterPanelFactory::PANEL m_panel;	// キャラクターパネル
	bool m_isSelect;						// パネルを選んでいるか
	float m_fAngle;							// キャラクターの向き
};
