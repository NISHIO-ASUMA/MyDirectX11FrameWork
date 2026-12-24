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

	/// <summary>
	/// 攻撃などのモーションを途中で終わらせて、動けるようにする
	/// </summary>
	/// <param name="isKeepMotion">true なら、何もしない間は残りのモーション ( 構えに戻る動き ) を続ける</param>
	void EndAction(bool isKeepMotion = false) { m_isAction = false; m_isKeepMotion = isKeepMotion; }

	/// <summary>
	/// 今の攻撃を回避で止められるようにするか ( PlayAction をするたびに false に戻る )
	/// </summary>
	/// <param name="isCancel">true の間に回避を押すか、もう押してあれば、攻撃をやめて回避する</param>
	void SetDodgeCancel(bool isCancel) { m_isDodgeCancel = isCancel; }

	/// <summary>
	/// よろける ( 攻撃を受けた時。出している攻撃も止まる )
	/// </summary>
	/// <param name="nMotion">よろけるモーション番号</param>
	/// <param name="nFrame">動けない時間</param>
	void Stagger(int nMotion, int nFrame);

	/// <summary>
	/// ふだんの移動の設定 ( 使わなければ 1番のモーションと、キャラクターの元の速さのまま )
	/// </summary>
	/// <param name="nMotion">モーション番号</param>
	/// <param name="fSpeed">移動の速さ ( モーションの足の動きに合わせると滑って見えない )</param>
	void SetRun(int nMotion, float fSpeed);

	/// <summary>
	/// 左シフトを押している間だけダッシュするようにする ( SetRun も使う )
	/// </summary>
	/// <param name="nMotion">モーション番号</param>
	/// <param name="fSpeed">ダッシュの速さ</param>
	void SetDash(int nMotion, float fSpeed);

	/// <summary>
	/// C を押している間だけ歩くようにする ( SetRun も使う )
	/// </summary>
	/// <param name="nMotion">モーション番号</param>
	/// <param name="fSpeed">歩く速さ</param>
	void SetWalk(int nMotion, float fSpeed);

	D3DXVECTOR3 GetMoveInput(void) const { return GetInputDir(GetLockOnEnemy()); }	// 移動キーの向き ( 押していなければ長さ0 )
	CTransformComponent* GetLockOnEnemy(void) const;	// 自分がロックオンしている敵 ( いなければ nullptr )

	bool IsDash(void) const { return m_isDash; }	// ダッシュ中か
	bool IsAction(void) const;	// 攻撃などのモーション中か ( 回避中も含む )

private:

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr int BLEND_FRAME = 10;	// モーションを切り替える時のブレンド
		static constexpr float SPEED_RATE = 0.2f;	// 移動の速さの変わり方 ( 1 ですぐその速さになる )
		static constexpr float PLAY_MIN = 0.6f;		// 走り・ダッシュのモーションの再生の速さの最小 ( 動き出しと切り替えの時 )
		static constexpr float PLAY_MAX = 1.2f;		// 走り・ダッシュのモーションの再生の速さの最大
		static constexpr float LOCKON_MIN = 30.0f;	// 敵がこれより近い時はカメラの前を使う
	};

	D3DXVECTOR3 GetInputDir(const CTransformComponent* pEnemy) const;	// 入力の向き ( ロックオン中は敵の方が前 )
	bool StartDodge(const CTransformComponent* pEnemy);					// 回避を始める
	bool CheckDodgeKey(void);				// 回避キーを今押したか
	void StopWeapon(void);					// 出している当たり判定と軌跡を止める
	void UpdateSpeed(bool isMove);			// 走る・ダッシュ・歩くの切り替え
	void UpdateMotion(void);				// モーションの切り替え

	CCharacterComponent* m_pCharacter;	// 動かすキャラクター
	CTransformComponent* m_pTransform;	// 空間情報
	CDodgeComponent* m_pDodge;			// 回避 ( 無くても動く )
	CMotionComponent* m_pMotion;		// モーション ( 無くても動く )
	int m_nActionMotion;				// 再生中の攻撃などのモーション番号
	int m_nActionTime;					// 動けるようになるまでの残り時間 ( 0 ならモーションの最後まで )
	bool m_isAction;					// 攻撃などのモーション中か
	bool m_isKeepMotion;				// 動けるようになった後、残りのモーションを続けているか
	bool m_isDodgeCancel;				// 今の攻撃を回避で止められるか
	bool m_isDodgeReserve;				// 攻撃中に回避を押したか
	bool m_isDodgePress;				// 前の更新で回避キーを押していたか

	int m_nRunMotion;					// ふだんの移動のモーション番号
	int m_nDashMotion;					// ダッシュのモーション番号
	int m_nWalkMotion;					// 歩くモーション番号 ( -1 なら歩かない )
	float m_fRunSpeed;					// ふだんの移動の速さ ( 0 ならキャラクターの元の速さのまま )
	float m_fWalkSpeed;					// 歩く速さ
	float m_fDashSpeed;					// ダッシュの速さ ( 0 ならダッシュしない )
	float m_fSpeed;						// 今の移動の速さ
	bool m_isWalk;						// 歩いているか
	bool m_isDash;						// ダッシュ中か
};
