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
};
