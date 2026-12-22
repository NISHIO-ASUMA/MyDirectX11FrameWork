//=========================================================
//
// キャラクターコンポーネント処理 [ character_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/character_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "core/manager.h"
#include "physics/physics_world.h"
#include "object/game_object.h"
#include "component/rigidbody_component.h"
#include "component/transform_component.h"
#include "component/velocity_component.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	constexpr float PI = 3.14159265f;
	constexpr float LOOK_MIN = 1.0f;		// 向く場所がこれより近い時は向きを変えない
	constexpr float MOVE_MIN = 0.01f;		// これより短い移動は止まっている扱い
	constexpr float RISE_SPEED = 10.0f;		// これより速く上がっている時は地面にいない扱い

	// 角度を -π～π に収める
	float NormalAngle(float fAngle)
	{
		while (fAngle > PI) fAngle -= PI * 2.0f;
		while (fAngle < -PI) fAngle += PI * 2.0f;
		return fAngle;
	}

	// 進む向きから角度にする
	float DirToAngle(const D3DXVECTOR3& dir)
	{
		return atan2f(-dir.x, -dir.z);
	}

	// クォータニオンからY軸の角度
	float QuaternionToAngleY(const D3DXQUATERNION& q)
	{
		return atan2f(2.0f * (q.w * q.y + q.x * q.z), 1.0f - 2.0f * (q.x * q.x + q.y * q.y));
	}
}

