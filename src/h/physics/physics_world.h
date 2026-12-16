//=========================================================
//
// 物理世界処理 [ physics_world.h ]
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
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include "physics/physics_layer_filter.h"
#include "physics/physics_contact_listener.h"
#include "physics/collision_observer.h"
#include "physics/physics_layer.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CGameObject;

//*********************************************************
// 物理世界クラスを定義
//*********************************************************
class CPhysicsWorld
{
public:

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr JPH::uint MAX_BODIES = 4096;				// 剛体の最大数
		static constexpr JPH::uint NUM_BODY_MUTEXES = 0;			// 0で自動
		static constexpr JPH::uint MAX_BODY_PAIRS = 16384;			// 当たりそうな組の最大数
		static constexpr JPH::uint MAX_CONTACT_CONSTRAINTS = 10240;	// 接触の最大数
		static constexpr size_t TEMP_ALLOCATOR_SIZE = 10 * 1024 * 1024;	// 1フレームの作業用メモリ
		static constexpr float FIXED_TIME_STEP = 1.0f / 60.0f;		// 1回の更新で進める時間
		static constexpr int MAX_STEPS = 4;							// 1フレームで進める最大回数
		static constexpr float UNIT_SCALE = 100.0f;					// 1メートルが何単位か
		static constexpr float CONTACT_SCALE = 100.0f;				// 接触の距離にかける倍率 ( Jolt が重い時は 10 くらいまで下げる )
	};

	//*************************
	// レイが当たった結果
	//*************************
	struct RAYCAST_HIT
	{
		D3DXVECTOR3 pos = VECTOR3_NULL;		// 当たった位置
		D3DXVECTOR3 normal = VECTOR3_NULL;	// 当たった面の向き
		float fDistance = 0.0f;				// 始点からの距離
		CGameObject* pObject = nullptr;		// 当たったオブジェクト
		JPH::BodyID bodyID;					// 当たった剛体ID
	};

	CPhysicsWorld();
	~CPhysicsWorld();

	// コピー禁止
	CPhysicsWorld(const CPhysicsWorld&) = delete;
	CPhysicsWorld& operator=(const CPhysicsWorld&) = delete;

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="gravity">重力</param>
	HRESULT Init(const D3DXVECTOR3& gravity);
	void Uninit(void);

	/// <summary>
	/// 物理の更新
	/// </summary>
	/// <param name="fDeltaTime">前回からの経過時間</param>
	void Update(float fDeltaTime = Config::FIXED_TIME_STEP);

	/// <summary>
	/// ブロードフェーズの最適化
	/// </summary>
	void OptimizeBroadPhase(void);

	/// <summary>
	/// レイを飛ばして一番近い当たりを調べる ( トリガーには当たらない )
	/// </summary>
	/// <param name="start">始点</param>
	/// <param name="dir">向き ( 長さは関係ない )</param>
	/// <param name="fLength">レイの長さ</param>
	/// <param name="outHit">当たった結果</param>
	/// <param name="mask">当たる相手のグループ</param>
	/// <param name="ignoreBody">無視する剛体 ( 自分など )</param>
	/// <returns>当たったら true</returns>
	bool RayCast(const D3DXVECTOR3& start, const D3DXVECTOR3& dir, float fLength, RAYCAST_HIT& outHit,
		PhysicsGroup::Type mask = PhysicsGroup::MASK_ALL, const JPH::BodyID& ignoreBody = JPH::BodyID()) const;

	void SetGravity(const D3DXVECTOR3& gravity);	// 重力の設定
	D3DXVECTOR3 GetGravity(void) const;				// 重力の取得

	JPH::PhysicsSystem* GetPhysicsSystem(void) const { return m_pPhysicsSystem.get(); }		// 物理システムの取得
	JPH::BodyInterface& GetBodyInterface(void) const;										// 剛体操作の取得
	JPH::BodyInterface& GetBodyInterfaceNoLock(void) const;									// 剛体操作の取得 ( ロック無し。物理の更新中は使わない )
	CCollisionObserver* GetCollisionObserver(void) const { return m_pCollisionObserver.get(); }	// 当たり判定の通知の取得

private:

	std::unique_ptr<JPH::TempAllocatorImpl> m_pTempAllocator;		// 作業用メモリ
	std::unique_ptr<JPH::JobSystemThreadPool> m_pJobSystem;			// マルチスレッド処理
	std::unique_ptr<CBroadPhaseLayerInterface> m_pBroadPhaseLayer;	// レイヤーの対応表
	std::unique_ptr<CObjectVsBroadPhaseLayerFilter> m_pObjectVsBroadPhaseFilter;	// レイヤーの判定
	std::unique_ptr<CObjectLayerPairFilter> m_pObjectLayerPairFilter;				// レイヤー同士の判定
	std::unique_ptr<CPhysicsContactListener> m_pContactListener;	// 接触の受け取り
	std::unique_ptr<CCollisionObserver> m_pCollisionObserver;		// 当たり判定の通知
	std::unique_ptr<JPH::PhysicsSystem> m_pPhysicsSystem;			// 物理システム
	float m_fAccumulator;	// 貯まった経過時間
	bool m_isInit;			// 初期化済みか
};