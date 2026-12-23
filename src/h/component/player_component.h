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
class CDodgeComponent;
class CTransformComponent;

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

	void EndAction(void) { m_isAction = false; }	// 攻撃などのモーションを途中で終わらせて、動けるようにする

	/// <summary>
	/// よろける ( 攻撃を受けた時。出している攻撃も止まる )
	/// </summary>
	/// <param name="nMotion">よろけるモーション番号</param>
	/// <param name="nFrame">動けない時間</param>
	void Stagger(int nMotion, int nFrame);

	bool IsAction(void) const;	// 攻撃などのモーション中か ( 回避中も含む )

private:

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr int BLEND_FRAME = 10;	// モーションを切り替える時のブレンド
		static constexpr float LOCKON_MIN = 30.0f;	// 敵がこれより近い時はカメラの前を使う
	};

	D3DXVECTOR3 GetInputDir(const CTransformComponent* pEnemy) const;	// 入力の向き ( ロックオン中は敵の方が前 )
	CTransformComponent* GetLockOnEnemy(void) const;					// 自分がロックオンしている敵
	void UpdateMotion(void);				// モーションの切り替え

	CCharacterComponent* m_pCharacter;	// 動かすキャラクター
	CTransformComponent* m_pTransform;	// 空間情報
	CDodgeComponent* m_pDodge;			// 回避 ( 無くても動く )
	CMotionComponent* m_pMotion;		// モーション ( 無くても動く )
	int m_nActionMotion;				// 再生中の攻撃などのモーション番号
	int m_nActionTime;					// 動けるようになるまでの残り時間 ( 0 ならモーションの最後まで )
	bool m_isAction;					// 攻撃などのモーション中か
};
