//=========================================================
//
// インスタンシング描画処理 [ instancing_renderer.h ]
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
#include <unordered_map>
#include <vector>

//*********************************************************
// 前方宣言
//*********************************************************
class CShader;

//*********************************************************
// インスタンシング描画クラスを定義
//*********************************************************
class CInstancingRenderer final
{
public:

	//*************************
	// 1体ごとのデータ
	//*************************
	struct INSTANCE_DATA
	{
		D3DXMATRIX mtxWorld;	// ワールド行列 ( 転置済み )
		D3DXCOLOR col;			// モデル全体に掛ける色
	};
	static_assert(sizeof(INSTANCE_DATA) == 80, "シェーダーの INSTANCE_DATA と大きさを合わせる");

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);
	void Draw(void);		// ためた分を描く ( 描画番号のリストごとに呼ぶ )
	void BeginFrame(void);	// 1フレームの描画の始まり ( 描いた数を数え直す )

	/// <summary>
	/// 描くモデルをためる
	/// </summary>
	/// <param name="nModelIdx">モデル番号</param>
	/// <param name="mtxWorld">ワールド行列</param>
	/// <param name="col">モデル全体に掛ける色</param>
	void Add(int nModelIdx, const D3DXMATRIX& mtxWorld, const D3DXCOLOR& col);

	int GetNumInstance(void) const { return m_nLastNumInstance; }	// 前のフレームで描いた数
	int GetNumDrawCall(void) const { return m_nLastNumDrawCall; }	// 前のフレームの描画命令の回数

	static CInstancingRenderer* GetInstance(void)
	{
		static CInstancingRenderer Instance;
		return &Instance;
	}

private:

	CInstancingRenderer();
	~CInstancingRenderer();

	// コピー禁止
	CInstancingRenderer(const CInstancingRenderer&) = delete;
	CInstancingRenderer& operator=(const CInstancingRenderer&) = delete;

	//*************************
	// 配列の開始位置
	//*************************
	struct OFFSET_BUFFER
	{
		UINT nOffset;		// 開始位置
		UINT aPadding[3];	// 16バイトに合わせる
	};

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr UINT INIT_INSTANCE = 1024;	// 最初に確保する数
		static constexpr UINT INSTANCE_SLOT = 1;	// 配列のスロット ( t1 )
		static constexpr UINT OFFSET_SLOT = 4;		// 開始位置のスロット ( b4 )
	};

	HRESULT CreateInstanceBuffer(UINT nNumInstance);	// 配列のバッファを作る
	void ClearBatches(void);							// ためたデータを空にする ( 確保した大きさは残す )

	ID3D11Device* m_pDevice;							// デバイス
	std::unique_ptr<CShader> m_pShader;					// インスタンシング用シェーダー
	ComPtr<ID3D11Buffer> m_pInstanceBuffer;				// 1体ごとのデータの配列
	ComPtr<ID3D11ShaderResourceView> m_pInstanceSRV;	// 配列をシェーダーで読むためのビュー
	ComPtr<ID3D11Buffer> m_pOffsetBuffer;				// 開始位置の定数バッファ
	UINT m_nCapacity;									// 配列の大きさ
	std::unordered_map<int, std::vector<INSTANCE_DATA>> m_batches;	// モデル番号ごとにためたデータ
	int m_nNumInstance;									// このフレームで描いた数
	int m_nNumDrawCall;									// このフレームの描画命令の回数
	int m_nLastNumInstance;								// 前のフレームで描いた数
	int m_nLastNumDrawCall;								// 前のフレームの描画命令の回数
};
