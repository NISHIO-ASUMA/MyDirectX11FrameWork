//=========================================================
//
// プレイヤーコンポーネント処理 [ player_component.h ]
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
#include "component/component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CCharacterComponent;
class CMotionComponent;

//*********************************************************
// プレイヤーコンポーネントクラスを定義
// ( 入力を CCharacterComponent に渡して、モーションを切り替える )
//*********************************************************
class CPlayerComponent : public CComponent
{
public:

	//*************************
	// モーションの種類 ( PlayerMotion.txt の番号 )
	//*************************
	enum MOTION
	{
		MOTION_NEUTRAL = 0,	// ニュートラル
		MOTION_MOVE,		// 移動
		MOTION_MAX
	};

	CPlayerComponent();
	~CPlayerComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	/// <summary>
	/// 攻撃などのモーションを最後まで再生する ( その間は動かない・モーションを切り替えない )
	/// </summary>
	/// <param name="nMotion">モーション番号 ( ループしない物 )</param>
	/// <param name="nBlendFrame">切り替えにかけるフレーム数</param>
	void PlayAction(int nMotion, int nBlendFrame = 5);

	bool IsAction(void) const { return m_isAction; }	// 攻撃などのモーション中か

private:

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr int BLEND_FRAME = 10;	// モーションを切り替える時のブレンド
	};

	D3DXVECTOR3 GetInputDir(void) const;	// カメラから見た入力の向き
	void UpdateMotion(void);				// モーションの切り替え

	CCharacterComponent* m_pCharacter;	// 動かすキャラクター
	CMotionComponent* m_pMotion;		// モーション ( 無くても動く )
	int m_nActionMotion;				// 再生中の攻撃などのモーション番号
	bool m_isAction;					// 攻撃などのモーション中か
};
