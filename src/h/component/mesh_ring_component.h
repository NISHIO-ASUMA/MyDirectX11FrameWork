//=========================================================
//
// メッシュリングのコンポーネント [ mesh_ring_component.h ]
// Author : Asuma Nishio
//
// NOTE : XZ平面の輪 / 中心が原点 / 上から見える
//        衝撃波などのエフェクトにも使う ( UV の縦は外側が0・内側が1 )
//        SetFollowGround で頂点ごとに地面の高さに合わせられる ( 回転は Y軸だけの想定 )
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/mesh_component.h"

//*********************************************************
// メッシュリングのコンポーネントクラスを定義
//*********************************************************
class CMeshRingComponent : public CMeshComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="ring">輪の形</param>
	/// <param name="desc">メッシュ共通の設定</param>
	CMeshRingComponent(const Mesh::RingParam& ring = Mesh::RingParam(), const Mesh::Desc& desc = Mesh::Desc());
	~CMeshRingComponent() override;

	void SetDiv(int nDivRound, int nDivWidth);					// 分割数の設定
	void SetRadius(float fInnerRadius, float fOuterRadius);		// 内側・外側の半径の設定
	void SetFollowGround(bool isFollow, float fOffset = 2.0f);	// 地面の起伏・波に沿わせるか ( 毎フレーム作り直す )

	void Update(void) override;

	const Mesh::RingParam& GetRing(void) const { return m_ring; }	// 輪の形の取得
	bool IsFollowGround(void) const { return m_isFollowGround; }	// 地面に沿わせているか

protected:

	void BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx) override;

private:

	void FollowGround(std::vector<VERTEX_3D>& vtx) const;	// 頂点を地面の高さに合わせる

	Mesh::RingParam m_ring;		// 輪の形
	float m_fGroundOffset;		// 地面からの高さ
	bool m_isFollowGround;		// 地面に沿わせるか
};
