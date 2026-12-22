//=========================================================
//
// ロックオンのカメラシステム [ camera_lockon_system.h ]
// Author : Asuma Nishio
//
// NOTE : 自分の後ろから敵の方を見て、両方が画面に入るようにする
//        始める・終わるは CCamera::StartLockOn / EndLockOn を使う
//        自分か敵が消える時は、先に EndLockOn を呼ぶこと
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "camera/camera_system_base.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// ロックオンのカメラシステムクラスを定義
//*********************************************************
class CCameraLockOnSystem : public CCameraSystemBase
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		D3DXVECTOR3 offset = D3DXVECTOR3(0.0f, 40.0f, 0.0f);		// 自分の位置から見る所のずれ
		D3DXVECTOR3 enemyOffset = D3DXVECTOR3(0.0f, 40.0f, 0.0f);	// 敵の位置から見る所のずれ
		float fLookRate = 0.35f;		// 注視点の場所 ( 0 で自分・1 で敵 )
		float fSideAngle = 0.15f;		// 横へずらす角度 ( 自分で敵が隠れないように )
		float fMoveRate = 0.12f;		// 注視点の追いつき方 ( 1 ですぐ )
		float fTurnRate = 0.1f;			// 横の向きの追いつき方 ( 1 ですぐ )
		float fBaseDistance = 220.0f;	// くっついている時のカメラの距離
		float fDistanceRate = 0.5f;		// 敵との距離に合わせて離れる割合
		float fMaxDistance = 800.0f;	// カメラの一番遠い距離
		float fMinTurnRange = 60.0f;	// これより近い時は向きを変えない ( くるくる回らないように )
		float fMaxRange = 1200.0f;		// これより離れたら終わる ( 0 で終わらない )
	};

	CCameraLockOnSystem(CTransformComponent* pPlayer, CTransformComponent* pEnemy);
	CCameraLockOnSystem(CTransformComponent* pPlayer, CTransformComponent* pEnemy, const Desc& desc);
	~CCameraLockOnSystem() override;

	HRESULT Init(void) override;
	void Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& rot, float& fDistance) override;

	bool IsEnd(void) const override { return m_isEnd; }				// 終わったか
	CTransformComponent* GetPlayer(void) const { return m_pPlayer; }	// 自分の取得
	CTransformComponent* GetEnemy(void) const { return m_pEnemy; }	// 敵の取得
	const Desc& GetDesc(void) const { return m_desc; }				// 設定の取得

private:

	Desc m_desc;					// 設定
	CTransformComponent* m_pPlayer;	// 自分
	CTransformComponent* m_pEnemy;	// 敵
	bool m_isEnd;					// 終わったか
};