//=========================================================
// コンストラクタ
//=========================================================
CCharacterComponent::CCharacterComponent() : CCharacterComponent(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定付き )
//=========================================================
CCharacterComponent::CCharacterComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pRigidBody(nullptr),
m_pVelocity(nullptr),
m_moveDir(VECTOR3_NULL),
m_moveVelocity(VECTOR3_NULL),
m_groundNormal(D3DXVECTOR3(0.0f, 1.0f, 0.0f)),
m_pGroundObject(nullptr),
m_fAngle(0.0f),
m_fTargetAngle(0.0f),
m_isGround(false),
m_isMove(false),
m_isLookAt(false),
m_isMoveVelocity(false)
{
	// 剛体が向きを空間情報へ入れた後、空間情報の更新より前に動かす
	SetPriority(PRIORITY_PRETRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CCharacterComponent::~CCharacterComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CCharacterComponent::Init(void)
{
	// 物理で動く剛体が必要
	if (!GetOwner()->TryGetComponent(m_pRigidBody) || !m_pRigidBody->IsDynamic())
	{
		OutputDebugStringA("[CCharacterComponent] MOTION_DYNAMIC の剛体を先に付けてください\n");
		m_pRigidBody = nullptr;
		return E_FAIL;
	}

	// 移動は速度コンポーネントを通す ( 無ければ付ける )
	if (!GetOwner()->TryGetComponent(m_pVelocity))
	{
		m_pVelocity = GetOwner()->AddComponent<CVelocityComponent>();
		if (m_pVelocity == nullptr) return E_FAIL;
	}

	// 今の向きから始める
	CTransformComponent* pTransform = nullptr;
	if (GetOwner()->TryGetComponent(pTransform))
	{
		m_fAngle = QuaternionToAngleY(pTransform->GetParameter().quaternion);
		m_fTargetAngle = m_fAngle;
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CCharacterComponent::Uninit(void)
{
	m_pRigidBody = nullptr;
	m_pVelocity = nullptr;
	m_pGroundObject = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CCharacterComponent::Update(void)
{
	if (m_pRigidBody == nullptr || m_pVelocity == nullptr || !m_pRigidBody->IsValid()) return;

	CheckGround();
	UpdateMove();
	UpdateTurn();

	// 移動の向きと向く場所は毎フレーム受け取り直す
	m_moveDir = VECTOR3_NULL;
	m_isLookAt = false;
	m_isMoveVelocity = false;
}
//=========================================================
// このフレームの移動の向き
//=========================================================
void CCharacterComponent::Move(const D3DXVECTOR3& dir)
{
	// 横だけ使う。長さは1まで
	D3DXVECTOR3 moveDir(dir.x, 0.0f, dir.z);
	const float fLength = D3DXVec3Length(&moveDir);
	if (fLength > 1.0f) moveDir /= fLength;

	m_moveDir = moveDir;
}
//=========================================================
// このフレームに向く場所
//=========================================================
void CCharacterComponent::LookAt(const D3DXVECTOR3& pos)
{
	if (m_pRigidBody == nullptr) return;

	// 横の向きだけ見る
	D3DXVECTOR3 dir = pos - m_pRigidBody->GetPosition();
	dir.y = 0.0f;
	m_isLookAt = true;

	// 近すぎる時は今の向きのまま
	if (D3DXVec3Length(&dir) > LOOK_MIN) m_fTargetAngle = DirToAngle(dir);
}
//=========================================================
// このフレームの横の速さを直接決める
//=========================================================
void CCharacterComponent::MoveVelocity(const D3DXVECTOR3& velocity)
{
	m_moveVelocity = D3DXVECTOR3(velocity.x, 0.0f, velocity.z);
	m_isMoveVelocity = true;
}
//=========================================================
// ジャンプ
//=========================================================
bool CCharacterComponent::Jump(void)
{
	if (m_pVelocity == nullptr || !m_isGround) return false;

	m_pVelocity->SetVerticalVelocity(m_desc.fJumpPower);
	m_isGround = false;

	return true;
}
//=========================================================
// 向きたい角度の設定
//=========================================================
void CCharacterComponent::SetAngle(float fAngle, bool isImmediate)
{
	m_fTargetAngle = NormalAngle(fAngle);

	if (isImmediate)
	{
		m_fAngle = m_fTargetAngle;
		if (m_pRigidBody) m_pRigidBody->SetRotationY(m_fAngle);
	}
}
//=========================================================
// 接地判定
//=========================================================
void CCharacterComponent::CheckGround(void)
{
	m_isGround = false;
	m_pGroundObject = nullptr;
	m_groundNormal = D3DXVECTOR3(0.0f, 1.0f, 0.0f);

	// 跳んだ直後は地面にいない
	if (m_pVelocity->GetVelocity().y > RISE_SPEED) return;

	CPhysicsWorld* pWorld = CManager::GetInstance()->GetPhysicsWorld();
	if (pWorld == nullptr) return;

	// 足元の少し上から下へ飛ばす
	const D3DXVECTOR3 start = m_pRigidBody->GetPosition() + D3DXVECTOR3(0.0f, m_desc.fGroundRayOffset, 0.0f);
	const float fLength = m_desc.fGroundRayOffset + m_desc.fGroundDistance;

	CPhysicsWorld::RAYCAST_HIT hit;
	if (!pWorld->RayCast(start, D3DXVECTOR3(0.0f, -1.0f, 0.0f), fLength, hit, m_pRigidBody->GetMask(), m_pRigidBody->GetBodyID())) return;

	// 急な坂や壁は地面にしない
	if (hit.normal.y < m_desc.fGroundSlope) return;

	m_isGround = true;
	m_pGroundObject = hit.pObject;
	m_groundNormal = hit.normal;
}
//=========================================================
// 移動の反映
//=========================================================
void CCharacterComponent::UpdateMove(void)
{
	// 直接決めた速度があればそれだけ使う
	if (m_isMoveVelocity)
	{
		m_isMove = false;
		m_pVelocity->SetHorizontalVelocity(m_moveVelocity);
		return;
	}

	m_isMove = D3DXVec3Length(&m_moveDir) > MOVE_MIN;

	// 縦の速度
	m_pVelocity->SetHorizontalVelocity(m_moveDir * m_desc.fMoveSpeed);

	// 進む向きを向く ( 向く場所がある時はそちらを優先 )
	if (m_isMove && !m_isLookAt) m_fTargetAngle = DirToAngle(m_moveDir);
}
//=========================================================
// 向きの反映
//=========================================================
void CCharacterComponent::UpdateTurn(void)
{
	const float fDiff = NormalAngle(m_fTargetAngle - m_fAngle);
	if (fabsf(fDiff) < 0.0001f) return;

	m_fAngle = NormalAngle(m_fAngle + fDiff * m_desc.fTurnRate);
	m_pRigidBody->SetRotationY(m_fAngle);
}
