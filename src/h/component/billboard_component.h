//=========================================================
//
// ビルボード処理 [ billboard_component.h ]
// Author : Asuma Nishio
//
// NOTE : カメラの方を向く四角いポリゴン ( ライトの影響を受けない )
//        大きさ・色・UV は定数バッファで渡すので、変えても頂点は作り直さない
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/component.h"
#include "core/renderer.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// ビルボードコンポーネントクラスを定義
//*********************************************************
class CBillboardComponent : public CComponent
{
public:

	//*************************
	// 描画の設定
	//*************************
	struct Param
	{
		D3DXVECTOR2 size = D3DXVECTOR2(10.0f, 10.0f);			// 大きさ ( 横・縦 )
		D3DXCOLOR col = COLOR_WHITE;							// 色
		CRenderer::BLEND blend = CRenderer::BLEND_ALPHA;		// 重ね方 ( 半透明・加算・減算 )
		CRenderer::DEPTH depth = CRenderer::DEPTH_NOWRITE;		// 深度 ( 書き込まないと後ろの透けた物を隠さない )
		float fAlphaClip = 0.1f;								// これ以下の透明度は描かない ( DX9 のアルファテスト )
		float fDrawRange = 3000.0f;								// カメラからこれより遠いと描かない ( 0 で制限なし )
		float fRotation = 0.0f;									// 画面の上での回転 ( ラジアン )
		bool isLockY = false;									// true で縦向きのまま横だけカメラを向く ( 木や人など )
		bool isScreenSize = false;								// true で大きさを画面のピクセル数で決める ( 遠くても同じ大きさに見える )
	};

	/// <summary>
	/// 生成処理
	/// </summary>
	/// <param name="size">大きさ</param>
	/// <param name="col">色</param>
	/// <param name="pTexName">テクスチャのファイル名</param>
	/// <param name="isLockY">縦向きのまま横だけカメラを向くか</param>
	CBillboardComponent(const D3DXVECTOR2& size = D3DXVECTOR2(10.0f, 10.0f), const D3DXCOLOR& col = COLOR_WHITE,
		const char* pTexName = nullptr, bool isLockY = false);
	~CBillboardComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void SetTexture(const char* pFileName);										// テクスチャの設定
	void SetTexIdx(int nIdx) { m_nTexIdx = nIdx; }								// テクスチャの設定 ( 番号 )
	void SetUV(const D3DXVECTOR2& uv0, const D3DXVECTOR2& uv1);					// UV の設定 ( 左上・右下 )
	void SetSprite(int nDivX, int nDivY, int nFrame);							// 連番画像の1コマにする ( 横・縦の分割数とコマ番号 )

	void SetSize(const D3DXVECTOR2& size) { m_param.size = size; }				// 大きさの設定
	void SetColor(const D3DXCOLOR& col) { m_param.col = col; }					// 色の設定
	void SetBlend(CRenderer::BLEND blend) { m_param.blend = blend; }			// 重ね方の設定
	void SetDepth(CRenderer::DEPTH depth) { m_param.depth = depth; }			// 深度の設定
	void SetAlphaClip(float fAlphaClip) { m_param.fAlphaClip = fAlphaClip; }	// 描かない透明度の設定
	void SetDrawRange(float fRange) { m_param.fDrawRange = fRange; }			// 描く距離の設定
	void SetRotation(float fRotation) { m_param.fRotation = fRotation; }		// 画面の上での回転の設定
	void SetLockY(bool isLockY) { m_param.isLockY = isLockY; }				// 縦向きのままにするかの設定
	void SetScreenSize(bool isScreenSize) { m_param.isScreenSize = isScreenSize; }	// 大きさを画面のピクセル数で決めるかの設定
	void SetParameter(const Param& param) { m_param = param; }					// まとめて設定

	const D3DXVECTOR2& GetSize(void) const { return m_param.size; }	// 大きさの取得
	const D3DXCOLOR& GetColor(void) const { return m_param.col; }		// 色の取得
	int GetTexIdx(void) const { return m_nTexIdx; }						// テクスチャ番号の取得
	const Param& GetParameter(void) const { return m_param; }			// まとめて取得

private:

	//*************************
	// シェーダーへ渡す値 ( effect3d.hlsl の b5 と合わせる )
	//*************************
	struct EFFECT_BUFFER
	{
		D3DXCOLOR col;		// 色
		float aUV[4];		// xy:左上 zw:大きさ
		float fAlphaClip;	// 描かない透明度
		float aPadding[3];	// 16バイトに合わせる
	};

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr int NUM_VERTEX = 4;		// 頂点の数
		static constexpr UINT WORLD_SLOT = 1;		// ワールド行列のスロット ( b1 )
		static constexpr UINT EFFECT_SLOT = 5;		// エフェクトの値のスロット ( b5 )
	};

	bool CalcMatrix(D3DXMATRIX& outMtx) const;	// カメラを向く行列を作る ( 描かない時は false )

	ComPtr<ID3D11Buffer> m_pVtxBuffer;		// 頂点バッファ ( 大きさ1の四角形 )
	ComPtr<ID3D11Buffer> m_pWorldBuffer;	// ワールド行列の定数バッファ
	ComPtr<ID3D11Buffer> m_pEffectBuffer;	// エフェクトの値の定数バッファ
	CTransformComponent* m_pTransform;		// 持ち主の空間情報
	Param m_param;							// 描画の設定
	D3DXVECTOR2 m_uv0;						// UV の左上
	D3DXVECTOR2 m_uv1;						// UV の右下
	std::string m_texName;					// テクスチャのファイル名
	int m_nTexIdx;							// テクスチャ番号
};
