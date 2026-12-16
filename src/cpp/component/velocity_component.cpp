//=========================================================
//
// 速度コンポーネント処理 [ velocity_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/velocity_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "core/manager.h"
#include "physics/physics_world.h"
#include "object/game_object.h"
#include "component/rigidbody_component.h"
#include "component/transform_component.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	constexpr float STOP_SPEED = 0.001f;	// これより遅い時は止まっている扱い

	// 速度が変わったか
	bool IsDifferent(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
	{
		const D3DXVECTOR3 diff = a - b;
		return D3DXVec3LengthSq(&diff) > STOP_SPEED * STOP_SPEED;
	}
}

//=========================================================
// コンストラクタ
//=========================================================
CVelocityComponent::CVelocityComponent() : CVelocityComponent(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定付き )
//=========================================================
CVelocityComponent::CVelocityComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pRigidBody(nullptr),
m_pTransform(nullptr),
m_velocity(VECTOR3_NULL),
m_accel(VECTOR3_NULL)
{
	// 空間情報の更新より前に動かす
	SetPriority(PRIORITY_PRETRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CVelocityComponent::~CVelocityComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CVelocityComponent::Init(void)
{
	// DYNAMIC の剛体があれば物理に任せる ( KINEMATIC は空間情報を動かせば剛体が付いてくる )
	CRigidBodyComponent* pRigidBody = nullptr;
	if (GetOwner()->TryGetComponent(pRigidBody) && pRigidBody->IsDynamic())
	{
		m_pRigidBody = pRigidBody;
		return S_OK;
	}

	// 剛体が無ければ空間情報を動かす
	if (!GetOwner()->TryGetComponent(m_pTransform))
	{
		OutputDebugStringA("[CVelocityComponent] CTransformComponent か DYNAMIC の CRigidBodyComponent を先に付けてください\n");
		return E_FAIL;
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CVelocityComponent::Uninit(void)
{
	m_pRigidBody = nullptr;
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CVelocityComponent::Update(void)
{
	const float fDeltaTime = CPhysicsWorld::Config::FIXED_TIME_STEP;

	if (m_pRigidBody)
	{
		UpdateRigidBody(fDeltaTime);
	}
	else if (m_pTransform)
	{
		UpdateTransform(fDeltaTime);
	}
}
//=========================================================
// 速度の設定
//=========================================================
void CVelocityComponent::SetVelocity(const D3DXVECTOR3& velocity)
{
	m_velocity = velocity;

	// 剛体ならすぐに渡す ( 呼ぶのが自分の更新より後でも、次の物理の更新に間に合うように )
	if (m_pRigidBody && m_pRigidBody->IsValid()) m_pRigidBody->SetLinearVelocity(m_velocity);
}
//=========================================================
// 速度を足す
//=========================================================
void CVelocityComponent::AddVelocity(const D3DXVECTOR3& velocity)
{
	SetVelocity(GetVelocity() + velocity);
}
//=========================================================
// 横の速度だけ変える
//=========================================================
void CVelocityComponent::SetHorizontalVelocity(const D3DXVECTOR3& velocity)
{
	const D3DXVECTOR3 now = GetVelocity();
	SetVelocity(D3DXVECTOR3(velocity.x, now.y, velocity.z));
}
//=========================================================
// 縦の速度だけ変える
//=========================================================
void CVelocityComponent::SetVerticalVelocity(float fVelocityY)
{
	const D3DXVECTOR3 now = GetVelocity();
	SetVelocity(D3DXVECTOR3(now.x, fVelocityY, now.z));
}
//=========================================================
// 止める
//=========================================================
void CVelocityComponent::Stop(void)
{
	m_accel = VECTOR3_NULL;
	SetVelocity(VECTOR3_NULL);
}
//=========================================================
// 今の速度
//=========================================================
D3DXVECTOR3 CVelocityComponent::GetVelocity(void) const
{
	// 剛体なら剛体の速度 ( 設定した値はすぐ剛体へ渡している )
	if (m_pRigidBody && m_pRigidBody->IsValid()) return m_pRigidBody->GetLinearVelocity();

	return m_velocity;
}
//=========================================================
// 速さ
//=========================================================
float CVelocityComponent::GetSpeed(void) const
{
	const D3DXVECTOR3 velocity = GetVelocity();
	return D3DXVec3Length(&velocity);
}
//=========================================================
// 横の速さ
//=========================================================
float CVelocityComponent::GetHorizontalSpeed(void) const
{
	const D3DXVECTOR3 velocity = GetVelocity();
	return sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);
}
//=========================================================
// 剛体へ速度を渡す
//=========================================================
void CVelocityComponent::UpdateRigidBody(float fDeltaTime)
{
	if (!m_pRigidBody->IsValid()) return;

	// 物理で動いた後の速度から始める ( 設定した値もすぐ剛体へ渡しているので、ここで読めば入っている )
	const D3DXVECTOR3 before = m_pRigidBody->GetLinearVelocity();
	m_velocity = before;

	// 重力は物理に任せる
	ApplyLimit(fDeltaTime);

	// 変わった時だけ渡す ( 渡すと剛体が起きるので、眠っている物を起こさないように )
	if (IsDifferent(m_velocity, before))
	{
		m_pRigidBody->SetLinearVelocity(m_velocity);
	}
}
//=========================================================
// 空間情報を自分で動かす
//=========================================================
void CVelocityComponent::UpdateTransform(float fDeltaTime)
{
	// 重力 ( 剛体が無いので自分でかける )
	if (m_desc.fGravityFactor != 0.0f)
	{
		CPhysicsWorld* pWorld = CManager::GetInstance()->GetPhysicsWorld();
		if (pWorld) m_velocity += pWorld->GetGravity() * m_desc.fGravityFactor * fDeltaTime;
	}

	ApplyLimit(fDeltaTime);

	// 止まっていれば動かさない ( 行列の計算し直しも起きない )
	if (D3DXVec3LengthSq(&m_velocity) <= STOP_SPEED * STOP_SPEED) return;

	m_pTransform->SetWorldPosition(m_pTransform->GetWorldPos() + m_velocity * fDeltaTime, false);
}
//=========================================================
// 加速度・減速・最高速度
//=========================================================
void CVelocityComponent::ApplyLimit(float fDeltaTime)
{
	// 加速度
	m_velocity += m_accel * fDeltaTime;

	// 横の減速 ( 縦は重力に任せる )
	if (m_desc.fDamping > 0.0f)
	{
		const float fRate = (std::max)(0.0f, 1.0f - m_desc.fDamping * fDeltaTime);
		m_velocity.x *= fRate;
		m_velocity.z *= fRate;
	}

	// 横の最高速度
	if (m_desc.fMaxSpeed > 0.0f)
	{
		const float fSpeed = sqrtf(m_velocity.x * m_velocity.x + m_velocity.z * m_velocity.z);
		if (fSpeed > m_desc.fMaxSpeed)
		{
			const float fScale = m_desc.fMaxSpeed / fSpeed;
			m_velocity.x *= fScale;
			m_velocity.z *= fScale;
		}
	}
}
