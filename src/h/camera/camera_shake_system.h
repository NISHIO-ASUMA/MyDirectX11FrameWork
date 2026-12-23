//=========================================================
//
// カメラを揺らすシステム [ camera_shake_system.h ]
// Author : Asuma Nishio
//
// NOTE : 視点・注視点は書き換えず、ずれだけを GetOffset で渡す
//        時間が来たらカメラから自動で外れる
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
#include "utility/tween.h"

//*********************************************************
// カメラを揺らすシステムクラスを定義
//*********************************************************
class CCameraShakeSystem : public CCameraSystemBase
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		float fPower = 10.0f;					// 揺れの大きさ
		int nLife = 30;							// 揺れる時間 ( フレーム数 )
		float fSpeed = 1.2f;					// 揺れの細かさ ( 1フレームに進む角度 )
		float fHorizontal = 0.6f;				// 横の揺れの割合
		float fVertical = 1.0f;					// 縦の揺れの割合
		Tween::EASE ease = Tween::EASE_OUT_QUAD;	// おさまり方
		D3DXVECTOR3 pos = VECTOR3_NULL;			// 揺れの元の位置
		float fRange = 0.0f;					// 届く距離 ( 遠いほど弱い。0 で距離に関係なし )
	};

	CCameraShakeSystem();
	explicit CCameraShakeSystem(const Desc& desc);
	~CCameraShakeSystem() override;

	void Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& rot, float& fDistance) override;

	bool IsEnd(void) const override { return m_nTime >= m_desc.nLife; }	// 終わったか
	D3DXVECTOR3 GetOffset(void) const override { return m_offset; }		// 今のずれ
	const Desc& GetDesc(void) const { return m_desc; }					// 設定の取得

private:

	Desc m_desc;			// 設定
	D3DXVECTOR3 m_offset;	// 今のずれ
	float m_fPhase;			// 横の揺れの始まり ( 毎回変える )
	int m_nTime;			// 始めてからのフレーム数
};
