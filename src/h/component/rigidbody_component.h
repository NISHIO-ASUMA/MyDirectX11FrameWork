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
#include "physics/physics_layer.h"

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
		bool isTrigger = false;							// trueで押し返さず通知だけする
		bool isAllowSleep = true;						// 止まったら眠らせるか
		bool isStartActive = true;						// 起きた状態で始めるか
		bool isLockRotation = false;					// trueで回転しない ( キャラクター向け・DYNAMIC のみ )
		PhysicsGroup::Type group = PhysicsGroup::GROUP_DEFAULT;	// 自分のグループ ( GROUP_ )
		PhysicsGroup::Type mask = PhysicsGroup::MASK_ALL;		// 当たる相手 ( MASK_ か GROUP_ の組み合わせ )
	};

	CRigidBodyComponent(const Desc& desc);
	~CRigidBodyComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void PostUpdate(void) override;
	void UpdateSlow(float fRate) override;
	void Draw(void) override;

	void SetPosition(const D3DXVECTOR3& pos);				// 位置を直接変える ( ワールド )
	void SetRotation(const D3DXQUATERNION& rot);			// 向きを直接変える ( ワールド )
	void SetRotationY(float fAngle);						// Y軸の向きだけにする ( キャラクター向け )
	void SetLinearVelocity(const D3DXVECTOR3& velocity);	// 速度の設定
	void SetHorizontalVelocity(const D3DXVECTOR3& velocity);	// 横 ( XZ ) の速度だけ変える ( 縦は今のまま )
	void SetVerticalVelocity(float fVelocityY);				// 縦 ( Y ) の速度だけ変える ( 横は今のまま )
	D3DXVECTOR3 GetLinearVelocity(void) const;				// 速度の取得
	void AddForce(const D3DXVECTOR3& force);				// 力を加える
	void AddImpulse(const D3DXVECTOR3& impulse);			// 衝撃を加える
	void SetActive(bool isActive);							// 起こす / 眠らせる
	bool IsActive(void) const;								// 起きているか

	void SetAngularVelocity(const D3DXVECTOR3& velocity);	// 回転速度の設定
	D3DXVECTOR3 GetAngularVelocity(void) const;				// 回転速度の取得
	void AddTorque(const D3DXVECTOR3& torque);				// 回す力を加える
	void AddAngularImpulse(const D3DXVECTOR3& impulse);		// 回す衝撃を加える

	void SetGroup(PhysicsGroup::Type group);				// グループの設定
	void SetMask(PhysicsGroup::Type mask);					// 当たる相手の設定
	void SetFriction(float fFriction);						// 摩擦の設定
	void SetRestitution(float fRestitution);				// 反発の設定
	void SetGravityFactor(float fGravityFactor);			// 重力の倍率の設定
	bool SetShape(const ColliderShape& shape);				// 形を変える ( 地面の起伏を変えた時など )

	D3DXVECTOR3 GetPosition(void) const;					// 物理世界での位置
	D3DXQUATERNION GetRotation(void) const;					// 物理世界での向き
	D3DXVECTOR3 GetCenterOfMass(void) const;				// 重心の位置
	float GetMass(void) const;								// 質量

	const JPH::BodyID& GetBodyID(void) const { return m_bodyID; }			// 剛体IDの取得
	const Desc& GetDesc(void) const { return m_desc; }						// 生成時の設定の取得
	const ColliderShape& GetShape(void) const { return m_desc.shape; }		// 形の取得
	MOTION GetMotion(void) const { return m_desc.motion; }					// 動き方の取得
	PhysicsGroup::Type GetGroup(void) const { return m_desc.group; }		// グループの取得
	PhysicsGroup::Type GetMask(void) const { return m_desc.mask; }			// 当たる相手の取得
	float GetFriction(void) const { return m_desc.fFriction; }				// 摩擦の取得
	float GetRestitution(void) const { return m_desc.fRestitution; }		// 反発の取得
	float GetGravityFactor(void) const { return m_desc.fGravityFactor; }	// 重力の倍率の取得

	bool IsValid(void) const { return !m_bodyID.IsInvalid(); }				// 物理世界にいるか
	bool IsTrigger(void) const { return m_desc.isTrigger; }					// トリガーか
	bool IsStatic(void) const { return m_desc.motion == MOTION_STATIC; }		// 動かないか
	bool IsKinematic(void) const { return m_desc.motion == MOTION_KINEMATIC; }	// プログラムで動かすか
	bool IsDynamic(void) const { return m_desc.motion == MOTION_DYNAMIC; }		// 物理で動くか

private:

	void UpdateObjectLayer(void);			// グループ・マスクを物理世界へ反映

	Desc m_desc;							// 生成時の設定
	JPH::BodyID m_bodyID;					// 物理世界での剛体ID
	CTransformComponent* m_pTransform;		// 同期する空間情報
	bool m_isWasActive;						// 前のフレームで起きていたか
};
