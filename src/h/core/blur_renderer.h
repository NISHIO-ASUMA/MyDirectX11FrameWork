//=========================================================
//
// 画面のブラー処理 [ blur_renderer.h ]
// Author : Asuma Nishio
//
// NOTE : フィードバックエフェクト。前のフレームの画面を少し拡大して半透明で重ね、残像を作る
//        3D を描いた画面にだけかける ( UI はかからない )
//        描画先は2枚を交互に使う ( 片方が前のフレームの画面、もう片方に今の結果を描く )
//        強さは SetParam ( ずっと ) と Request ( そのフレームだけ。CBlurComponent が使う ) の強い方を使う
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <array>
#include "core/renderer.h"

//*********************************************************
// 画面のブラークラスを定義
//*********************************************************
class CBlurRenderer final
{
public:

	//*************************
	// ブラーの強さ
	//*************************
	struct Param
	{
		float fAlpha = 0.0f;									// 前の画面を残す強さ ( 0～1。0 でかけない )
		float fScale = 1.0f;									// 前の画面の拡大率 ( 1 で残像だけ、大きいほど外へ流れる )
		D3DXVECTOR2 center = D3DXVECTOR2(0.5f, 0.5f);			// 流れの中心 ( 画面の左上 0,0 / 右下 1,1 )
	};

	HRESULT Init(CRenderer* pRenderer);
	void Uninit(void);

	/// <summary>
	/// 3D を描いた画面にブラーをかける
	/// </summary>
	/// <param name="pScene">3D を描いた画面</param>
	/// <returns>バックバッファへ写す画面 ( かけない時は pScene のまま )</returns>
	ID3D11ShaderResourceView* Apply(ID3D11ShaderResourceView* pScene);

	void SetParam(const Param& param) { m_param = param; }	// 強さの設定 ( 変えるまでずっと )
	void Request(const Param& param);						// このフレームだけかけてもらう ( 一番強い頼みが使われる )
	const Param& GetParam(void) const { return m_param; }	// 強さの取得
	void Reset(void) { m_isActive = false; }				// 残っている残像を消す ( 次にかける時は今の画面から始める )
	bool IsActive(void) const { return m_isActive; }		// 前のフレームでかけたか

	static CBlurRenderer* GetInstance(void)
	{
		static CBlurRenderer Instance;
		return &Instance;
	}

private:

	CBlurRenderer();
	~CBlurRenderer();

	// コピー禁止
	CBlurRenderer(const CBlurRenderer&) = delete;
	CBlurRenderer& operator=(const CBlurRenderer&) = delete;

	//*************************
	// シェーダーへ渡す値 ( blur.hlsl の b7 と合わせる )
	//*************************
	struct BLUR_BUFFER
	{
		float aCenter[2];	// 流れの中心
		float fScale;		// 前の画面の拡大率
		float fAlpha;		// 前の画面を残す強さ
	};

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr int NUM_TARGET = 2;		// 交互に使う描画先の数
		static constexpr UINT BLUR_SLOT = 7;		// ブラーの値のスロット ( b7 )
		static constexpr UINT PREV_SLOT = 1;		// 前の画面のスロット ( t1 )
		static constexpr float MAX_ALPHA = 0.98f;	// これより強いと残像が消えなくなる
	};

	CRenderer* m_pRenderer;												// レンダラー
	std::array<CRenderer::ScreenTarget, Config::NUM_TARGET> m_aTarget;	// 交互に使う描画先
	std::unique_ptr<CShader> m_pShader;									// ブラーのシェーダー
	ComPtr<ID3D11Buffer> m_pBlurBuffer;									// ブラーの値の定数バッファ
	Param m_param;														// ずっとかける強さ
	Param m_request;													// このフレームに頼まれた強さ
	bool m_hasRequest;													// このフレームに頼まれたか
	int m_nPrev;														// 前の画面の番号
	bool m_isActive;													// 前のフレームでかけたか
};
