//=========================================================
//
// 回避のコンポーネント [ dodge_component.h ]
// Author : Asuma Nishio
//
// NOTE : CCharacterComponent が必要 / 入力は持たないので敵にも使える
//        決めた距離を速く動き、その間だけ無敵になる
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
#include "utility/tween.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CCharacterComponent;
class CMotionComponent;

//*********************************************************
// 回避のコンポーネントクラスを定義
//*********************************************************
class CDodgeComponent : public CComponent
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		int nMotion = -1;						// 回避のモーション番号 ( -1 で再生しない )
		int nBlendFrame = 3;					// モーションの切り替えにかける時間
		float fDistance = 200.0f;				// 動く距離
		int nMoveFrame = 30;					// 動く時間 ( フレーム数 )
		int nEndFrame = 40;						// 次の行動ができるまでの時間
		int nInvincibleStart = 2;				// 無敵が始まる時間
		int nInvincibleFrame = 20;				// 無敵の長さ
		int nCoolFrame = 5;						// 終わった後、次に出せるまでの時間
		Tween::EASE ease = Tween::EASE_OUT_QUAD;	// 動き方
		bool isAfterImage = true;				// 残像を出すか
		D3DXCOLOR afterImageCol = D3DXCOLOR(0.4f, 0.7f, 1.0f, 0.6f);	// 残像の色
	};

	CDodgeComponent();
	explicit CDodgeComponent(const Desc& desc);
	~CDodgeComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	/// <summary>
	/// 回避を始める ( 地面にいる時だけ )
	/// </summary>
	/// <param name="dir">XZの向き ( 長さ0なら今向いている方 )</param>
	/// <returns>始めたら true</returns>
	bool Start(const D3DXVECTOR3& dir);

	void SetDesc(const Desc& desc) { m_desc = desc; }				// 設定の変更
	void SetMotion(int nMotion) { m_desc.nMotion = nMotion; }		// モーション番号の設定

	bool IsDodge(void) const { return m_nTime >= 0; }				// 回避中か
	bool IsInvincible(void) const;									// 無敵か ( ダメージの処理で見る )
	const Desc& GetDesc(void) const { return m_desc; }				// 設定の取得

private:

	Desc m_desc;						// 設定
	CCharacterComponent* m_pCharacter;	// 動かすキャラクター
	CMotionComponent* m_pMotion;		// モーション ( 無くても動く )
	D3DXVECTOR3 m_dir;					// 動く向き
	int m_nTime;						// 始めてからのフレーム数 ( -1 で回避していない )
	int m_nCool;						// 次に出せるまでの残り
};
