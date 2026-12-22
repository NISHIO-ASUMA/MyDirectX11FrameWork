//=========================================================
//
// メッシュフィールドのコンポーネント [ mesh_field_component.h ]
// Author : Asuma Nishio
//
// NOTE : XZ平面の格子の地面 / 中心が原点
//        起伏の位置は地面の中心からの XZ で指定する
//        回転は Y軸だけの想定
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
// メッシュフィールドのコンポーネントクラスを定義
//*********************************************************
class CMeshFieldComponent : public CMeshComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="field">地面の形</param>
	/// <param name="desc">メッシュ共通の設定</param>
	CMeshFieldComponent(const Mesh::FieldParam& field = Mesh::FieldParam(), const Mesh::Desc& desc = Mesh::Desc());
	~CMeshFieldComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void SetDiv(int nDivX, int nDivZ);					// 分割数の設定 ( 起伏は消える )
	void SetBlockSize(const D3DXVECTOR2& blockSize);	// 1マスの大きさの設定

	// 起伏 ( 変えたら当たり判定は RebuildCollider で反映 )
	void SetHeight(int nX, int nZ, float fHeight);										// 頂点の高さの設定
	void AddHeight(int nX, int nZ, float fHeight);										// 頂点の高さを足す
	void ClearHeight(void);																// 起伏を消す
	void AddHill(const Mesh::HillParam& hill);											// 丘・くぼみを足す
	void AddNoise(const Mesh::NoiseParam& noise);										// ノイズの起伏を足す
	void Flatten(const D3DXVECTOR2& center, float fRadius, float fHeight);				// 円の中を同じ高さにする
	bool RebuildCollider(void);															// 当たり判定へ反映
	ColliderShape CreateColliderShape(void) override;									// 当たり判定の形 ( 平らなら箱1個・起伏があれば三角形。波は入れない )

	// 波 ( 見た目だけ動かす。当たり判定は元の起伏のまま )
	void AddWave(const D3DXVECTOR3& pos, const Mesh::WaveParam& wave);				// 波を起こす ( 位置はワールド )
	void ClearWave(void);															// 波を消す
	bool IsWave(void) const { return !m_waves.empty(); }								// 波があるか
	int GetNumWave(void) const { return static_cast<int>(m_waves.size()); }			// 波の数

	/// <summary>
	/// その場所の地面の高さ ( ワールド )
	/// </summary>
	/// <param name="pos">調べる位置 ( ワールド )</param>
	/// <param name="outHeight">高さ</param>
	/// <returns>地面の外なら false</returns>
	bool GetHeightAt(const D3DXVECTOR3& pos, float& outHeight) const;

	/// <summary>
	/// その場所の地面の向き ( ワールド )
	/// </summary>
	/// <param name="pos">調べる位置 ( ワールド )</param>
	/// <param name="outNor">上向きの法線</param>
	/// <returns>地面の外なら false</returns>
	bool GetNormalAt(const D3DXVECTOR3& pos, D3DXVECTOR3& outNor) const;

	/// <summary>
	/// その場所の波を入れない地面の高さ ( 当たり判定と同じ高さ )
	/// </summary>
	bool GetBaseHeightAt(const D3DXVECTOR3& pos, float& outHeight) const;

	/// <summary>
	/// 位置の下にある地面を探す ( 重なっていたら一番高い地面 )
	/// </summary>
	/// <param name="pos">調べる位置 ( ワールド )</param>
	/// <returns>無ければ nullptr</returns>
	static CMeshFieldComponent* FindField(const D3DXVECTOR3& pos);

	float GetHeight(int nX, int nZ) const;								// 頂点の高さの取得
	const Mesh::FieldParam& GetField(void) const { return m_field; }	// 地面の形の取得
	D3DXVECTOR2 GetSize(void) const;									// 全体の大きさの取得

protected:

	void BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx) override;
	void SetShaderLit(CRenderer* pRenderer) override;	// 波がある時は波用のシェーダーを使う

private:

	//*************************
	// 位置が入っているマス
	//*************************
	struct Cell
	{
		int nX;			// 横の番号
		int nZ;			// 奥の番号
		float fRateX;	// マスの中の横の割合 ( 0～1 )
		float fRateZ;	// マスの中の奥の割合 ( 0～1 )
	};

	//*************************
	// 起きている波
	//*************************
	struct Wave
	{
		D3DXVECTOR2 center;		// 中心 ( ローカルの XZ )
		Mesh::WaveParam param;	// 設定
		int nTime;				// 起きてからのフレーム数
	};

	//*************************
	// 波の定数バッファ ( field_wave3d.hlsl と合わせる )
	//*************************
	struct WaveData
	{
		D3DXVECTOR2 center;		// 中心
		float fFront;			// 先頭までの距離
		float fRange;			// 波全体の長さ
		float fWaveLength;		// 波1つの長さ
		float fHeight;			// 今の高さ
		float fPadding[2];		// 16バイトに合わせる
	};
	struct WaveBuffer
	{
		int nNumWave;					// 波の数
		float fPadding;					// 16バイトに合わせる
		D3DXVECTOR2 blockSize;			// 1マスの大きさ
		WaveData waves[Mesh::MAX_WAVE];	// 波
	};
	static_assert(sizeof(WaveBuffer) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	bool FindCell(const D3DXVECTOR3& pos, Cell& outCell, D3DXVECTOR3& outLocal) const;	// ワールドの位置からマスを探す
	bool CalcHeightAt(const D3DXVECTOR3& pos, bool isWave, float& outHeight) const;		// その場所の高さ ( 波を入れるか )
	static float CalcWaveTime(const Wave& wave);											// 時間での弱まり方
	float CalcWaveHeight(int nX, int nZ) const;												// 頂点の波の高さ ( 全部の波を足す )
	static float CalcWave(const Wave& wave, float fDist);									// 中心からの距離の波の高さ
	D3DXVECTOR3 GetVertexPos(int nX, int nZ, bool isWave = true) const;					// 頂点の位置 ( ローカル )
	D3DXVECTOR2 GetVertexXZ(int nX, int nZ) const;										// 頂点の XZ ( ローカル )
	D3DXMATRIX GetWorldMtx(void) const;													// ワールド行列
	int GetVtxIdx(int nX, int nZ) const { return nZ * (m_field.nDivX + 1) + nX; }		// 頂点の番号
	bool IsInRange(int nX, int nZ) const { return nX >= 0 && nX <= m_field.nDivX && nZ >= 0 && nZ <= m_field.nDivZ; }	// 頂点が範囲内か
	void ResizeHeight(void);																// 起伏の数を分割数に合わせる

	Mesh::FieldParam m_field;			// 地面の形
	std::vector<float> m_heights;		// 頂点ごとの高さ
	std::vector<Wave> m_waves;			// 起きている波
	ComPtr<ID3D11Buffer> m_pWaveBuffer;	// 波の定数バッファ
};
