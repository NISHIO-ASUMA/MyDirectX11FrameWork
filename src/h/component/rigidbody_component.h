//=========================================================
//
// 剛体コンポーネント処理 [ rigidbody_component.h ]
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
#include <Jolt/Physics/Body/BodyID.h>
#include "physics/collider_shape.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// 剛体コンポーネントクラスを定義
//*********************************************************
class CRigidBodyComponent : public CComponent
{
public:

	//*************************
	// 動き方
	//*************************
	enum MOTION
	{
		MOTION_STATIC,		// 動かない
		MOTION_KINEMATIC,	// プログラムで動かす
		MOTION_DYNAMIC,		// 物理で動く
		MOTION_MAX
	};

	//*************************
	// 生成時の設定
	//*************************
	struct Desc
	{
		ColliderShape shape;							// 形
		MOTION motion = MOTION_DYNAMIC;					// 動き方
		float fFriction = 0.5f;							// 摩擦
		float fRestitution = 0.0f;						// 反発
		float fGravityFactor = 1.0f;					// 重力の倍率
		bool isTrigger = false;							// true で押し返さず通知だけする
		bool isAllowSleep = true;						// 止まったら眠らせるか
		bool isStartActive = true;						// 起きた状態で始めるか
	};

	CRigidBodyComponent(const Desc& desc);
	~CRigidBodyComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void PostUpdate(void) override;
	void Draw(void) override;

	void SetPosition(const D3DXVECTOR3& pos);				// 位置を直接変える
	void SetLinearVelocity(const D3DXVECTOR3& velocity);	// 速度の設定
	D3DXVECTOR3 GetLinearVelocity(void) const;				// 速度の取得
	void AddForce(const D3DXVECTOR3& force);				// 力を加える
	void AddImpulse(const D3DXVECTOR3& impulse);			// 衝撃を加える
	void SetActive(bool isActive);							// 起こす / 眠らせる
	bool IsActive(void) const;								// 起きているか

	const JPH::BodyID& GetBodyID(void) const { return m_bodyID; }	// 剛体IDの取得
	MOTION GetMotion(void) const { return m_desc.motion; }			// 動き方の取得
	bool IsTrigger(void) const { return m_desc.isTrigger; }			// トリガーか

private:

	Desc m_desc;							// 生成時の設定
	JPH::BodyID m_bodyID;					// 物理世界での剛体ID
	CTransformComponent* m_pTransform;		// 同期する空間情報
};
