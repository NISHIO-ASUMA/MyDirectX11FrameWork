//=========================================================
//
// 当たり判定の形 [ collider_shape.h ]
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
#include <Jolt/Physics/Collision/Shape/Shape.h>

//*********************************************************
// 当たり判定の形の設定
//*********************************************************
struct ColliderShape
{
	//*************************
	// 形の種類
	//*************************
	enum TYPE
	{
		TYPE_BOX,		// 箱
		TYPE_SPHERE,	// 球
		TYPE_CAPSULE,	// カプセル
		TYPE_MESH,		// モデルの三角形そのまま ( STATIC / KINEMATIC のみ )
		TYPE_CONVEX,	// モデルを包む凸の形 ( DYNAMIC でも使える )
		TYPE_MAX
	};

	//*************************
	// 頂点で渡す三角形 ( メッシュの形から作る時に使う )
	//*************************
	struct TriangleData
	{
		std::vector<D3DXVECTOR3> vertices;	// 頂点
		std::vector<UINT> indices;			// インデックス ( 3つで1枚 )
	};

	TYPE type = TYPE_BOX;										// 形
	D3DXVECTOR3 halfSize = D3DXVECTOR3(0.5f, 0.5f, 0.5f);		// 箱の各軸の半分の長さ
	float fRadius = 0.5f;										// 球・カプセルの半径
	float fHalfHeight = 0.5f;									// カプセルの円柱部分の半分の高さ
	D3DXVECTOR3 offset = VECTOR3_NULL;							// 中心のずれ
	int nModelIdx = -1;											// メッシュ・凸包に使うモデルの番号
	D3DXVECTOR3 scale = INITSCALE;								// メッシュ・凸包の拡大率
	bool isFitModel = false;									// true なら剛体の生成時にモデルの大きさへ合わせる
	std::shared_ptr<const TriangleData> pTriangles;				// 頂点で渡す三角形 ( あればモデルより先に使う )

	/// <summary>
	/// 箱
	/// </summary>
	/// <param name="halfSize">各軸の半分の長さ</param>
	/// <param name="offset">中心のずれ</param>
	static ColliderShape Box(const D3DXVECTOR3& halfSize, const D3DXVECTOR3& offset = VECTOR3_NULL);

	/// <summary>
	/// 箱
	/// </summary>
	/// <param name="size">全体の大きさ</param>
	/// <param name="offset">中心のずれ</param>
	static ColliderShape BoxFromSize(const D3DXVECTOR3& size, const D3DXVECTOR3& offset = VECTOR3_NULL);

	/// <summary>
	/// 球
	/// </summary>
	/// <param name="fRadius">半径</param>
	/// <param name="offset">中心のずれ</param>
	static ColliderShape Sphere(float fRadius, const D3DXVECTOR3& offset = VECTOR3_NULL);

	/// <summary>
	/// カプセル
	/// </summary>
	/// <param name="fRadius">半径</param>
	/// <param name="fHalfHeight">円柱部分の半分の高さ</param>
	/// <param name="offset">中心のずれ</param>
	static ColliderShape Capsule(float fRadius, float fHalfHeight, const D3DXVECTOR3& offset = VECTOR3_NULL);

	/// <summary>
	/// モデルの三角形そのまま ( STATIC / KINEMATIC のみ )
	/// </summary>
	/// <param name="nModelIdx">モデルの番号</param>
	/// <param name="scale">拡大率</param>
	/// <param name="offset">中心のずれ</param>
	static ColliderShape Mesh(int nModelIdx, const D3DXVECTOR3& scale = INITSCALE, const D3DXVECTOR3& offset = VECTOR3_NULL);

	/// <summary>
	/// 頂点で渡す三角形そのまま ( STATIC / KINEMATIC のみ )
	/// </summary>
	/// <param name="vertices">頂点</param>
	/// <param name="indices">インデックス</param>
	/// <param name="scale">拡大率</param>
	/// <param name="offset">中心のずれ</param>
	static ColliderShape Triangles(const std::vector<D3DXVECTOR3>& vertices, const std::vector<UINT>& indices, const D3DXVECTOR3& scale = INITSCALE, const D3DXVECTOR3& offset = VECTOR3_NULL);

	/// <summary>
	/// モデルを包む凸の形 ( DYNAMIC でも使える )
	/// </summary>
	/// <param name="nModelIdx">モデルの番号</param>
	/// <param name="scale">拡大率</param>
	/// <param name="offset">中心のずれ</param>
	static ColliderShape Convex(int nModelIdx, const D3DXVECTOR3& scale = INITSCALE, const D3DXVECTOR3& offset = VECTOR3_NULL);

	/// <summary>
	/// モデルの大きさに合わせる ( 剛体の生成時に同じオブジェクトのモデルから計算する )
	/// </summary>
	/// <param name="type">形</param>
	static ColliderShape FitModel(TYPE type = TYPE_BOX);

	/// <summary>
	/// 頂点の範囲から作る ( 中心原点・下原点どちらでも中心がずれない )
	/// </summary>
	/// <param name="type">形</param>
	/// <param name="vtxMin">頂点の最小値</param>
	/// <param name="vtxMax">頂点の最大値</param>
	/// <param name="scale">拡大率</param>
	static ColliderShape FromBounds(TYPE type, const D3DXVECTOR3& vtxMin, const D3DXVECTOR3& vtxMax, const D3DXVECTOR3& scale = INITSCALE);

	/// <summary>
	/// Jolt の形を作る
	/// </summary>
	/// <returns>失敗したら nullptr</returns>
	JPH::ShapeRefC CreateJoltShape(void) const;
};
