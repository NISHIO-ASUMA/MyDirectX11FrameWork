//=========================================================
//
// キャラクターファクトリー [ charactor_factory.h ]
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
#include "physics/physics_layer.h"

//*********************************************************
// ファクトリー空間定義
//*********************************************************
namespace CharactorFactory
{
	/// <summary>
	/// モーション付きの基本キャラクターを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="rot">向き</param>
	/// <param name="pMotionFile">モーションファイル名</param>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* SimpleCharactor(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const char* pMotionFile,
		CGameObject::PRIORITY priority = CGameObject::PRIORITY_CHARACTER);

	/// <summary>
	/// カプセルの剛体を持ったキャラクターを生成する ( 足元が位置になる )
	/// </summary>
	/// <param name="pos">足元の位置</param>
	/// <param name="rot">向き</param>
	/// <param name="pMotionFile">モーションファイル名</param>
	/// <param name="fRadius">カプセルの半径</param>
	/// <param name="fHeight">カプセル全体の高さ</param>
	/// <param name="group">自分のグループ</param>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* PhysicsCharactor(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const char* pMotionFile,
		float fRadius = 20.0f, float fHeight = 80.0f, PhysicsGroup::Type group = PhysicsGroup::GROUP_PLAYER,
		CGameObject::PRIORITY priority = CGameObject::PRIORITY_CHARACTER);
};