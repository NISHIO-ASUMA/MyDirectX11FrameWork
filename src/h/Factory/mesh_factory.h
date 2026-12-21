//=========================================================
//
// メッシュのファクトリー [ mesh_factory.h ]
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
#include "component/mesh_config.h"

//*********************************************************
// ファクトリー空間定義
//*********************************************************
namespace MeshFactory
{
	//*************************
	// フィールドの生成設定
	//*************************
	struct FieldDesc
	{
		D3DXVECTOR3 rot = VECTOR3_NULL;			// 向き
		Mesh::FieldParam field;					// 地面の形
		Mesh::Desc mesh;						// メッシュ共通の設定
		Mesh::NoiseParam noise;					// ノイズの起伏 ( 強さ0で無し )
		std::vector<Mesh::HillParam> hills;		// 丘・くぼみ ( ノイズの後に足す )
		bool isCollision = true;				// 当たり判定を付けるか
		float fFriction = 1.0f;					// 摩擦
		CGameObject::PRIORITY priority = CGameObject::PRIORITY_MESH;	// 描画番号
	};

	//*************************
	// シリンダーの生成設定
	//*************************
	struct CylinderDesc
	{
		D3DXVECTOR3 rot = VECTOR3_NULL;			// 向き
		Mesh::CylinderParam cylinder;			// 筒の形
		Mesh::Desc mesh;						// メッシュ共通の設定
		bool isCollision = false;				// 当たり判定を付けるか
		float fFriction = 1.0f;					// 摩擦
		CGameObject::PRIORITY priority = CGameObject::PRIORITY_MESH;	// 描画番号
	};

	//*************************
	// リングの生成設定
	//*************************
	struct RingDesc
	{
		D3DXVECTOR3 rot = VECTOR3_NULL;			// 向き
		Mesh::RingParam ring;					// 輪の形
		Mesh::Desc mesh;						// メッシュ共通の設定
		CGameObject::PRIORITY priority = CGameObject::PRIORITY_MESH;	// 描画番号
	};

	/// <summary>
	/// フィールドを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="nDivX">横の分割数</param>
	/// <param name="nDivZ">奥の分割数</param>
	/// <param name="blockSize">1マスの大きさ</param>
	/// <param name="pTexName">テクスチャのファイル名</param>
	/// <param name="isCollision">当たり判定を付けるか</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateField(const D3DXVECTOR3& pos, int nDivX, int nDivZ, const D3DXVECTOR2& blockSize,
		const char* pTexName = nullptr, bool isCollision = true);

	/// <summary>
	/// フィールドを生成する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="desc">生成設定</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateField(const D3DXVECTOR3& pos, const FieldDesc& desc);

	/// <summary>
	/// シリンダーを生成する
	/// </summary>
	/// <param name="pos">位置 ( 下の中心 )</param>
	/// <param name="fRadius">半径</param>
	/// <param name="fHeight">高さ</param>
	/// <param name="nDivRound">周りの分割数</param>
	/// <param name="pTexName">テクスチャのファイル名</param>
	/// <param name="face">見える面 ( 背景の壁なら FACE_INSIDE )</param>
	/// <param name="isCollision">当たり判定を付けるか</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateCylinder(const D3DXVECTOR3& pos, float fRadius, float fHeight, int nDivRound = Mesh::DEFAULT_DIV,
		const char* pTexName = nullptr, Mesh::FACE face = Mesh::FACE_OUTSIDE, bool isCollision = false);

	/// <summary>
	/// シリンダーを生成する
	/// </summary>
	/// <param name="pos">位置 </param>
	/// <param name="desc">生成設定</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateCylinder(const D3DXVECTOR3& pos, const CylinderDesc& desc);

	/// <summary>
	/// リングを生成する
	/// </summary>
	/// <param name="pos">位置 ( 中心 )</param>
	/// <param name="fInnerRadius">内側の半径</param>
	/// <param name="fOuterRadius">外側の半径</param>
	/// <param name="col">色</param>
	/// <param name="nDivRound">周りの分割数</param>
	/// <param name="pTexName">テクスチャのファイル名</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateRing(const D3DXVECTOR3& pos, float fInnerRadius, float fOuterRadius, const D3DXCOLOR& col = COLOR_WHITE,
		int nDivRound = Mesh::DEFAULT_DIV, const char* pTexName = nullptr);

	/// <summary>
	/// リングを生成する
	/// </summary>
	/// <param name="pos">位置 ( 中心 )</param>
	/// <param name="desc">生成設定</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateRing(const D3DXVECTOR3& pos, const RingDesc& desc);
};
