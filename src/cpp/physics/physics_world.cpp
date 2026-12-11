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
		m_pPhysicsSystem->Update(Config::FIXED_TIME_STEP, 1, m_pTempAllocator.get(), m_pJobSystem.get());
		m_fAccumulator -= Config::FIXED_TIME_STEP;
	}

	// 当たり判定の通知 ( メインスレッドでまとめて送る )
	if (m_pCollisionObserver && m_pContactListener)
	{
		m_pCollisionObserver->Dispatch(*m_pContactListener);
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