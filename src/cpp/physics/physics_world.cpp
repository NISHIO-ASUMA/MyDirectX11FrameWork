//=========================================================
//
// 物理世界処理 [ physics_world.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "physics/physics_world.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <thread>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include "physics/physics_report.h"
#include "utility/profiler.h"
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/Body.h>

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// レイが当たるグループを選ぶ
	class CRayLayerFilter final : public JPH::ObjectLayerFilter
	{
	public:
		explicit CRayLayerFilter(PhysicsGroup::Type mask) : m_mask(mask) {}

		bool ShouldCollide(JPH::ObjectLayer layer) const override
		{
			return (PhysicsLayer::GetGroup(layer) & m_mask) != 0;
		}

	private:
		PhysicsGroup::Type m_mask;	// 当たる相手
	};

	// 自分とトリガーには当てない
	class CRayBodyFilter final : public JPH::BodyFilter
	{
	public:
		explicit CRayBodyFilter(const JPH::BodyID& ignoreBody) : m_ignoreBody(ignoreBody) {}

		bool ShouldCollide(const JPH::BodyID& bodyID) const override { return bodyID != m_ignoreBody; }
		bool ShouldCollideLocked(const JPH::Body& body) const override { return !body.IsSensor(); }

	private:
		JPH::BodyID m_ignoreBody;	// 無視する剛体
	};
}

