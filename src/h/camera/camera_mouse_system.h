//=========================================================
//
// マウスでカメラを動かすシステム [ camera_mouse_system.h ]
// Author : Asuma Nishio
//
// NOTE : 左ALT + 左ドラッグ : 注視点の周りを回る
//        左ALT + 右ドラッグ : その場で向きを変える
//        ホイール : 距離を変える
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
// マウスでカメラを動かすシステムクラスを定義
//*********************************************************
class CCameraMouseSystem : public CCameraSystemBase
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		float fRotSpeed = 0.01f;		// マウスの回転の速さ
		float fWheelSpeed = 20.0f;		// ホイール1目盛りで動く距離
		float fMinDistance = 50.0f;		// 一番近づける距離
		float fMaxDistance = 3000.0f;	// 一番離れられる距離
		float fMaxViewUp = 3.0f;		// 上下の角度の上限
		float fMaxViewDown = 0.1f;		// 上下の角度の下限
	};

	CCameraMouseSystem();
	explicit CCameraMouseSystem(const Desc& desc);
	~CCameraMouseSystem() override;

	void Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& rot, float& fDistance) override;
	bool IsFreeUpdate(void) const override { return true; }	// 自由カメラの時も動く

	void SetDesc(const Desc& desc) { m_desc = desc; }	// 設定の変更
	const Desc& GetDesc(void) const { return m_desc; }	// 設定の取得

private:

	Desc m_desc;	// 設定
};
