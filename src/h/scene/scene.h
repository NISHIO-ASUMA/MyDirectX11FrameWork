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
// 前方宣言
//*********************************************************
class CLoadList;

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
		MODE_BATTLEPREPARATION,	// 戦闘準備
		MODE_TEST,		// テスト
		MODE_MAX
	};

	CScene(MODE mode);
	virtual ~CScene();

	/// <summary>
	/// このシーンで使う物を読み込みリストに書く ( ロード画面の間に少しずつ読まれる )
	/// 書かなくても Init で読まれるが、その間は画面が止まる
	/// </summary>
	/// <param name="list">読み込みリスト</param>
	virtual void SetupLoad(CLoadList& /*list*/) {}

	virtual HRESULT Init(void) = 0;
	virtual void Uninit(void) = 0;
	virtual void Update(void) = 0;
	virtual void Draw(void) = 0;

	MODE GetScene(void) const { return m_Scene; }

private:

	MODE m_Scene;	// 現在のシーン
};