//=========================================================
// コンストラクタ
//=========================================================
CPhysicsWorld::CPhysicsWorld() : m_pTempAllocator(nullptr),
m_pJobSystem(nullptr),
m_pBroadPhaseLayer(nullptr),
m_pObjectVsBroadPhaseFilter(nullptr),
m_pObjectLayerPairFilter(nullptr),
m_pContactListener(nullptr),
m_pCollisionObserver(nullptr),
m_pPhysicsSystem(nullptr),
m_fAccumulator(0.0f),
m_isInit(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CPhysicsWorld::~CPhysicsWorld()
{
	Uninit();
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CPhysicsWorld::Init(const D3DXVECTOR3& gravity)
{
	if (m_isInit) return S_OK;

	// Jolt本体の準備
	JPH::RegisterDefaultAllocator();
	PhysicsReport::Setup();
	JPH::Factory::sInstance = new JPH::Factory();
	JPH::RegisterTypes();

	m_isInit = true;

	// 作業用メモリ
	m_pTempAllocator = std::make_unique<JPH::TempAllocatorImpl>(Config::TEMP_ALLOCATOR_SIZE);

	// マルチスレッド処理
	const int nNumThreads = (std::max)(1, static_cast<int>(std::thread::hardware_concurrency()) - 1);
	m_pJobSystem = std::make_unique<JPH::JobSystemThreadPool>(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, nNumThreads);

	// レイヤーの設定
	m_pBroadPhaseLayer = std::make_unique<CBroadPhaseLayerInterface>();
	m_pObjectVsBroadPhaseFilter = std::make_unique<CObjectVsBroadPhaseLayerFilter>();
	m_pObjectLayerPairFilter = std::make_unique<CObjectLayerPairFilter>();

	// 物理システムの生成
	m_pPhysicsSystem = std::make_unique<JPH::PhysicsSystem>();
	m_pPhysicsSystem->Init(
		Config::MAX_BODIES,
		Config::NUM_BODY_MUTEXES,
		Config::MAX_BODY_PAIRS,
		Config::MAX_CONTACT_CONSTRAINTS,
		*m_pBroadPhaseLayer,
		*m_pObjectVsBroadPhaseFilter,
		*m_pObjectLayerPairFilter);

	// 重力
	m_pPhysicsSystem->SetGravity(JoltConverter::ToJolt(gravity));

	// Jolt の初期値はメートル単位なので、このゲームの単位に合わせる
	const float fScale = Config::UNIT_SCALE;
	const float fContactScale = Config::CONTACT_SCALE;
	JPH::PhysicsSettings settings = m_pPhysicsSystem->GetPhysicsSettings();
	settings.mPointVelocitySleepThreshold *= fScale;					// 止まったとみなす速さ
	settings.mSpeculativeContactDistance *= fContactScale;						// 早めに接触を見つける距離
	settings.mPenetrationSlop *= fContactScale;								// めり込みを許す量
	settings.mMaxPenetrationDistance *= fContactScale;							// 1回で押し戻す最大量
	settings.mManifoldTolerance *= fContactScale;								// 接触点をまとめる距離
	settings.mMinVelocityForRestitution *= fScale;						// 跳ね返る最低の速さ
	settings.mBodyPairCacheMaxDeltaPositionSq *= fScale * fScale;		// 前の接触を使い回せる移動量
	settings.mContactPointPreserveLambdaMaxDistSq *= fScale * fScale;	// 前の接触の力を引き継げる距離
	settings.mInternalEdgeRemovalVertexToleranceSq *= fScale * fScale;	// メッシュの継ぎ目の判定
	m_pPhysicsSystem->SetPhysicsSettings(settings);

	// 当たり判定の通知
	m_pContactListener = std::make_unique<CPhysicsContactListener>();
	m_pCollisionObserver = std::make_unique<CCollisionObserver>();
	m_pPhysicsSystem->SetContactListener(m_pContactListener.get());

	m_fAccumulator = 0.0f;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CPhysicsWorld::Uninit(void)
{
	if (!m_isInit) return;

	// 作った順の逆に破棄する
	m_pPhysicsSystem.reset();
	m_pCollisionObserver.reset();
	m_pContactListener.reset();
	m_pObjectLayerPairFilter.reset();
	m_pObjectVsBroadPhaseFilter.reset();
	m_pBroadPhaseLayer.reset();
	m_pJobSystem.reset();
	m_pTempAllocator.reset();

	// Jolt本体の終了処理
	JPH::UnregisterTypes();
	delete JPH::Factory::sInstance;
	JPH::Factory::sInstance = nullptr;

	m_fAccumulator = 0.0f;
	m_isInit = false;
}
//=========================================================
// 更新処理
//=========================================================
void CPhysicsWorld::Update(float fDeltaTime)
{
	if (!m_pPhysicsSystem) return;

	// 経過時間を貯める
	m_fAccumulator += fDeltaTime;
	const float fMaxTime = Config::FIXED_TIME_STEP * Config::MAX_STEPS;
	if (m_fAccumulator > fMaxTime) m_fAccumulator = fMaxTime;

	// 固定時間ずつ進める
	while (m_fAccumulator >= Config::FIXED_TIME_STEP)
	{
		CProfiler::CScope scope("  Jolt");
		m_pPhysicsSystem->Update(Config::FIXED_TIME_STEP, 1, m_pTempAllocator.get(), m_pJobSystem.get());
		m_fAccumulator -= Config::FIXED_TIME_STEP;
	}

	// 当たり判定の通知
	if (m_pCollisionObserver && m_pContactListener)
	{
		CProfiler::CScope scope("  当たり判定の通知");
		m_pCollisionObserver->Dispatch(*m_pContactListener, m_pPhysicsSystem->GetBodyInterfaceNoLock());
	}
}
//=========================================================
// ブロードフェーズの最適化
//=========================================================
void CPhysicsWorld::OptimizeBroadPhase(void)
{
	if (m_pPhysicsSystem) m_pPhysicsSystem->OptimizeBroadPhase();
}
//=========================================================
// 重力の設定
//=========================================================
void CPhysicsWorld::SetGravity(const D3DXVECTOR3& gravity)
{
	if (m_pPhysicsSystem) m_pPhysicsSystem->SetGravity(JoltConverter::ToJolt(gravity));
}
//=========================================================
// 重力の取得
//=========================================================
D3DXVECTOR3 CPhysicsWorld::GetGravity(void) const
{
	if (!m_pPhysicsSystem) return VECTOR3_NULL;

	return JoltConverter::ToD3DX(m_pPhysicsSystem->GetGravity());
}
//=========================================================
// 剛体操作の取得
//=========================================================
JPH::BodyInterface& CPhysicsWorld::GetBodyInterface(void) const
{
	JPH_ASSERT(m_pPhysicsSystem != nullptr);
	return m_pPhysicsSystem->GetBodyInterface();
}
//=========================================================
// 剛体操作の取得 ( ロック無し )
//=========================================================
JPH::BodyInterface& CPhysicsWorld::GetBodyInterfaceNoLock(void) const
{
	// 物理の更新はこのスレッドで終わってから戻るので、その外ならロックしなくてよい
	JPH_ASSERT(m_pPhysicsSystem != nullptr);
	return m_pPhysicsSystem->GetBodyInterfaceNoLock();
}
//=========================================================
// レイを飛ばして一番近い当たりを調べる
//=========================================================
bool CPhysicsWorld::RayCast(const D3DXVECTOR3& start, const D3DXVECTOR3& dir, float fLength, RAYCAST_HIT& outHit,
	PhysicsGroup::Type mask, const JPH::BodyID& ignoreBody) const
{
	if (!m_pPhysicsSystem || fLength <= 0.0f) return false;

	// 向きの長さをレイの長さにする
	D3DXVECTOR3 dirNormal;
	D3DXVec3Normalize(&dirNormal, &dir);
	if (D3DXVec3LengthSq(&dirNormal) <= 0.0f) return false;

	const JPH::RRayCast ray(JoltConverter::ToJoltPos(start), JoltConverter::ToJolt(dirNormal * fLength));
	JPH::RayCastResult result;

	const CRayLayerFilter layerFilter(mask);
	const CRayBodyFilter bodyFilter(ignoreBody);

	if (!m_pPhysicsSystem->GetNarrowPhaseQuery().CastRay(ray, result, JPH::BroadPhaseLayerFilter(), layerFilter, bodyFilter)) return false;

	// 当たった位置
	const JPH::RVec3 hitPos = ray.GetPointOnRay(result.mFraction);

	outHit = RAYCAST_HIT();
	outHit.pos = JoltConverter::ToD3DX(hitPos);
	outHit.fDistance = fLength * result.mFraction;
	outHit.bodyID = result.mBodyID;

	// 面の向きと持ち主
	JPH::BodyLockRead lock(m_pPhysicsSystem->GetBodyLockInterface(), result.mBodyID);
	if (lock.Succeeded())
	{
		const JPH::Body& body = lock.GetBody();
		outHit.normal = JoltConverter::ToD3DX(body.GetWorldSpaceSurfaceNormal(result.mSubShapeID2, hitPos));
		outHit.pObject = reinterpret_cast<CGameObject*>(body.GetUserData());
	}

	return true;
}
