//=========================================================
//
// パリィのコンポーネント [ parry_component.h ]
// Author : Asuma Nishio
//
// NOTE : Start してから短い間だけ、敵の攻撃を弾ける
//        攻撃する側が IsParry を調べて、true なら Success を呼ぶ
//        流れ : Start → 受付 → ( 弾けた ) 早く動けるようになる
//                             → ( 弾けなかった ) 少しの間動けない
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
class CPlayerComponent;
class CTransformComponent;

//*********************************************************
// パリィのコンポーネントクラスを定義
//*********************************************************
class CParryComponent : public CComponent
{
public:

	//*************************
	// 設定 ( 時間は全部フレーム数 )
	//*************************
	struct Desc
	{
		int nMotion = 2;			// 弾くモーション番号
		int nMotionStart = 12;		// モーションを何フレーム目から始めるか ( 振りかぶりを飛ばして、すぐ刀を振る )
		int nWindow = 12;			// 受付時間 ( 大きいほど簡単 )
		int nMissFrame = 35;		// 弾けなかった時に動けない時間
		int nSuccessFrame = 30;		// 弾けた後に動けない時間
		int nSlideFrame = 30;		// 弾けた後に、後ろへ滑る時間
		float fSlideDistance = 130.0f;	// 後ろへ滑る距離 ( 0 で滑らない )
	};

	CParryComponent();
	explicit CParryComponent(const Desc& desc);
	~CParryComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	/// <summary>
	/// パリィを始める ( 攻撃中・回避中は始められない )
	/// </summary>
	/// <returns>始められたか</returns>
	bool Start(void);

	/// <summary>
	/// 弾いた時に呼ぶ ( 弾いた相手の方を向いて、後ろへ滑る )
	/// </summary>
	/// <param name="enemyPos">弾いた相手の位置</param>
	void Success(const D3DXVECTOR3& enemyPos);

	bool IsParry(void) const;							// 今攻撃が来たら弾けるか
	int GetTime(void) const { return m_nTime; }			// 始めてからの時間 ( 調整の確認用 )
	const Desc& GetDesc(void) const { return m_desc; }	// 設定の取得

private:

	void UpdateSlide(void);		// 後ろへ滑る

	Desc m_desc;						// 設定
	CTransformComponent* m_pTransform;	// 空間情報
	CCharacterComponent* m_pCharacter;	// 向きを変えるキャラクター
	CPlayerComponent* m_pPlayer;		// 動けなくするプレイヤー
	CMotionComponent* m_pMotion;		// モーション
	D3DXVECTOR3 m_slideDir;				// 滑る向き
	int m_nSlideTime;					// 滑り始めてからの時間 ( -1 で滑っていない )
	int m_nTime;						// 始めてからの時間
	int m_nEndTime;						// 動けるようになる時間
	bool m_isActive;					// パリィ中か ( 動けない間も含む )
	bool m_isSuccess;					// もう弾いたか
};
