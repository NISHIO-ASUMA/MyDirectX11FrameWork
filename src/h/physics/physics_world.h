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
		static constexpr JPH::uint MAX_BODY_PAIRS = 4096;			// 当たりそうな組の最大数
		static constexpr JPH::uint MAX_CONTACT_CONSTRAINTS = 2048;	// 接触の最大数
		static constexpr size_t TEMP_ALLOCATOR_SIZE = 10 * 1024 * 1024;	// 1フレームの作業用メモリ
		static constexpr float FIXED_TIME_STEP = 1.0f / 60.0f;		// 1回の更新で進める時間
		static constexpr int MAX_STEPS = 4;							// 1フレームで進める最大回数
	};

	CPhysicsWorld();
	~CPhysicsWorld();

	// コピー禁止
	CPhysicsWorld(const CPhysicsWorld&) = delete;
	CPhysicsWorld& operator=(const CPhysicsWorld&) = delete;

	HRESULT Init(void);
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

	void SetGravity(const D3DXVECTOR3& gravity);	// 重力の設定
	D3DXVECTOR3 GetGravity(void) const;				// 重力の取得

	JPH::PhysicsSystem* GetPhysicsSystem(void) const { return m_pPhysicsSystem.get(); }		// 物理システムの取得
	JPH::BodyInterface& GetBodyInterface(void) const;										// 剛体操作の取得

private:

	std::unique_ptr<JPH::TempAllocatorImpl> m_pTempAllocator;		// 作業用メモリ
	std::unique_ptr<JPH::JobSystemThreadPool> m_pJobSystem;			// マルチスレッド処理
	std::unique_ptr<CBroadPhaseLayerInterface> m_pBroadPhaseLayer;	// レイヤーの対応表
	std::unique_ptr<CObjectVsBroadPhaseLayerFilter> m_pObjectVsBroadPhaseFilter;	// レイヤーの判定
	std::unique_ptr<CObjectLayerPairFilter> m_pObjectLayerPairFilter;				// レイヤー同士の判定
	std::unique_ptr<JPH::PhysicsSystem> m_pPhysicsSystem;			// 物理システム
	float m_fAccumulator;	// 貯まった経過時間
	bool m_isInit;			// 初期化済みか
};