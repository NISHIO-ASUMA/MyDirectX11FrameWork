//=========================================================
//
// デバッグ表示処理 [ debugproc.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/debugproc.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cstdarg>
#include "core/manager.h"
#include "core/input.h"

//*********************************************************
// ライブラリリンク
//*********************************************************
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"dwrite.lib")

//=========================================================
// コンストラクタ
//=========================================================
CDebugproc::CDebugproc() : m_pD2DFactory(nullptr),
m_pDWriteFactory(nullptr),
m_pTextFormat(nullptr),
m_pRenderTarget(nullptr),
m_pBrush(nullptr),
m_pSwapChain(nullptr),
m_str(),
m_isUse(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CDebugproc::~CDebugproc()
{
	Uninit();
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CDebugproc::Init(IDXGISwapChain1* pSwapChain)
{
	m_pSwapChain = pSwapChain;

	// Direct2Dファクトリーの生成
	if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, m_pD2DFactory.GetAddressOf()))) return E_FAIL;

	// DirectWriteファクトリーの生成
	if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
		reinterpret_cast<IUnknown**>(m_pDWriteFactory.GetAddressOf())))) return E_FAIL;

	// フォントの生成
	if (FAILED(m_pDWriteFactory->CreateTextFormat(
		L"BIZ UDGothic",
		nullptr,
		DWRITE_FONT_WEIGHT_NORMAL,
		DWRITE_FONT_STYLE_NORMAL,
		DWRITE_FONT_STRETCH_NORMAL,
		FONTSIZE,
		L"ja-jp",
		&m_pTextFormat))) return E_FAIL;

	// バックバッファに描くレンダーターゲットの生成
	if (FAILED(CreateRenderTarget())) return E_FAIL;

	// 最初にある程度確保しておく
	m_str.reserve(MAX_WORD);

	m_isUse = true;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CDebugproc::Uninit(void)
{
	m_str.clear();
	m_pBrush.Reset();
	m_pRenderTarget.Reset();
	m_pTextFormat.Reset();
	m_pDWriteFactory.Reset();
	m_pD2DFactory.Reset();
	m_pSwapChain.Reset();
}
//=========================================================
// 更新処理
//=========================================================
void CDebugproc::Update(void)
{
	// F1で表示切り替え
	if (CManager::GetInstance()->GetInputKeyboard()->GetTrigger(DIK_F1))
	{
		m_isUse = !m_isUse;
	}
}
//=========================================================
// 描画処理
//=========================================================
void CDebugproc::Draw(int PosX, int PosY, const D3DXCOLOR& color)
{
#ifdef _DEBUG
	if (m_isUse && m_pRenderTarget && !m_str.empty())
	{
		// DirectWrite用にワイド文字へ変換
		const int nLen = MultiByteToWideChar(CP_ACP, 0, m_str.c_str(), static_cast<int>(m_str.size()), nullptr, 0);
		std::wstring text(nLen, L'\0');
		MultiByteToWideChar(CP_ACP, 0, m_str.c_str(), static_cast<int>(m_str.size()), &text[0], nLen);

		// 表示範囲
		D2D1_RECT_F rect = D2D1::RectF(static_cast<float>(PosX), static_cast<float>(PosY),
			static_cast<float>(SCREEN_WIDTH), static_cast<float>(SCREEN_HEIGHT));

		m_pBrush->SetColor(D2D1::ColorF(color.r, color.g, color.b, color.a));

		// 描画
		m_pRenderTarget->BeginDraw();
		m_pRenderTarget->DrawText(text.c_str(), static_cast<UINT32>(text.size()), m_pTextFormat.Get(), rect, m_pBrush.Get());
		HRESULT hr = m_pRenderTarget->EndDraw();

		// デバイスロスト時は作り直す
		if (hr == D2DERR_RECREATE_TARGET)
		{
			m_pBrush.Reset();
			m_pRenderTarget.Reset();
			CreateRenderTarget();
		}
	}
#else
	(void)PosX; (void)PosY; (void)color;
#endif // _DEBUG

	// 毎フレーム空にする
	m_str.clear();
}
//=========================================================
// 文字列の追加
//=========================================================
void CDebugproc::Print(const char* fmt, ...)
{
#ifdef _DEBUG
	va_list list;
	va_start(list, fmt);

	// 必要な文字数を調べる
	va_list copy;
	va_copy(copy, list);
	const int nLen = vsnprintf(nullptr, 0, fmt, copy);
	va_end(copy);

	if (nLen > 0)
	{
		// 足りない分だけ広げて後ろに書き込む
		const size_t oldSize = m_str.size();
		m_str.resize(oldSize + nLen + 1);
		vsnprintf(&m_str[oldSize], nLen + 1, fmt, list);
		m_str.resize(oldSize + nLen);
	}

	va_end(list);
#else
	(void)fmt;
#endif // _DEBUG
}
//=========================================================
// レンダーターゲットの生成
//=========================================================
HRESULT CDebugproc::CreateRenderTarget(void)
{
	if (!m_pSwapChain || !m_pD2DFactory) return E_FAIL;

	// バックバッファの取得
	ComPtr<IDXGISurface> pSurface;
	if (FAILED(m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pSurface)))) return E_FAIL;

	// DPIを96に固定してピクセル単位で描く
	D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
		D2D1_RENDER_TARGET_TYPE_DEFAULT,
		D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_PREMULTIPLIED),
		96.0f, 96.0f);

	if (FAILED(m_pD2DFactory->CreateDxgiSurfaceRenderTarget(pSurface.Get(), &props, &m_pRenderTarget))) return E_FAIL;

	// ブラシの生成
	if (FAILED(m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), &m_pBrush))) return E_FAIL;

	return S_OK;
}
