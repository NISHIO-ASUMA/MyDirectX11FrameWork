//=========================================================
//
// 敵の移動のコンポーネント [ enemy_move_component.h ]
// Author : Asuma Nishio
//
// NOTE : 相手を見つけたら、攻撃の届く所まで歩いて近づく
//        相手の設定・向き・攻撃は CEnemyAttackComponent がする ( 先に付けておく )
//        攻撃している時と、よろけている時は歩かない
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
class CEnemyAttackComponent;
class CMotionComponent;
class CTransformComponent;

//*********************************************************
// 敵の移動のコンポーネントクラスを定義
//*********************************************************
class CEnemyMoveComponent : public CComponent
{
public:

	//*************************
	// 設定 ( 距離は相手の中心まで )
	//*************************
	struct Desc
	{
		int nIdleMotion = 0;		// 止まっている時のモーション番号
		int nMoveMotion = 1;		// 歩くモーション番号
		int nRestFrame = 30;		// 攻撃した後・よろけた後に、歩き出すまでの時間
		float fMoveSpeed = 2.4f;	// 1フレームに歩く距離 ( モーションの足の動きに合わせると滑って見えない )
		float fMoveRate = 0.15f;	// 速さの変わり方 ( 1 ですぐその速さになる )
		float fFindRange = 600.0f;	// 相手を見つける距離
		float fLoseRange = 900.0f;	// 相手を見失う距離
		float fStartRange = 85.0f;	// これより離れたら歩き出す ( 攻撃の届く距離より大きくしない )
		float fStopRange = 70.0f;	// ここまで近づいたら止まる
	};

	CEnemyMoveComponent();
	explicit CEnemyMoveComponent(const Desc& desc);
	~CEnemyMoveComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	bool IsMove(void) const { return m_isMove; }		// 歩いているか
	bool IsFind(void) const { return m_isFind; }		// 相手を見つけているか
	const Desc& GetDesc(void) const { return m_desc; }	// 設定の取得

private:

	bool CheckMove(void);			// 歩くかを決める
	void SetMove(bool isMove);		// 歩く・止まるを切り替える
	void UpdatePosition(void);		// 向いている方へ進む

	Desc m_desc;						// 設定
	CTransformComponent* m_pTransform;	// 自分の空間情報
	CMotionComponent* m_pMotion;		// 自分のモーション
	CEnemyAttackComponent* m_pAttack;	// 自分の攻撃
	float m_fSpeed;						// 今の速さ
	bool m_isMove;						// 歩いているか
	bool m_isFind;						// 相手を見つけているか
};
