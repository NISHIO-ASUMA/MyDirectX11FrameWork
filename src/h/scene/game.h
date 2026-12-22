//=========================================================
//
// ゲームシーン処理 [ game.h ]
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
#include "scene/pause_menu.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CGameObject;

//*********************************************************
// ゲームシーンクラスを定義
//*********************************************************
class CGame final : public CScene
{
public:

	CGame();
	~CGame() override;

	void SetupLoad(CLoadList& list) override;
	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

private:

	void CreateField(void);			// 地面を作る
	HRESULT CreatePlayer(void);		// プレイヤーと追従カメラを作る
	HRESULT CreateEnemy(void);		// 敵を作る
	void UpdateLockOn(void);		// ロックオンの切り替え
	void UpdateAttack(void);		// 攻撃
	void UpdateFall(void);			// 地面から落ちたら最初の場所へ戻す

	CGameObject* m_pPlayer;	// プレイヤー
	CGameObject* m_pEnemy;	// 敵
	CPauseMenu m_pause;		// ポーズ画面
};
