//=========================================================
//
// 物理レイヤーの当たり判定フィルター [ physics_layer_filter.h ]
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
#include "physics/physics_layer.h"

//*********************************************************
// オブジェクトレイヤー → ブロードフェーズレイヤーの対応表
//*********************************************************
class CBroadPhaseLayerInterface final : public JPH::BroadPhaseLayerInterface
{
public:

	JPH::uint GetNumBroadPhaseLayers(void) const override;
	JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override;

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
	const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override;
#endif
};

//*********************************************************
// オブジェクトレイヤーとブロードフェーズレイヤーが当たるか
//*********************************************************
class CObjectVsBroadPhaseLayerFilter final : public JPH::ObjectVsBroadPhaseLayerFilter
{
public:

	bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override;
};

//*********************************************************
// オブジェクトレイヤー同士が当たるか ( グループとマスクで判定 )
//*********************************************************
class CObjectLayerPairFilter final : public JPH::ObjectLayerPairFilter
{
public:

	bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override;
};
