//=========================================================
//
// 物理レイヤー定義 [ physics_layer.h ]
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
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>

//*********************************************************
// 剛体ごとに設定する当たり判定の種類
//*********************************************************
namespace PhysicsLayer
{
	constexpr JPH::ObjectLayer NON_MOVING = 0;	// 動かない物
	constexpr JPH::ObjectLayer MOVING = 1;		// 動く物
	constexpr JPH::ObjectLayer NUM_LAYERS = 2;	// レイヤー数
}

//*********************************************************
// 大まかな判定用の分類
//*********************************************************
namespace PhysicsBroadPhaseLayer
{
	constexpr JPH::BroadPhaseLayer NON_MOVING(0);	// 動かない物
	constexpr JPH::BroadPhaseLayer MOVING(1);		// 動く物
	constexpr JPH::uint NUM_LAYERS = 2;				// レイヤー数
}
