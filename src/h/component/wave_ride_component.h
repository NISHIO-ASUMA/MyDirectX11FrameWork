//=========================================================
//
// 地面の波に乗るコンポーネント [ wave_ride_component.h ]
// Author : Asuma Nishio
//
// NOTE : 地面の波は見た目だけなので、物理で動くキャラクターを波に沿わせる
//        波の山 : 足元を波の高さに合わせる ( isBounce なら押し上げるだけで跳ねる )
//        波の谷 : 地面に立っている時だけ見た目を下げる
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
class CTransformComponent;
class CRigidBodyComponent;

//*********************************************************
// 地面の波に乗るコンポーネントクラスを定義
//*********************************************************
class CWaveRideComponent : public CComponent
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		bool isBounce = false;			// true で押し上げるだけ ( 波が下がっても戻らず跳ねる )
		float fMaxPushSpeed = 1500.0f;	// 動かす速さの最大 ( 1秒 )
		float fStickRange = 10.0f;		// 波からこの高さまで離れていたら沿わせる
		float fGroundRange = 5.0f;		// 地面に立っているとみなす高さ
		float fSinkRate = 0.5f;			// 谷で見た目を下げる追いつき方 ( 1 ですぐ )
		bool isSink = true;				// 谷で見た目を下げるか
	};

	CWaveRideComponent();
	explicit CWaveRideComponent(const Desc& desc);
	~CWaveRideComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void SetEnable(bool isEnable);							// 波に乗るか
	void SetDesc(const Desc& desc) { m_desc = desc; }		// 設定の変更

	bool IsRide(void) const { return m_isRide; }			// 今波に沿っているか
	float GetWave(void) const { return m_fWave; }			// 足元の波の高さ
	const Desc& GetDesc(void) const { return m_desc; }		// 設定の取得

private:

	void SetSink(float fSink);		// 見た目の下げ量を Transform へ入れる
	void UpdateStick(const D3DXVECTOR3& pos, float fSurface, bool isOnWave);	// 足元を波の高さに合わせる
	void UpdateBounce(const D3DXVECTOR3& pos, float fSurface, bool isOnWave);	// 波で押し上げる ( 跳ねる )
	void SetGravityOff(bool isOff);	// 沿わせている間は重力を止める

	Desc m_desc;							// 設定
	CTransformComponent* m_pTransform;		// 空間情報
	CRigidBodyComponent* m_pRigidBody;		// 剛体
	float m_fWave;							// 足元の波の高さ
	float m_fSink;							// 今の見た目の下げ量
	float m_fSaveGravity;					// 止める前の重力の倍率
	float m_fLastPush;						// 前のフレームに入れた縦の速さ
	bool m_isStickLast;						// 前のフレームに沿わせていたか
	bool m_isGravityOff;					// 重力を止めているか
	bool m_isRide;							// 波に沿っているか
	bool m_isEnable;						// 波に乗るか
};
