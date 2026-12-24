//=========================================================
//
// 剛体コンポーネント処理 [ rigidbody_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/rigidbody_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/Body.h>

#include "core/manager.h"
#include "physics/physics_world.h"
#include "physics/physics_layer.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "physics/physics_debug_renderer.h"
#include "component/model_x_component.h"
#include "manager/model_manager.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace RIGIDBODYINFO
{
	constexpr float KinematicDeltaTime = 1.0f / 60.0f;	// 動かす物の移動にかける時間
}

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// 物理世界の剛体操作を取得
	JPH::BodyInterface* GetBodyInterface(void)
	{
		CPhysicsWorld* pWorld = CManager::GetInstance()->GetPhysicsWorld();
		if (pWorld == nullptr || pWorld->GetPhysicsSystem() == nullptr) return nullptr;

		return &pWorld->GetBodyInterface();
	}

	// 当たり判定の通知を取得
	CCollisionObserver* GetCollisionObserver(void)
	{
		CPhysicsWorld* pWorld = CManager::GetInstance()->GetPhysicsWorld();
		if (pWorld == nullptr) return nullptr;

		return pWorld->GetCollisionObserver();
	}

	// 動き方を Jolt の種類に変換
	JPH::EMotionType ToMotionType(CRigidBodyComponent::MOTION motion)
	{
		switch (motion)
		{
		case CRigidBodyComponent::MOTION_STATIC:	return JPH::EMotionType::Static;
		case CRigidBodyComponent::MOTION_KINEMATIC:	return JPH::EMotionType::Kinematic;
		case CRigidBodyComponent::MOTION_DYNAMIC:
		default:									return JPH::EMotionType::Dynamic;
		}
	}

	// 形の三角形を線で描く ( メッシュ・凸包用 )
	void DrawShapeTriangles(CPhysicsDebugRenderer* pDebug, const JPH::RefConst<JPH::Shape>& pShape, JPH::RVec3Arg centerOfMass, JPH::QuatArg rot, const D3DXCOLOR& col)
	{
		if (pShape == nullptr) return;

		constexpr int MAX_TRIANGLE = JPH::Shape::cGetTrianglesMinTrianglesRequested * 2;

		JPH::Shape::GetTrianglesContext context;
		pShape->GetTrianglesStart(context, JPH::AABox::sBiggest(), JPH::Vec3(centerOfMass), rot, JPH::Vec3::sOne());

		JPH::Float3 vertices[MAX_TRIANGLE * 3];
		int nNumTriangle = 0;
		while ((nNumTriangle = pShape->GetTrianglesNext(context, MAX_TRIANGLE, vertices)) > 0)
		{
			for (int nCnt = 0; nCnt < nNumTriangle; nCnt++)
			{
				const D3DXVECTOR3 v0(vertices[nCnt * 3].x, vertices[nCnt * 3].y, vertices[nCnt * 3].z);
				const D3DXVECTOR3 v1(vertices[nCnt * 3 + 1].x, vertices[nCnt * 3 + 1].y, vertices[nCnt * 3 + 1].z);
				const D3DXVECTOR3 v2(vertices[nCnt * 3 + 2].x, vertices[nCnt * 3 + 2].y, vertices[nCnt * 3 + 2].z);

				pDebug->AddLine(v0, v1, col);
				pDebug->AddLine(v1, v2, col);
				pDebug->AddLine(v2, v0, col);
			}
		}
	}
}

