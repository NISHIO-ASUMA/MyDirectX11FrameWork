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

static_assert(JPH_OBJECT_LAYER_BITS >= 32, "Jolt.props で JPH_OBJECT_LAYER_BITS=32 にしてください");

//*********************************************************
// 当たり判定のグループとマスク
//*********************************************************
namespace PhysicsGroup
{
	using Type = JPH::uint16;

	//*************************
	// グループ ( 自分が何者か )
	// 1 << 14 まで追加できる ( 1 << 15 は内部で使う )
	//*************************
	enum GROUP : Type
	{
		GROUP_NONE = 0,				// 何も無し
		GROUP_DEFAULT = 1 << 0,		// 標準
		GROUP_GROUND = 1 << 1,		// 地面
		GROUP_PLAYER = 1 << 2,		// プレイヤー
		GROUP_ENEMY = 1 << 3,		// 敵
		GROUP_MAPOBJECT = 1 << 4,	// マップオブジェクト
		GROUP_ALL = 0x7FFF			// 全部
	};

	//*************************
	// マスク
	// お互いのマスクに相手のグループが入っている時だけ当たる
	//*************************
	enum MASK : Type
	{
		MASK_NONE = 0,				// 何とも当たらない
		MASK_ALL = GROUP_ALL,		// 全部と当たる
		MASK_DEFAULT = GROUP_ALL,	// 標準 ( 全部と当たる )
		MASK_GROUND = GROUP_ALL,	// 地面 ( 全部と当たる )
		MASK_PLAYER = GROUP_DEFAULT | GROUP_GROUND | GROUP_ENEMY | GROUP_MAPOBJECT,		// プレイヤー
		MASK_ENEMY = GROUP_DEFAULT | GROUP_GROUND | GROUP_PLAYER | GROUP_MAPOBJECT,		// 敵
		MASK_MAPOBJECT = GROUP_DEFAULT | GROUP_GROUND | GROUP_PLAYER | GROUP_ENEMY | GROUP_MAPOBJECT	// マップオブジェクト
	};

	// | でまとめても型が変わらないようにする
	constexpr GROUP operator|(GROUP a, GROUP b) { return static_cast<GROUP>(static_cast<Type>(a) | static_cast<Type>(b)); }
	constexpr MASK operator|(MASK a, MASK b) { return static_cast<MASK>(static_cast<Type>(a) | static_cast<Type>(b)); }

	// グループの組み合わせをそのままマスクにする
	constexpr MASK ToMask(GROUP group) { return static_cast<MASK>(group); }
}

//*********************************************************
// オブジェクトレイヤー ( グループ・マスク・動かない印を1つにまとめた値 )
//   0～14bit : 自分のグループ
//   15bit    : 動かない物の印
//   16～30bit: 当たる相手のグループ ( マスク )
//*********************************************************
namespace PhysicsLayer
{
	constexpr JPH::uint32 STATIC_BIT = 1u << 15;	// 動かない物の印

	// レイヤーを作る
	constexpr JPH::ObjectLayer Make(PhysicsGroup::Type group, PhysicsGroup::Type mask, bool isStatic)
	{
		return static_cast<JPH::ObjectLayer>(
			(static_cast<JPH::uint32>(group) & PhysicsGroup::GROUP_ALL) |
			(isStatic ? STATIC_BIT : 0u) |
			((static_cast<JPH::uint32>(mask) & PhysicsGroup::GROUP_ALL) << 16));
	}

	// 取り出し
	constexpr PhysicsGroup::Type GetGroup(JPH::ObjectLayer layer) { return static_cast<PhysicsGroup::Type>(layer & PhysicsGroup::GROUP_ALL); }
	constexpr PhysicsGroup::Type GetMask(JPH::ObjectLayer layer) { return static_cast<PhysicsGroup::Type>((layer >> 16) & PhysicsGroup::GROUP_ALL); }
	constexpr bool IsStatic(JPH::ObjectLayer layer) { return (layer & STATIC_BIT) != 0; }
}

//*********************************************************
// ブロードフェーズレイヤー ( 大まかな判定用の分類 )
//*********************************************************
namespace PhysicsBroadPhaseLayer
{
	constexpr JPH::BroadPhaseLayer NON_MOVING(0);	// 動かない物
	constexpr JPH::BroadPhaseLayer MOVING(1);		// 動く物
	constexpr JPH::uint NUM_LAYERS = 2;				// レイヤー数
}
