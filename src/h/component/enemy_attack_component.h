//=========================================================
//
// 敵の攻撃のコンポーネント [ enemy_attack_component.h ]
// Author : Asuma Nishio
//
// NOTE : 相手の方を向いて、近くにいる時に数秒おきに攻撃する
//        流れ : 待つ → 予兆の閃光 → 攻撃 → 待つ …
//        Stagger を呼ぶと、攻撃をやめてよろける
//        武器の当たり判定は、同じオブジェクトの CWeaponHitComponent を使う
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CMotionComponent;
class CTransformComponent;
class CWeaponHitComponent;

//*********************************************************
// 敵の攻撃のコンポーネントクラスを定義
//*********************************************************
class CEnemyAttackComponent : public CComponent
{
public:

	//*************************
	// 今の状態
	//*************************
	enum STATE
	{
		STATE_WAIT,		// 待っている
		STATE_WARNING,	// 予兆の閃光を出している
		STATE_ATTACK,	// 攻撃のモーション中
		STATE_STAGGER,	// よろけている
		STATE_MAX
	};

	//*************************
	// 設定 ( 時間は全部フレーム数 )
	//*************************
	struct Desc
	{
		int nIdleMotion = 0;		// 待っている時のモーション番号
		int nAttackMotion = 2;		// 攻撃のモーション番号
		int nStaggerMotion = 10;	// よろけるモーション番号
		int nInterval = 120;		// 次に攻撃するまでの時間
		int nWarningFrame = 20;		// 閃光が出てから、攻撃のモーションが始まるまでの時間
		int nHitStart = 12;			// 攻撃のモーションの何フレーム目から当たるか ( 振りかぶっている間は当てない )
		int nHitFrame = 10;			// 当たる時間
		int nStaggerFrame = 105;		// よろけている時間
		int nSlideFrame = 30;		// よろけた時に、後ろへ滑る時間
		float fSlideDistance = 90.0f;	// 後ろへ滑る距離 ( 0 で滑らない )
		float fRange = 85.0f;		// 攻撃を始める距離
		int nJustFrame = 16;		// ジャスト回避になる時間 ( 当たる何フレーム前から受け付けるか。大きいほど簡単 )
		float fJustRange = 130.0f;	// ジャスト回避になる距離 ( 近くにいないと、避けたことにならない )
		float fTurnRate = 0.08f;	// 相手の方を向く速さ ( 1 ですぐ向く )
		D3DXCOLOR trailCol = D3DXCOLOR(1.0f, 0.35f, 0.25f, 1.0f);	// 武器の軌跡の色
	};

	CEnemyAttackComponent();
	explicit CEnemyAttackComponent(const Desc& desc);
	~CEnemyAttackComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	/// <summary>
	/// よろけて後ろへ滑る ( パリィされた時。出している攻撃も止まる )
	/// </summary>
	/// <param name="fromPos">弾いた相手の位置 ( これと反対の方へ滑る )</param>
	void Stagger(const D3DXVECTOR3& fromPos);

	void SetTarget(CTransformComponent* pTarget) { m_pTarget = pTarget; }	// 攻撃する相手の設定 ( nullptr で攻撃しない )

	bool IsJustTiming(void) const;	// 今避けたらジャスト回避になるか ( もうすぐ当たる時から、振り終わるまで )

	STATE GetState(void) const { return m_state; }		// 今の状態の取得
	int GetTime(void) const { return m_nTime; }			// 今の状態になってからの時間の取得
	float GetAngle(void) const { return m_fAngle; }		// 今の向きの取得
	CTransformComponent* GetTarget(void) const { return m_pTarget; }	// 攻撃する相手の取得
	const Desc& GetDesc(void) const { return m_desc; }	// 設定の取得

private:

	void UpdateTurn(void);				// 相手の方を少しずつ向く
	void UpdateWait(void);				// 待っている時
	void UpdateWarning(void);			// 閃光を出している時
	void UpdateAttack(void);			// 攻撃中
	void UpdateStagger(void);			// よろけている時
	void UpdateSlide(void);				// 後ろへ滑る
	void ChangeState(STATE state);		// 状態を変える
	void CreateFlash(void);				// 武器に予兆の閃光を出す
	bool IsInRange(void) const;			// 相手が攻撃の届く所にいるか

	Desc m_desc;						// 設定
	CTransformComponent* m_pTransform;	// 自分の空間情報
	CMotionComponent* m_pMotion;		// 自分のモーション
	CWeaponHitComponent* m_pWeaponHit;	// 武器の当たり判定
	CTransformComponent* m_pTarget;		// 攻撃する相手
	STATE m_state;						// 今の状態
	int m_nTime;						// 今の状態になってからの時間
	D3DXVECTOR3 m_slideDir;				// 滑る向き
	float m_fAngle;						// 今の向き
	bool m_isHitStart;					// この攻撃の当たり判定をもう始めたか
};
