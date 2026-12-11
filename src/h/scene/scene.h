//=========================================================
//
// シーン処理 [ scene.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// シーンの基底クラスを定義
//*********************************************************
class CScene
{
public:

	//*************************
	// シーンの種類
	//*************************
	enum MODE
	{
		MODE_NONE,		// 何も無い
		MODE_TITLE,		// タイトル
		MODE_GAME,		// ゲーム
		MODE_RESULT,	// リザルト
		MODE_MAX
	};

	CScene(MODE mode);
	virtual ~CScene();

	virtual HRESULT Init(void) = 0;
	virtual void Uninit(void) = 0;
	virtual void Update(void) = 0;
	virtual void Draw(void) = 0;

	MODE GetScene(void) const { return m_Scene; }

private:

	MODE m_Scene;	// 現在のシーン
};
