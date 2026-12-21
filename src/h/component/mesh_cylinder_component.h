//=========================================================
//
// メッシュシリンダーのコンポーネント [ mesh_cylinder_component.h ]
// Author : Asuma Nishio
//
// NOTE : Y軸の筒 / 下の中心が原点 / ふたは無し
//        背景の壁にする時は FACE_INSIDE にする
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
// メッシュシリンダーのコンポーネントクラスを定義
//*********************************************************
class CMeshCylinderComponent : public CMeshComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="cylinder">筒の形</param>
	/// <param name="desc">メッシュ共通の設定</param>
	CMeshCylinderComponent(const Mesh::CylinderParam& cylinder = Mesh::CylinderParam(), const Mesh::Desc& desc = Mesh::Desc());
	~CMeshCylinderComponent() override;

	void SetDiv(int nDivRound, int nDivHeight);	// 分割数の設定
	void SetRadius(float fRadius);				// 半径の設定
	void SetHeight(float fHeight);				// 高さの設定

	const Mesh::CylinderParam& GetCylinder(void) const { return m_cylinder; }	// 筒の形の取得

protected:

	void BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx) override;

private:

	Mesh::CylinderParam m_cylinder;	// 筒の形
};
