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
class CWindComponent;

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
	void UpdateParry(void);			// パリィ
	void OnHitEnemy(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pTarget);	// プレイヤーの攻撃が敵に当たった時
	void OnJustDodge(void);			// ジャスト回避した時
	void OnHitPlayer(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir);	// 敵の攻撃がプレイヤーに届いた時 ( 弾いたか、当たったか )
	void UpdateWind(void);			// 走っている時の風
	void UpdateFall(void);			// 地面から落ちたら最初の場所へ戻す

	CGameObject* m_pPlayer;	// プレイヤー
	CGameObject* m_pEnemy;	// 敵
	CWindComponent* m_pWind;	// プレイヤーがまとう風
	int m_nNumParry;		// 弾いた数 ( 確認用 )
	int m_nNumJust;			// ジャスト回避した数 ( 確認用 )
	int m_nParryTime;		// 最後に弾いた時の、キーを押してからの時間 ( 確認用 )
	CPauseMenu m_pause;		// ポーズ画面
};
