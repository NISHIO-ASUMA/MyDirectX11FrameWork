//=========================================================
//
// 速度コンポーネント処理 [ velocity_component.h ]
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
class CRigidBodyComponent;
class CTransformComponent;

//*********************************************************
// 速度コンポーネントクラスを定義
// ( DYNAMIC の剛体があれば剛体へ速度を渡し、無ければ空間情報を自分で動かす )
//*********************************************************
class CVelocityComponent : public CComponent
{
public:

	//*************************
	// 生成時の設定
	//*************************
	struct Desc
	{
		float fMaxSpeed = 0.0f;			// 横 ( XZ ) の最高速度 ( 0 で制限なし )
		float fDamping = 0.0f;			// 横の減速 ( 1秒で何割減るか。0 で減らない )
		float fGravityFactor = 0.0f;	// 剛体が無い時にかける重力の倍率 ( 0 でかけない )
	};

	CVelocityComponent();
	explicit CVelocityComponent(const Desc& desc);
	~CVelocityComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void SetVelocity(const D3DXVECTOR3& velocity);				// 速度の設定
	void AddVelocity(const D3DXVECTOR3& velocity);				// 速度を足す
	void SetHorizontalVelocity(const D3DXVECTOR3& velocity);	// 横 ( XZ ) の速度だけ変える
	void SetVerticalVelocity(float fVelocityY);				// 縦 ( Y ) の速度だけ変える
	void Stop(void);											// 止める ( 加速度も0にする )

	void SetAcceleration(const D3DXVECTOR3& accel) { m_accel = accel; }		// 加速度の設定 ( 毎フレームかかり続ける )
	void SetMaxSpeed(float fSpeed) { m_desc.fMaxSpeed = fSpeed; }				// 最高速度の設定
	void SetDamping(float fDamping) { m_desc.fDamping = fDamping; }			// 減速の設定
	void SetGravityFactor(float fFactor) { m_desc.fGravityFactor = fFactor; }	// 重力の倍率の設定

	D3DXVECTOR3 GetVelocity(void) const;									// 今の速度 ( 剛体があれば剛体の速度 )
	const D3DXVECTOR3& GetAcceleration(void) const { return m_accel; }		// 加速度の取得
	float GetSpeed(void) const;												// 速さ
	float GetHorizontalSpeed(void) const;									// 横の速さ
	bool IsUseRigidBody(void) const { return m_pRigidBody != nullptr; }		// 剛体を動かしているか
	const Desc& GetDesc(void) const { return m_desc; }						// 設定の取得

private:

	void UpdateRigidBody(float fDeltaTime);	// 剛体へ速度を渡す
	void UpdateTransform(float fDeltaTime);	// 空間情報を自分で動かす
	void ApplyLimit(float fDeltaTime);		// 加速度・減速・最高速度

	Desc m_desc;						// 設定
	CRigidBodyComponent* m_pRigidBody;	// 動かす剛体 ( DYNAMIC の時だけ )
	CTransformComponent* m_pTransform;	// 動かす空間情報 ( 剛体が無い時 )
	D3DXVECTOR3 m_velocity;				// 速度
	D3DXVECTOR3 m_accel;				// 加速度
};
