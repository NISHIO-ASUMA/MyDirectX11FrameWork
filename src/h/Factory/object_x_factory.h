//=========================================================
//
// Xファイルモデルのファクトリー [ object_x_factory.h ]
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
#include "object/game_object.h"
#include "component/rigidbody_component.h"

//*********************************************************
// ファクトリー空間定義
//*********************************************************
namespace ObjectXFactory
{
	/// <summary>
	/// Xファイルモデルのオブジェクトを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="rot">向き</param>
	/// <param name="scale">拡大率</param>
	/// <param name="pModelName">モデルのファイル名</param>
	/// <param name="col">モデル全体に掛ける色</param>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateNormalModel(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR3& scale, const char* pModelName,
		const D3DXCOLOR& col = COLOR_WHITE, CGameObject::PRIORITY priority = CGameObject::PRIORITY_MODEL);

	/// <summary>
	/// 当たり判定付きのXファイルモデルを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="rot">向き</param>
	/// <param name="scale">拡大率</param>
	/// <param name="pModelName">モデルのファイル名</param>
	/// <param name="motion">動き方</param>
	/// <param name="shapeType">当たり判定の形 ( モデルの大きさに自動で合わせる )</param>
	/// <param name="col">モデル全体に掛ける色</param>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreatePhysicsModel(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR3& scale, const char* pModelName,
		CRigidBodyComponent::MOTION motion = CRigidBodyComponent::MOTION_DYNAMIC, ColliderShape::TYPE shapeType = ColliderShape::TYPE_BOX,
		const D3DXCOLOR& col = COLOR_WHITE, CGameObject::PRIORITY priority = CGameObject::PRIORITY_MODEL);
};
