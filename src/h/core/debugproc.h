//=========================================================
//
// デバッグ表示処理 [ debugproc.h ]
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
#include <d2d1.h>
#include <dwrite.h>

//*********************************************************
// デバッグ表示クラスを定義
//*********************************************************
class CDebugproc final
{
public:

	HRESULT Init(IDXGISwapChain1* pSwapChain);
	void Uninit(void);
	void Update(void);
	void Draw(int PosX, int PosY, const D3DXCOLOR& color = COLOR_WHITE);

	/// <summary>
	/// 文字列をバッファに追加する
	/// </summary>
	/// <param name="fmt">書式</param>
	void Print(const char* fmt, ...);

	void Clear(void) { m_str.clear(); }

	static CDebugproc* GetInstance(void)
	{
		static CDebugproc Instance;
		return &Instance;
	}

private:

	CDebugproc();
	~CDebugproc();

	// コピー禁止
	CDebugproc(const CDebugproc&) = delete;
	CDebugproc& operator=(const CDebugproc&) = delete;

	HRESULT CreateRenderTarget(void);

private:

	static constexpr float FONTSIZE = 16.0f;	// フォントサイズ

	ComPtr<ID2D1Factory> m_pD2DFactory;				// Direct2Dファクトリー
	ComPtr<IDWriteFactory> m_pDWriteFactory;		// DirectWriteファクトリー
	ComPtr<IDWriteTextFormat> m_pTextFormat;		// フォントの設定
	ComPtr<ID2D1RenderTarget> m_pRenderTarget;		// バックバッファに描くレンダーターゲット
	ComPtr<ID2D1SolidColorBrush> m_pBrush;			// 文字の色
	ComPtr<IDXGISwapChain1> m_pSwapChain;			// スワップチェーン
	std::string m_str;								// 表示する文字列
	bool m_isUse;									// 表示するか
};
