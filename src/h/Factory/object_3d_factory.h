//=========================================================
//
// 3Dオブジェクトのファクトリー [ object_3d_factory.h ]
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
namespace Object3DFactory
{
	/// <summary>
	/// 3Dポリゴンのオブジェクトを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="rot">向き</param>
	/// <param name="size">大きさ</param>
	/// <param name="col">色</param>
	/// <param name="pTexName">テクスチャのファイル名</param>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreatePolygon(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR2& size,
		const D3DXCOLOR& col = COLOR_WHITE, const char* pTexName = nullptr, CGameObject::PRIORITY priority = CGameObject::PRIORITY_POLYGON3D);

	/// <summary>
	/// 当たり判定付きの3Dポリゴンを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="rot">向き</param>
	/// <param name="size">大きさ ( x = 横幅 / y = 奥行き )</param>
	/// <param name="desc">剛体の設定</param>
	/// <param name="col">色</param>
	/// <param name="pTexName">テクスチャのファイル名 ( nullptr で無し )</param>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreatePhysicsPolygon(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR2& size,
		const D3DXCOLOR& col = COLOR_WHITE, const char* pTexName = nullptr, CGameObject::PRIORITY priority = CGameObject::PRIORITY_POLYGON3D);

	/// <summary>
	/// ビルボードのオブジェクトを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="size">大きさ</param>
	/// <param name="col">色</param>
	/// <param name="pTexName">テクスチャのファイル名 ( nullptr で無し )</param>
	/// <param name="isLockY">縦向きのまま横だけカメラを向くか</param>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateBillboard(const D3DXVECTOR3& pos, const D3DXVECTOR2& size, const D3DXCOLOR& col = COLOR_WHITE,
		const char* pTexName = nullptr, bool isLockY = false, CGameObject::PRIORITY priority = CGameObject::PRIORITY_BILLBOARD);

	/// <summary>
	/// 見た目の無い当たり判定だけのオブジェクトを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="rot">向き</param>
	/// <param name="desc">剛体の設定</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateCollider(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const CRigidBodyComponent::Desc& desc);
};
