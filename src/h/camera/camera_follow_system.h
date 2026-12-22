//=========================================================
//
// 後ろから追いかけるカメラシステム [ camera_follow_system.h ]
// Author : Asuma Nishio
//
// NOTE : 注視点を相手へなめらかに寄せ、横の向きを相手の後ろへゆっくり回す
//        後ろへ回すのは相手が動いている時だけ ( 止まっている時は周りを見られる )
//        マウスなどで角度が変わったら、少しの間は回さない
//        相手が消える時は SetTarget(nullptr) か RemoveSystem で外すこと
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
// 後ろから追いかけるカメラシステムクラスを定義
//*********************************************************
class CCameraFollowSystem : public CCameraSystemBase
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		D3DXVECTOR3 offset = D3DXVECTOR3(0.0f, 40.0f, 0.0f);	// 相手から見た注視点のずれ ( ワールドの向き )
		float fFollowRate = 0.15f;								// 注視点の追いつき方 ( 1 ですぐ )
		bool isBehind = true;									// 相手の後ろへ回るか
		float fTurnRate = 0.02f;								// 後ろへ回る速さ ( 1 ですぐ )
		bool isTurnOnlyMove = true;								// 相手が動いている時だけ回るか
		float fMoveCheck = 0.3f;								// 動いているとみなす1フレームの移動量
		int nTurnWait = 60;										// 角度が外から変わった後に回らない時間 ( フレーム数 )
		float fStartPitch = 1.85f;								// 始めの上下の角度 ( 0 でそのまま。π/2 より大きいと見下ろす )
		float fStartDistance = 300.0f;							// 始めの距離 ( 0 でそのまま )
	};

	CCameraFollowSystem(CTransformComponent* pTarget);
	CCameraFollowSystem(CTransformComponent* pTarget, const Desc& desc);
	~CCameraFollowSystem() override;

	void Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& rot, float& fDistance) override;

	void SetTarget(CTransformComponent* pTarget);			// 追いかける相手の設定
	void SetDesc(const Desc& desc) { m_desc = desc; }		// 設定の変更
	void SnapBehind(void) { m_isSnap = true; }				// 次の更新ですぐ後ろへ回る
	void ReturnDistance(float fDistance) { m_fReturnDistance = fDistance; m_fLastDistance = 0.0f; }	// 距離をなめらかに戻す ( ロックオンの後など )

	CTransformComponent* GetTarget(void) const { return m_pTarget; }	// 追いかける相手の取得
	const Desc& GetDesc(void) const { return m_desc; }				// 設定の取得

private:

	float CalcBehindAngle(void) const;	// 相手の後ろから見る横の角度

	Desc m_desc;						// 設定
	CTransformComponent* m_pTarget;		// 追いかける相手
	D3DXVECTOR3 m_lastTargetPos;		// 前のフレームの相手の位置
	D3DXVECTOR3 m_lastRot;				// 前のフレームに自分が決めた角度
	float m_fReturnDistance;			// 戻す距離 ( 0 で戻さない )
	float m_fLastDistance;				// 戻している間の前のフレームの距離
	int m_nWait;						// 回らない残りの時間
	bool m_isFirst;						// 始めの更新か
	bool m_isSnap;						// すぐ後ろへ回るか
};
