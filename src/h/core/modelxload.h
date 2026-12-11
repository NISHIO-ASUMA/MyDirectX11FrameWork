//=========================================================
//
// Xファイル読み込み処理 [ ModelXLoad.h ]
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
#include <string>
#include <vector>

//*********************************************************
// Xファイル読み込みクラスを定義
//*********************************************************
class CModelXLoad final
{
public:

	//*************************
	// マテリアル(Xファイルにあるマテリアル情報))
	//*************************
	struct MATERIAL
	{
		D3DXCOLOR Diffuse;		// 拡散色
		D3DXCOLOR Specular;		// 鏡面反射色
		D3DXCOLOR Emissive;		// 自己発光色
		float fPower;			// 鏡面反射の強さ
		std::string TexName;	// テクスチャ名
	};

	//*************************
	// マテリアルごとの描画範囲
	//*************************
	struct SUBSET
	{
		UINT nMaterialIdx;	// 使うマテリアル番号
		UINT nIndexStart;	// インデックスの開始位置
		UINT nIndexCount;	// インデックス数
	};

	//*************************
	// 読み込んだモデルデータ
	//*************************
	struct MODEL_DATA
	{
		std::vector<VERTEX_3D> Vertices;	// 頂点
		std::vector<UINT> Indices;			// インデックス
		std::vector<MATERIAL> Materials;	// マテリアル
		std::vector<SUBSET> Subsets;		// 描画範囲
		D3DXVECTOR3 VtxMin;					// 頂点の最小値
		D3DXVECTOR3 VtxMax;					// 頂点の最大値
		D3DXVECTOR3 Size;					// モデルの大きさ
	};

	/// <summary>
	/// Xファイルを読み込む
	/// </summary>
	/// <param name="pFilePath">ファイルパス</param>
	/// <param name="outData">読み込み結果</param>
	/// <returns>成功ならS_OK</returns>
	static HRESULT Load(const char* pFilePath, MODEL_DATA& outData);

private:

	CModelXLoad() = delete;
};