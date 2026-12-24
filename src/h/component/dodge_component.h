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
#include <functional>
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
		int nSlowStart = 4;						// 時間を遅くし始める時間 ( 体が動き出してから遅くする。すぐだと反応が悪く感じる )
		int nSlowFrame = 6;						// 時間を遅くする長さ ( 0 で遅くしない )
		float fSlowRate = 0.35f;				// 遅くしている間の時間の速さ ( 1 で普通 )
		int nSlowFade = 3;						// 普通の速さへ戻す時間 ( 遅くする長さに含む )
		int nJustSlowStart = 6;					// ジャスト回避で遅くし始める時間 ( 飛び込んだ姿になってから )
		int nJustSlowFrame = 42;				// ジャスト回避で遅くする長さ
		float fJustSlowRate = 0.2f;				// ジャスト回避の時間の速さ
		int nJustSlowFade = 20;					// ジャスト回避で、普通の速さへ戻す時間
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
	/// <summary>
	/// ジャスト回避の設定
	/// </summary>
	/// <param name="onCheck">回避を始めた時に、ジャスト回避になるか調べる処理</param>
	/// <param name="onJust">ジャスト回避になった時の処理 ( 演出など )</param>
	void SetJust(const std::function<bool(void)>& onCheck, const std::function<void(void)>& onJust) { m_onCheckJust = onCheck; m_onJust = onJust; }

	void SetMotion(int nMotion) { m_desc.nMotion = nMotion; }		// モーション番号の設定

	bool IsDodge(void) const { return m_nTime >= 0; }				// 回避中か
	bool IsJust(void) const { return IsDodge() && m_isJust; }		// ジャスト回避中か
	bool IsInvincible(void) const;									// 無敵か ( ダメージの処理で見る )
	const Desc& GetDesc(void) const { return m_desc; }				// 設定の取得

private:

	Desc m_desc;						// 設定
	CCharacterComponent* m_pCharacter;	// 動かすキャラクター
	CMotionComponent* m_pMotion;		// モーション ( 無くても動く )
	D3DXVECTOR3 m_dir;					// 動く向き
	std::function<bool(void)> m_onCheckJust;	// ジャスト回避になるか調べる処理
	std::function<void(void)> m_onJust;			// ジャスト回避になった時の処理
	bool m_isJust;						// 今の回避がジャスト回避か
	int m_nTime;						// 始めてからのフレーム数 ( -1 で回避していない )
	int m_nCool;						// 次に出せるまでの残り
};
