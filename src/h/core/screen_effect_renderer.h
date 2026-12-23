//=========================================================
//
// 画面全体の演出処理 [ screen_effect_renderer.h ]
// Author : Asuma Nishio
//
// NOTE : 3D を描いた画面の色を変えたり、スピードラインを出したりする ( UI には掛からない )
//        普段は何もしない。Request されたフレームだけ演出を掛ける
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/renderer.h"

//*********************************************************
// 画面全体の演出クラスを定義
//*********************************************************
class CScreenEffectRenderer final
{
public:

	//*************************
	// 演出の値
	//*************************
	struct Param
	{
		float fColorRate = 0.0f;									// 色を変える強さ ( 0～1 )
		D3DXCOLOR tintCol = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);		// 寄せる色 ( 画面の色に掛ける。白なら色は付かない )
		float fGray = 0.8f;										// 色を薄くする割合 ( 0～1 )
		float fDark = 0.15f;											// 暗くする割合 ( 0～1 )

		float fLineRate = 0.0f;										// スピードラインの強さ ( 0～1 )
		D3DXCOLOR lineCol = D3DXCOLOR(1.0f, 0.7f, 0.9f, 1.0f);		// スピードラインの色
		int nLineNum = 110;											// 1周を分ける数 ( 大きいほど細い線がたくさん出る )
		int nLineSeed = 0;											// 線の並び ( 変えると線がちらつく )
		D3DXVECTOR2 center = D3DXVECTOR2(0.5f, 0.5f);				// スピードラインの中心 ( 画面の左上 0,0 / 右下 1,1 )
	};

	HRESULT Init(CRenderer* pRenderer);
	void Uninit(void);

	void Request(const Param& param);	// このフレームだけ掛けてもらう ( 一番強い頼みが使われる )

	/// <summary>
	/// 画面を写す時に使うシェーダーを準備する
	/// </summary>
	/// <returns>演出のシェーダー ( 頼まれていなければ nullptr = 普通に写す )</returns>
	CShader* Prepare(void);

	static CScreenEffectRenderer* GetInstance(void)
	{
		static CScreenEffectRenderer Instance;
		return &Instance;
	}

private:

	CScreenEffectRenderer();
	~CScreenEffectRenderer();

	// コピー禁止
	CScreenEffectRenderer(const CScreenEffectRenderer&) = delete;
	CScreenEffectRenderer& operator=(const CScreenEffectRenderer&) = delete;

	//*************************
	// シェーダーへ渡す値 ( screen_effect.hlsl の b12 と同じ並びにする )
	//*************************
	struct EFFECT_BUFFER
	{
		D3DXCOLOR tintCol;		// 寄せる色
		D3DXCOLOR lineCol;		// スピードラインの色
		D3DXVECTOR2 center;		// スピードラインの中心
		float fColorRate;		// 色を変える強さ
		float fLineRate;		// スピードラインの強さ
		float fGray;			// 色を薄くする割合
		float fDark;			// 暗くする割合
		float fLineNum;			// 1周を分ける数
		float fLineSeed;		// 線の並び
	};
	static_assert(sizeof(EFFECT_BUFFER) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	static constexpr UINT EFFECT_SLOT = 12;	// 演出の値のスロット ( b12 )

	CRenderer* m_pRenderer;					// レンダラー
	std::unique_ptr<CShader> m_pShader;		// 演出のシェーダー
	ComPtr<ID3D11Buffer> m_pEffectBuffer;	// 演出の値の定数バッファ
	Param m_request;						// このフレームに頼まれた値
	bool m_hasRequest;						// このフレームに頼まれたか
};
