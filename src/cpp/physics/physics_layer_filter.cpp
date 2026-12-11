//=========================================================
//
// 物理レイヤーの当たり判定フィルター [ physics_layer_filter.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "physics/physics_layer_filter.h"

//=========================================================
// コンストラクタ
//=========================================================
CBroadPhaseLayerInterface::CBroadPhaseLayerInterface()
{
	m_aObjectToBroadPhase[PhysicsLayer::NON_MOVING] = PhysicsBroadPhaseLayer::NON_MOVING;
	m_aObjectToBroadPhase[PhysicsLayer::MOVING] = PhysicsBroadPhaseLayer::MOVING;
}
//=========================================================
// ブロードフェーズレイヤー数の取得
//=========================================================
JPH::uint CBroadPhaseLayerInterface::GetNumBroadPhaseLayers(void) const
{
	return PhysicsBroadPhaseLayer::NUM_LAYERS;
}
//=========================================================
// オブジェクトレイヤーに対応するブロードフェーズレイヤーの取得
//=========================================================
JPH::BroadPhaseLayer CBroadPhaseLayerInterface::GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const
{
	JPH_ASSERT(inLayer < PhysicsLayer::NUM_LAYERS);
	return m_aObjectToBroadPhase[inLayer];
}
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
//=========================================================
// ブロードフェーズレイヤー名の取得 ( プロファイラー用 )
//=========================================================
const char* CBroadPhaseLayerInterface::GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const
{
	switch (static_cast<JPH::BroadPhaseLayer::Type>(inLayer))
	{
	case static_cast<JPH::BroadPhaseLayer::Type>(PhysicsBroadPhaseLayer::NON_MOVING):	return "NON_MOVING";
	case static_cast<JPH::BroadPhaseLayer::Type>(PhysicsBroadPhaseLayer::MOVING):		return "MOVING";
	default:																			return "INVALID";
	}
}
#endif
//=========================================================
// オブジェクトレイヤーとブロードフェーズレイヤーの判定
//=========================================================
bool CObjectVsBroadPhaseLayerFilter::ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const
{
	switch (inLayer1)
	{
	case PhysicsLayer::NON_MOVING:
		// 動かない物は動く物とだけ当たる
		return inLayer2 == PhysicsBroadPhaseLayer::MOVING;

	case PhysicsLayer::MOVING:
		// 動く物は全部と当たる
		return true;

	default:
		JPH_ASSERT(false);
		return false;
	}
}
//=========================================================
// オブジェクトレイヤー同士の判定
//=========================================================
bool CObjectLayerPairFilter::ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const
{
	switch (inObject1)
	{
	case PhysicsLayer::NON_MOVING:
		// 動かない物同士は当たらない
		return inObject2 == PhysicsLayer::MOVING;

	case PhysicsLayer::MOVING:
		return true;

	default:
		JPH_ASSERT(false);
		return false;
	}
}