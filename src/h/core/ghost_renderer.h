//=========================================================
//
// 光るモデルの描画処理 [ ghost_renderer.h ]
// Author : Asuma Nishio
//
// NOTE : キャラクターが光る演出・残像用。モデルを1色 + 輪郭を明るく ( リムライト ) して加算で描く
//        面を法線の向きに少し膨らませて描くので、元のモデルに重ねてもちらつかない
//        インスタンシングと同じく、ためた分を同じモデルごとにまとめて描く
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
class CGameObject;

//*********************************************************
// 光るモデルの描画クラスを定義
//*********************************************************
class CGhostRenderer final
{
public:

	//*************************
	// 光り方
	//*************************
	struct Style
	{
		D3DXCOLOR col = D3DXCOLOR(1.0f, 0.35f, 0.7f, 1.0f);	// 色 ( 透明度は強さ )
		float fInflate = 0.5f;									// 法線の向きに膨らませる量
		float fRimPower = 2.0f;									// 輪郭の光の細さ ( 大きいほど輪郭だけ光る )
		float fBase = 0.25f;									// 真ん中の明るさ ( 0 で輪郭だけ、1 で全部同じ )
	};

	//*************************
	// 1体ごとのデータ ( ghost3d.hlsl と合わせる )
	//*************************
	struct GHOST_DATA
	{
		D3DXMATRIX mtxWorld;	// ワールド行列 ( 転置済み )
		D3DXCOLOR col;			// 色
		float aParam[4];		// x:膨らませる量 y:輪郭の光の細さ z:真ん中の明るさ w:使わない
	};
	static_assert(sizeof(GHOST_DATA) == 96, "シェーダーの GHOST_DATA と大きさを合わせる");

	//*************************
	// モデル1つの姿 ( 残像で写し取る時に使う )
	//*************************
	struct MODEL_POSE
	{
		int nModelIdx;			// モデル番号
		D3DXMATRIX mtxWorld;	// ワールド行列
	};

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);
	void Draw(void);	// ためた分を描く ( 3D を描いた後に1回 )

	/// <summary>
	/// 描くモデルをためる
	/// </summary>
	/// <param name="nModelIdx">モデル番号</param>
	/// <param name="mtxWorld">ワールド行列</param>
	/// <param name="style">光り方</param>
	void Add(int nModelIdx, const D3DXMATRIX& mtxWorld, const Style& style);

	/// <summary>
	/// オブジェクトの今の姿をためる ( モーションがあればパーツ全部、無ければ自分のモデル )
	/// </summary>
	/// <param name="pObject">オブジェクト</param>
	/// <param name="style">光り方</param>
	void AddObject(CGameObject* pObject, const Style& style);

	/// <summary>
	/// オブジェクトの今の姿を集める ( モーションがあればパーツ全部、無ければ自分のモデル )
	/// </summary>
	/// <param name="pObject">オブジェクト</param>
	/// <param name="outPose">集めた姿 ( 後ろに足す )</param>
	static void CollectPose(CGameObject* pObject, std::vector<MODEL_POSE>& outPose);

	int GetNumGhost(void) const { return m_nLastNumGhost; }	// 前のフレームで描いた数

	static CGhostRenderer* GetInstance(void)
	{
		static CGhostRenderer Instance;
		return &Instance;
	}

private:

	CGhostRenderer();
	~CGhostRenderer();

	// コピー禁止
	CGhostRenderer(const CGhostRenderer&) = delete;
	CGhostRenderer& operator=(const CGhostRenderer&) = delete;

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
		static constexpr UINT INIT_GHOST = 256;		// 最初に確保する数
		static constexpr UINT INSTANCE_SLOT = 1;	// 配列のスロット ( t1 )
		static constexpr UINT OFFSET_SLOT = 4;		// 開始位置のスロット ( b4 )
	};

	HRESULT CreateGhostBuffer(UINT nNumGhost);	// 配列のバッファを作る
	void ClearBatches(void);					// ためたデータを空にする ( 確保した大きさは残す )

	ID3D11Device* m_pDevice;							// デバイス
	std::unique_ptr<CShader> m_pShader;					// 光るモデルのシェーダー
	ComPtr<ID3D11Buffer> m_pGhostBuffer;				// 1体ごとのデータの配列
	ComPtr<ID3D11ShaderResourceView> m_pGhostSRV;		// 配列をシェーダーで読むためのビュー
	ComPtr<ID3D11Buffer> m_pOffsetBuffer;				// 開始位置の定数バッファ
	UINT m_nCapacity;									// 配列の大きさ
	std::unordered_map<int, std::vector<GHOST_DATA>> m_batches;	// モデル番号ごとにためたデータ
	int m_nLastNumGhost;								// 前のフレームで描いた数
};
