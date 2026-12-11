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
	/// <param name="size">大きさ ( x = 横幅 / y = 奥行き )</param>
	/// <param name="col">色</param>
	/// <param name="pTexName">テクスチャのファイル名 ( nullptr で無し )</param>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreatePolygon(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR2& size,
		const D3DXCOLOR& col = COLOR_WHITE, const char* pTexName = nullptr, CGameObject::PRIORITY priority = CGameObject::PRIORITY_POLYGON3D);
};