//=========================================================
// コンストラクタ
//=========================================================
CRigidBodyComponent::CRigidBodyComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_bodyID(),
m_pTransform(nullptr),
m_isWasActive(true)
{
	// 空間情報の更新より先に物理の結果を反映する
	SetPriority(PRIORITY_PRETRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CRigidBodyComponent::~CRigidBodyComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CRigidBodyComponent::Init(void)
{
	// 空間情報が無いと位置が分からない
	m_pTransform = GetOwner()->GetComponent<CTransformComponent>();
	if (m_pTransform == nullptr) return E_FAIL;

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr) return E_FAIL;

	// 親がいる物は親に動かされるので、物理で動かせない
	if (m_pTransform->GetParent() && m_desc.motion == MOTION_DYNAMIC)
	{
		OutputDebugStringA("[CRigidBodyComponent] 親がいるオブジェクトに MOTION_DYNAMIC は付けられません\n");
		return E_FAIL;
	}

	// モデルの大きさに合わせる指定なら、ここで計算する
	if (m_desc.shape.isFitModel)
	{
		CModelXComponent* pModel = nullptr;
		if (!GetOwner()->TryGetComponent(pModel)) return E_FAIL;

		const CModelManager::MODEL_DATA* pData = CManager::GetInstance()->GetModelManager()->GetData(pModel->GetModelIdx());
		if (pData == nullptr) return E_FAIL;

		const D3DXVECTOR3& scale = m_pTransform->GetParameter().scale;

		switch (m_desc.shape.type)
		{
		case ColliderShape::TYPE_MESH:
			m_desc.shape = ColliderShape::Mesh(pModel->GetModelIdx(), scale);
			break;

		case ColliderShape::TYPE_CONVEX:
			m_desc.shape = ColliderShape::Convex(pModel->GetModelIdx(), scale);
			break;

		default:
			m_desc.shape = ColliderShape::FromBounds(m_desc.shape.type, pData->VtxMin, pData->VtxMax, scale);
			break;
		}
	}

	// 三角形そのままの形は動く剛体には使えない
	if (m_desc.shape.type == ColliderShape::TYPE_MESH && m_desc.motion == MOTION_DYNAMIC)
	{
		OutputDebugStringA("[CRigidBodyComponent] TYPE_MESH は MOTION_DYNAMIC に使えません ( TYPE_CONVEX を使ってください )\n");
		return E_FAIL;
	}

	// 形の生成
	JPH::ShapeRefC pShape = m_desc.shape.CreateJoltShape();
	if (pShape == nullptr) return E_FAIL;

	// 剛体の設定
	const JPH::ObjectLayer layer = PhysicsLayer::Make(m_desc.group, m_desc.mask, m_desc.motion == MOTION_STATIC);

	JPH::BodyCreationSettings settings(
		pShape.GetPtr(),
		JoltConverter::ToJoltPos(m_pTransform->GetWorldPos()),
		JoltConverter::ToJolt(m_pTransform->GetWorldQuaternion()),
		ToMotionType(m_desc.motion),
		layer);

	settings.mFriction = m_desc.fFriction;
	settings.mRestitution = m_desc.fRestitution;
	settings.mGravityFactor = m_desc.fGravityFactor;
	settings.mIsSensor = m_desc.isTrigger;
	settings.mAllowSleeping = m_desc.isAllowSleep;

	// 最大の速さもメートル単位なので合わせる ( そのままだと落下が秒速500で止まる )
	settings.mMaxLinearVelocity *= CPhysicsWorld::Config::UNIT_SCALE;

	// 回転を止める ( 移動だけ許す )
	if (m_desc.isLockRotation && m_desc.motion == MOTION_DYNAMIC)
	{
		settings.mAllowedDOFs = JPH::EAllowedDOFs::TranslationX | JPH::EAllowedDOFs::TranslationY | JPH::EAllowedDOFs::TranslationZ;
	}

	// 当たった時に持ち主を辿れるようにしておく
	settings.mUserData = reinterpret_cast<JPH::uint64>(GetOwner());

	// 物理世界に追加
	const bool isActivate = (m_desc.motion != MOTION_STATIC) && m_desc.isStartActive;
	const JPH::EActivation activation = isActivate ? JPH::EActivation::Activate : JPH::EActivation::DontActivate;
	m_bodyID = pBodyInterface->CreateAndAddBody(settings, activation);

	if (m_bodyID.IsInvalid()) return E_FAIL;

	// 当たり判定の通知先に登録
	if (CCollisionObserver* pObserver = GetCollisionObserver())
	{
		pObserver->Register(m_bodyID, GetOwner());
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CRigidBodyComponent::Uninit(void)
{
	if (m_bodyID.IsInvalid()) return;

	// 通知先の解除
	if (CCollisionObserver* pObserver = GetCollisionObserver())
	{
		pObserver->Unregister(m_bodyID);
	}

	// 物理世界から外して破棄
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface)
	{
		pBodyInterface->RemoveBody(m_bodyID);
		pBodyInterface->DestroyBody(m_bodyID);
	}

	m_bodyID = JPH::BodyID();
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CRigidBodyComponent::Update(void)
{
	// 物理で動く物だけ結果を受け取る
	if (m_desc.motion != MOTION_DYNAMIC || m_bodyID.IsInvalid() || m_pTransform == nullptr) return;

	CPhysicsWorld* pWorld = CManager::GetInstance()->GetPhysicsWorld();
	if (pWorld == nullptr || pWorld->GetPhysicsSystem() == nullptr) return;

	// 物理の更新は終わっているのでロック無しで読む
	JPH::BodyInterface& bodyInterface = pWorld->GetBodyInterfaceNoLock();

	// 眠っている剛体は動かないので受け取らない ( 眠った直後の1回だけは受け取る )
	const bool isActive = bodyInterface.IsActive(m_bodyID);
	if (!isActive && !m_isWasActive) return;
	m_isWasActive = isActive;

	JPH::RVec3 pos;
	JPH::Quat rot;
	bodyInterface.GetPositionAndRotation(m_bodyID, pos, rot);

	// 1フレーム前の位置は残したまま更新する
	// 後から親が付いた時のためにワールドで渡す
	m_pTransform->SetWorldPosition(JoltConverter::ToD3DX(pos), false);
	m_pTransform->SetWorldQuaternion(JoltConverter::ToD3DX(rot));
}
//=========================================================
// 更新後の処理
//=========================================================
void CRigidBodyComponent::PostUpdate(void)
{
	// プログラムで動かす物だけ、空間情報の位置へ移動させる
	if (m_desc.motion != MOTION_KINEMATIC || m_bodyID.IsInvalid() || m_pTransform == nullptr) return;

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr) return;

	pBodyInterface->MoveKinematic(
		m_bodyID,
		JoltConverter::ToJoltPos(m_pTransform->GetWorldPos()),
		JoltConverter::ToJolt(m_pTransform->GetWorldQuaternion()),
		RIGIDBODYINFO::KinematicDeltaTime);
}
//=========================================================
// 時間を遅くしている間の、途中の見た目
//=========================================================
void CRigidBodyComponent::UpdateSlow(float fRate)
{
	if (m_desc.motion != MOTION_DYNAMIC || m_bodyID.IsInvalid() || m_pTransform == nullptr) return;

	CPhysicsWorld* pWorld = CManager::GetInstance()->GetPhysicsWorld();
	if (pWorld == nullptr || pWorld->GetPhysicsSystem() == nullptr) return;

	JPH::BodyInterface& bodyInterface = pWorld->GetBodyInterfaceNoLock();
	if (!bodyInterface.IsActive(m_bodyID)) return;

	// 次の物理で進む分の途中に置く ( 縦は地面との当たりで変わるので、横だけ )。次の更新で本当の位置に戻る
	const D3DXVECTOR3 velocity = JoltConverter::ToD3DX(bodyInterface.GetLinearVelocity(m_bodyID));
	const D3DXVECTOR3 bodyPos = JoltConverter::ToD3DX(bodyInterface.GetPosition(m_bodyID));
	D3DXVECTOR3 pos = m_pTransform->GetWorldPos();
	pos.x = bodyPos.x + velocity.x * CPhysicsWorld::Config::FIXED_TIME_STEP * fRate;
	pos.z = bodyPos.z + velocity.z * CPhysicsWorld::Config::FIXED_TIME_STEP * fRate;
	m_pTransform->SetWorldPosition(pos, false);
}
//=========================================================
// 位置を直接変える
//=========================================================
void CRigidBodyComponent::SetPosition(const D3DXVECTOR3& pos)
{
	if (m_pTransform) m_pTransform->SetWorldPosition(pos);

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->SetPositionAndRotation(
		m_bodyID,
		JoltConverter::ToJoltPos(pos),
		JoltConverter::ToJolt(m_pTransform ? m_pTransform->GetWorldQuaternion() : QUATERNION_NULL),
		JPH::EActivation::Activate);
}
//=========================================================
// 向きを直接変える
//=========================================================
void CRigidBodyComponent::SetRotation(const D3DXQUATERNION& rot)
{
	if (m_pTransform) m_pTransform->SetWorldQuaternion(rot);

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->SetRotation(m_bodyID, JoltConverter::ToJolt(rot), JPH::EActivation::Activate);
}
//=========================================================
// Y軸の向きだけにする
//=========================================================
void CRigidBodyComponent::SetRotationY(float fAngle)
{
	D3DXQUATERNION rot;
	D3DXQuaternionRotationYawPitchRoll(&rot, fAngle, 0.0f, 0.0f);
	SetRotation(rot);
}
//=========================================================
// 速度の設定
//=========================================================
void CRigidBodyComponent::SetLinearVelocity(const D3DXVECTOR3& velocity)
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->SetLinearVelocity(m_bodyID, JoltConverter::ToJolt(velocity));
}
//=========================================================
// 横の速度だけ変える
//=========================================================
void CRigidBodyComponent::SetHorizontalVelocity(const D3DXVECTOR3& velocity)
{
	const D3DXVECTOR3 now = GetLinearVelocity();
	SetLinearVelocity(D3DXVECTOR3(velocity.x, now.y, velocity.z));
}
//=========================================================
// 縦の速度だけ変える
//=========================================================
void CRigidBodyComponent::SetVerticalVelocity(float fVelocityY)
{
	const D3DXVECTOR3 now = GetLinearVelocity();
	SetLinearVelocity(D3DXVECTOR3(now.x, fVelocityY, now.z));
}
//=========================================================
// 速度の取得
//=========================================================
D3DXVECTOR3 CRigidBodyComponent::GetLinearVelocity(void) const
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return VECTOR3_NULL;

	return JoltConverter::ToD3DX(pBodyInterface->GetLinearVelocity(m_bodyID));
}
//=========================================================
// 力を加える
//=========================================================
void CRigidBodyComponent::AddForce(const D3DXVECTOR3& force)
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->AddForce(m_bodyID, JoltConverter::ToJolt(force));
}
//=========================================================
// 衝撃を加える
//=========================================================
void CRigidBodyComponent::AddImpulse(const D3DXVECTOR3& impulse)
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->AddImpulse(m_bodyID, JoltConverter::ToJolt(impulse));
}
//=========================================================
// 起こす / 眠らせる
//=========================================================
void CRigidBodyComponent::SetActive(bool isActive)
{
	// 動かない物は眠ったまま
	if (m_desc.motion == MOTION_STATIC) return;

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	if (isActive)
	{
		pBodyInterface->ActivateBody(m_bodyID);
	}
	else
	{
		pBodyInterface->DeactivateBody(m_bodyID);
	}
}
//=========================================================
// 起きているか
//=========================================================
bool CRigidBodyComponent::IsActive(void) const
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return false;

	return pBodyInterface->IsActive(m_bodyID);
}
//=========================================================
// 描画処理
//=========================================================
void CRigidBodyComponent::Draw(void)
{
	CPhysicsDebugRenderer* pDebug = CPhysicsDebugRenderer::GetInstance();
	if (!pDebug->IsVisible() || m_bodyID.IsInvalid()) return;

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr) return;

	// 状態で色を変える
	D3DXCOLOR col;
	if (m_desc.isTrigger)							col = PhysicsDebugColor::Trigger;
	else if (m_desc.motion == MOTION_STATIC)		col = PhysicsDebugColor::Static;
	else if (pBodyInterface->IsActive(m_bodyID))	col = PhysicsDebugColor::Active;
	else											col = PhysicsDebugColor::Sleep;

	// 物理世界での実際の位置と向き
	JPH::RVec3 pos;
	JPH::Quat rot;
	pBodyInterface->GetPositionAndRotation(m_bodyID, pos, rot);

	const D3DXVECTOR3 bodyPos = JoltConverter::ToD3DX(pos);
	const D3DXQUATERNION bodyRot = JoltConverter::ToD3DX(rot);
	const ColliderShape& shape = m_desc.shape;

	// 中心のずれ → 回転 → 移動
	D3DXMATRIX mtxOffset, mtxRot, mtxTrans;
	D3DXMatrixTranslation(&mtxOffset, shape.offset.x, shape.offset.y, shape.offset.z);
	D3DXMatrixRotationQuaternion(&mtxRot, &bodyRot);
	D3DXMatrixTranslation(&mtxTrans, bodyPos.x, bodyPos.y, bodyPos.z);
	const D3DXMATRIX mtx = mtxOffset * mtxRot * mtxTrans;

	switch (shape.type)
	{
	case ColliderShape::TYPE_MESH:
	case ColliderShape::TYPE_CONVEX:
		// 三角形の線は Jolt の形からそのまま取る
		DrawShapeTriangles(pDebug, pBodyInterface->GetShape(m_bodyID), pBodyInterface->GetCenterOfMassPosition(m_bodyID), rot, col);
		break;

	case ColliderShape::TYPE_SPHERE:
		pDebug->AddSphere(mtx, shape.fRadius, col);
		break;

	case ColliderShape::TYPE_CAPSULE:
		pDebug->AddCapsule(mtx, shape.fRadius, shape.fHalfHeight, col);
		break;

	case ColliderShape::TYPE_BOX:
	default:
		pDebug->AddBox(mtx, shape.halfSize, col);
		break;
	}
}
//=========================================================
// 回転速度の設定
//=========================================================
void CRigidBodyComponent::SetAngularVelocity(const D3DXVECTOR3& velocity)
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->SetAngularVelocity(m_bodyID, JoltConverter::ToJolt(velocity));
}
//=========================================================
// 回転速度の取得
//=========================================================
D3DXVECTOR3 CRigidBodyComponent::GetAngularVelocity(void) const
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return VECTOR3_NULL;

	return JoltConverter::ToD3DX(pBodyInterface->GetAngularVelocity(m_bodyID));
}
//=========================================================
// 回す力を加える
//=========================================================
void CRigidBodyComponent::AddTorque(const D3DXVECTOR3& torque)
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->AddTorque(m_bodyID, JoltConverter::ToJolt(torque));
}
//=========================================================
// 回す衝撃を加える
//=========================================================
void CRigidBodyComponent::AddAngularImpulse(const D3DXVECTOR3& impulse)
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->AddAngularImpulse(m_bodyID, JoltConverter::ToJolt(impulse));
}
//=========================================================
// グループの設定
//=========================================================
void CRigidBodyComponent::SetGroup(PhysicsGroup::Type group)
{
	m_desc.group = group;
	UpdateObjectLayer();
}
//=========================================================
// 当たる相手の設定
//=========================================================
void CRigidBodyComponent::SetMask(PhysicsGroup::Type mask)
{
	m_desc.mask = mask;
	UpdateObjectLayer();
}
//=========================================================
// 摩擦の設定
//=========================================================
void CRigidBodyComponent::SetFriction(float fFriction)
{
	m_desc.fFriction = fFriction;

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->SetFriction(m_bodyID, fFriction);
}
//=========================================================
// 反発の設定
//=========================================================
void CRigidBodyComponent::SetRestitution(float fRestitution)
{
	m_desc.fRestitution = fRestitution;

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->SetRestitution(m_bodyID, fRestitution);
}
//=========================================================
// 重力の倍率の設定
//=========================================================
void CRigidBodyComponent::SetGravityFactor(float fGravityFactor)
{
	m_desc.fGravityFactor = fGravityFactor;

	// 動かない物は重力を持たない
	if (m_desc.motion == MOTION_STATIC) return;

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->SetGravityFactor(m_bodyID, fGravityFactor);
}
//=========================================================
// 形を変える
//=========================================================
bool CRigidBodyComponent::SetShape(const ColliderShape& shape)
{
	// 三角形そのままの形は動く剛体には使えない
	if (shape.type == ColliderShape::TYPE_MESH && m_desc.motion == MOTION_DYNAMIC) return false;

	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return false;

	// 形の生成
	JPH::ShapeRefC pShape = shape.CreateJoltShape();
	if (pShape == nullptr) return false;

	// 物理で動く物だけ重さを計算し直して起こす
	const bool isDynamic = (m_desc.motion == MOTION_DYNAMIC);
	pBodyInterface->SetShape(m_bodyID, pShape.GetPtr(), isDynamic, isDynamic ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);

	m_desc.shape = shape;
	return true;
}
//=========================================================
// 物理世界での位置
//=========================================================
D3DXVECTOR3 CRigidBodyComponent::GetPosition(void) const
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return VECTOR3_NULL;

	return JoltConverter::ToD3DX(pBodyInterface->GetPosition(m_bodyID));
}
//=========================================================
// 物理世界での向き
//=========================================================
D3DXQUATERNION CRigidBodyComponent::GetRotation(void) const
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return QUATERNION_NULL;

	return JoltConverter::ToD3DX(pBodyInterface->GetRotation(m_bodyID));
}
//=========================================================
// 重心の位置
//=========================================================
D3DXVECTOR3 CRigidBodyComponent::GetCenterOfMass(void) const
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return VECTOR3_NULL;

	return JoltConverter::ToD3DX(pBodyInterface->GetCenterOfMassPosition(m_bodyID));
}
//=========================================================
// 質量
//=========================================================
float CRigidBodyComponent::GetMass(void) const
{
	if (m_desc.motion != MOTION_DYNAMIC || m_bodyID.IsInvalid()) return 0.0f;

	CPhysicsWorld* pWorld = CManager::GetInstance()->GetPhysicsWorld();
	if (pWorld == nullptr || pWorld->GetPhysicsSystem() == nullptr) return 0.0f;

	// 剛体を読み取り用にロックして調べる
	JPH::BodyLockRead lock(pWorld->GetPhysicsSystem()->GetBodyLockInterface(), m_bodyID);
	if (!lock.Succeeded()) return 0.0f;

	const float fInvMass = lock.GetBody().GetMotionProperties()->GetInverseMass();
	return (fInvMass > 0.0f) ? 1.0f / fInvMass : 0.0f;
}
//=========================================================
// グループ・マスクを物理世界へ反映
//=========================================================
void CRigidBodyComponent::UpdateObjectLayer(void)
{
	JPH::BodyInterface* pBodyInterface = GetBodyInterface();
	if (pBodyInterface == nullptr || m_bodyID.IsInvalid()) return;

	pBodyInterface->SetObjectLayer(m_bodyID, PhysicsLayer::Make(m_desc.group, m_desc.mask, m_desc.motion == MOTION_STATIC));
}
