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
	return PhysicsLayer::IsStatic(inLayer) ? PhysicsBroadPhaseLayer::NON_MOVING : PhysicsBroadPhaseLayer::MOVING;
}
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
//=========================================================
// ブロードフェーズレイヤー名の取得
//=========================================================
const char* CBroadPhaseLayerInterface::GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const
{
	return (inLayer == PhysicsBroadPhaseLayer::NON_MOVING) ? "NON_MOVING" : "MOVING";
}
#endif
//=========================================================
// オブジェクトレイヤーとブロードフェーズレイヤーの判定
//=========================================================
bool CObjectVsBroadPhaseLayerFilter::ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const
{
	// 動かない物は動く物とだけ当たる
	if (PhysicsLayer::IsStatic(inLayer1))
	{
		return inLayer2 == PhysicsBroadPhaseLayer::MOVING;
	}

	return true;
}
//=========================================================
// オブジェクトレイヤー同士の判定
//=========================================================
bool CObjectLayerPairFilter::ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const
{
	// 動かない物同士は当たらない
	if (PhysicsLayer::IsStatic(inObject1) && PhysicsLayer::IsStatic(inObject2)) return false;

	// お互いのマスクに相手のグループが入っている時だけ当たる
	const PhysicsGroup::Type group1 = PhysicsLayer::GetGroup(inObject1);
	const PhysicsGroup::Type group2 = PhysicsLayer::GetGroup(inObject2);
	const PhysicsGroup::Type mask1 = PhysicsLayer::GetMask(inObject1);
	const PhysicsGroup::Type mask2 = PhysicsLayer::GetMask(inObject2);

	return (group1 & mask2) != 0 && (group2 & mask1) != 0;
}
