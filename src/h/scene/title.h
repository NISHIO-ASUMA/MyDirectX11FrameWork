//=========================================================
//
// タイトルシーン処理 [ title.h ]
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

//*********************************************************
// タイトルシーンクラスを定義
//*********************************************************
class CTitle final : public CScene
{
public:

	CTitle();
	~CTitle() override;

	void SetupLoad(CLoadList& list) override;
	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

private:

	void CreateBack(void);			// 背景と、流れる光の線を作る
	void CreateLogo(void);			// ロゴを作る
	void CreateButton(void);		// ボタンを作る

	CMenuList m_menu;	// ボタンの一覧
};
