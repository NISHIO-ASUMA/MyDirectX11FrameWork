//=========================================================
//
// テクスチャ管理処理 [ texture.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/texture.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <wincodec.h>

//*********************************************************
// ライブラリのリンク宣言
//*********************************************************
#pragma comment(lib, "windowscodecs.lib")

//=========================================================
// コンストラクタ
//=========================================================
CTexture::CTexture() : m_pTextures{},
m_pWICFactory(nullptr),
m_pDevice(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CTexture::~CTexture()
{
	Uninit();
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CTexture::Init(ID3D11Device* pDevice)
{
	if (pDevice == nullptr) return E_FAIL;

	m_pDevice = pDevice;

	// 画像読み込み用のファクトリーを生成
	HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_pWICFactory));
	if (FAILED(hr))
	{
		MessageBox(nullptr, TEXT("WICの初期化に失敗しました\nCoInitializeEx が呼ばれているか確認してください"), TEXT("エラー"), MB_OK | MB_ICONERROR);
		return E_FAIL;
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CTexture::Uninit(void)
{
	// 全テクスチャの破棄
	m_pTextures.clear();

	m_pWICFactory.Reset();
	m_pDevice = nullptr;
}
//=========================================================
// テクスチャ番号を登録する
//=========================================================
int CTexture::Register(const char* pFileName)
{
	// もしファイル名がないなら
	if (pFileName == nullptr || pFileName[0] == '\0') return -1;

	// フォルダを補ったパスにする
	const std::string filePath = MakeFilePath(pFileName);

	// すでにあるかチェック
	for (int nCnt = 0; nCnt < static_cast<int>(m_pTextures.size()); nCnt++)
	{
		// 登録されているならインデックスを返す
		if (m_pTextures[nCnt].TexName == filePath) return nCnt;
	}

	// 登録用の空の構造体変数
	TEXDATA data = {};

	// 読み込みに失敗したら
	if (FAILED(LoadFromFile(filePath.c_str(), &data.TexData))) return -1;

	// テクスチャ名を設定
	data.TexName = filePath;

	// 配列に追加
	m_pTextures.push_back(std::move(data));

	// インデックス番号を返す
	return static_cast<int>(m_pTextures.size()) - 1;
}
//=========================================================
// テクスチャ番号取得
//=========================================================
ID3D11ShaderResourceView* CTexture::GetAddress(int nIdx) const
{
	// 例外処理
	if (nIdx < 0 || nIdx >= static_cast<int>(m_pTextures.size())) return nullptr;

	return m_pTextures[nIdx].TexData.Get();
}
//=========================================================
// フォルダを補ったパスを作る
//=========================================================
std::string CTexture::MakeFilePath(const char* pFileName) const
{
	const std::string fileName = pFileName;

	// data/ から始まっていればそのまま使う
	if (fileName.rfind("data/", 0) == 0 || fileName.rfind("data\\", 0) == 0)
	{
		return fileName;
	}

	// それ以外は data/TEXTURE/ を付ける
	return std::string(Config::TEXTURE_FOLDER) + fileName;
}
//=========================================================
// 画像ファイルからテクスチャを生成
//=========================================================
HRESULT CTexture::LoadFromFile(const char* pFileName, ID3D11ShaderResourceView** ppTexture)
{
	if (!m_pWICFactory || m_pDevice == nullptr) return E_FAIL;

	// WIC はワイド文字のパスしか受け取らないので変換
	wchar_t wFileName[MAX_PATH] = {};
	if (MultiByteToWideChar(CP_ACP, 0, pFileName, -1, wFileName, MAX_PATH) == 0) return E_FAIL;

	// ファイルを開く
	ComPtr<IWICBitmapDecoder> pDecoder;
	HRESULT hr = m_pWICFactory->CreateDecoderFromFilename(wFileName, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &pDecoder);
	if (FAILED(hr))
	{
		std::string message = "テクスチャが開けません\n";
		message += pFileName;
		MessageBoxA(nullptr, message.c_str(), "テクスチャエラー", MB_OK | MB_ICONERROR);
		return E_FAIL;
	}

	// 1枚目の画像を取得
	ComPtr<IWICBitmapFrameDecode> pFrame;
	if (FAILED(pDecoder->GetFrame(0, &pFrame))) return E_FAIL;

	// RGBA各8bitの形式に変換する
	ComPtr<IWICFormatConverter> pConverter;
	if (FAILED(m_pWICFactory->CreateFormatConverter(&pConverter))) return E_FAIL;
	if (FAILED(pConverter->Initialize(pFrame.Get(), GUID_WICPixelFormat32bppRGBA,
		WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) return E_FAIL;

	// 画像サイズの取得
	UINT nWidth = 0;
	UINT nHeight = 0;
	if (FAILED(pConverter->GetSize(&nWidth, &nHeight))) return E_FAIL;

	// ピクセルデータを取り出す
	const UINT nStride = nWidth * 4;
	std::vector<BYTE> pixels(static_cast<size_t>(nStride) * nHeight);
	if (FAILED(pConverter->CopyPixels(nullptr, nStride, static_cast<UINT>(pixels.size()), pixels.data()))) return E_FAIL;

	// テクスチャの設定 ( ミップマップ付き )
	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = nWidth;
	desc.Height = nHeight;
	desc.MipLevels = 0;													// 0 = 1x1 まで全段作る
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;	// ミップマップ自動生成に必要
	desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

	// テクスチャの生成
	ComPtr<ID3D11Texture2D> pTexture;
	if (FAILED(m_pDevice->CreateTexture2D(&desc, nullptr, &pTexture))) return E_FAIL;

	// 元の画像を一番大きい段に書き込む
	ComPtr<ID3D11DeviceContext> pContext;
	m_pDevice->GetImmediateContext(&pContext);
	pContext->UpdateSubresource(pTexture.Get(), 0, nullptr, pixels.data(), nStride, 0);

	// シェーダーから読むためのビューを生成
	if (FAILED(m_pDevice->CreateShaderResourceView(pTexture.Get(), nullptr, ppTexture))) return E_FAIL;

	// 小さい段を自動で作る ( 縮小して描いた時にギザギザしなくなる )
	pContext->GenerateMips(*ppTexture);

	return S_OK;
}
