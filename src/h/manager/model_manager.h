//=========================================================
//
// モデル管理処理 [ model_manager.h ]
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
#include "core/modelxload.h"

//*********************************************************
// モデル管理クラスを定義
//*********************************************************
class CModelManager
{
public:

	//*************************
	// モデルデータ構造体
	//*************************
	struct MODEL_DATA
	{
		std::string FilePath;							// ファイル名
		ComPtr<ID3D11Buffer> pVtxBuffer;				// 頂点バッファ
		ComPtr<ID3D11Buffer> pIdxBuffer;				// インデックスバッファ
		std::vector<CModelXLoad::MATERIAL> Materials;	// マテリアル
		std::vector<CModelXLoad::SUBSET> Subsets;		// マテリアルごとの描画範囲
		std::vector<int> TexIdx;						// マテリアルごとのテクスチャ番号
		D3DXVECTOR3 VtxMin;								// 頂点の最小値
		D3DXVECTOR3 VtxMax;								// 頂点の最大値
		D3DXVECTOR3 Size;								// モデルの大きさ
		std::vector<D3DXVECTOR3> CollisionVertices;		// 当たり判定用の頂点
		std::vector<UINT> CollisionIndices;				// 当たり判定用のインデックス
	};

	CModelManager();
	~CModelManager();

	// コピー禁止
	CModelManager(const CModelManager&) = delete;
	CModelManager& operator=(const CModelManager&) = delete;

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);

	/// <summary>
	/// モデルを登録する
	/// </summary>
	/// <param name="pFileName">ファイル名</param>
	/// <returns>登録番号 </returns>
	int Register(const char* pFileName);

	/// <summary>
	/// 指定番号のモデルを取得する
	/// </summary>
	/// <param name="nIdx">登録番号</param>
	/// <returns>モデルデータ</returns>
	const MODEL_DATA* GetData(int nIdx) const;

	const std::vector<MODEL_DATA>& GetList(void) const { return m_aModelData; }

private:

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr const char* MODEL_FOLDER = "data/MODEL/";	// モデルのフォルダ
	};

	std::string MakeFilePath(const char* pFileName) const;	// フォルダを補ったパスを作る
	HRESULT CreateBuffers(const CModelXLoad::MODEL_DATA& load, MODEL_DATA& data);
	void CreateCollisionData(const CModelXLoad::MODEL_DATA& load, MODEL_DATA& data);	// 当たり判定用のデータを作る

	std::vector<MODEL_DATA> m_aModelData;	// モデルデータの動的配列
	ID3D11Device* m_pDevice;				// デバイス
};
