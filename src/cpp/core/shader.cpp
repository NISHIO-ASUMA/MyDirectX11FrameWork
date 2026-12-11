//=========================================================
//
// シェーダー処理 [ shader.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/shader.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace SHADERINFO
{
	constexpr const char* VS_TARGET = "vs_5_0";	// 頂点シェーダーのバージョン
	constexpr const char* PS_TARGET = "ps_5_0";	// ピクセルシェーダーのバージョン

	// VERTEX_3D 用の入力レイアウト ( シェーダーの VS_INPUT と同じ並び )
	const D3D11_INPUT_ELEMENT_DESC LAYOUT_3D[] =
	{
		// セマンティクス名, 番号, 形式, スロット, 先頭からの位置, 頂点ごとのデータ, 0
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, static_cast<UINT>(offsetof(VERTEX_3D, pos)), D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0, static_cast<UINT>(offsetof(VERTEX_3D, nor)), D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, static_cast<UINT>(offsetof(VERTEX_3D, col)), D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, static_cast<UINT>(offsetof(VERTEX_3D, tex)), D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};
}

//=========================================================
// コンストラクタ
//=========================================================
CShader::CShader() : m_pVertexShader(nullptr),
m_pPixelShader(nullptr),
m_pInputLayout(nullptr),
m_pVSBlob(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CShader::~CShader()
{
	Uninit();
}
//=========================================================
// シェーダーの読み込み
//=========================================================
HRESULT CShader::Init(ID3D11Device* pDevice, const char* pFilePath, const char* pVSEntry, const char* pPSEntry)
{
	if (pDevice == nullptr || pFilePath == nullptr) return E_FAIL;

	// 頂点シェーダーのコンパイル
	if (FAILED(Compile(pFilePath, pVSEntry, SHADERINFO::VS_TARGET, m_pVSBlob.ReleaseAndGetAddressOf()))) return E_FAIL;

	// 頂点シェーダーの生成
	if (FAILED(pDevice->CreateVertexShader(m_pVSBlob->GetBufferPointer(), m_pVSBlob->GetBufferSize(), nullptr, &m_pVertexShader))) return E_FAIL;

	// 入力レイアウトの生成
	if (FAILED(CreateInputLayout(pDevice))) return E_FAIL;

	// ピクセルシェーダーのコンパイル
	ComPtr<ID3DBlob> pPSBlob;
	if (FAILED(Compile(pFilePath, pPSEntry, SHADERINFO::PS_TARGET, &pPSBlob))) return E_FAIL;

	// ピクセルシェーダーの生成
	if (FAILED(pDevice->CreatePixelShader(pPSBlob->GetBufferPointer(), pPSBlob->GetBufferSize(), nullptr, &m_pPixelShader))) return E_FAIL;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CShader::Uninit(void)
{
	m_pInputLayout.Reset();
	m_pPixelShader.Reset();
	m_pVertexShader.Reset();
	m_pVSBlob.Reset();
}
//=========================================================
// hlslファイルのコンパイル
//=========================================================
HRESULT CShader::Compile(const char* pFilePath, const char* pEntry, const char* pTarget, ID3DBlob** ppBlob)
{
	// D3DCompileFromFile はワイド文字のパスしか受け取らないので変換
	wchar_t wFilePath[MAX_PATH] = {};
	if (MultiByteToWideChar(CP_ACP, 0, pFilePath, -1, wFilePath, MAX_PATH) == 0) return E_FAIL;

	// コンパイルオプション
	UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;

#ifdef _DEBUG
	// デバッグ情報あり・最適化なし
	flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif // _DEBUG

	// コンパイル
	ComPtr<ID3DBlob> pErrorBlob;
	HRESULT hr = D3DCompileFromFile(
		wFilePath,							// ファイルパス
		nullptr,							// マクロ定義
		D3D_COMPILE_STANDARD_FILE_INCLUDE,	// #include を使えるようにする
		pEntry,								// 関数名
		pTarget,							// シェーダーのバージョン
		flags,								// コンパイルオプション
		0,
		ppBlob,								// 成功時のバイナリ
		&pErrorBlob);						// 失敗時のエラー内容

	if (FAILED(hr))
	{
		// エラー内容を作る
		std::string message;

		if (pErrorBlob)
		{
			message = "シェーダーのコンパイルに失敗しました\n";
			message += pFilePath;
			message += "\n\n";
			message.append(static_cast<const char*>(pErrorBlob->GetBufferPointer()), pErrorBlob->GetBufferSize());
		}
		else
		{
			message = "シェーダーファイルが開けません\n";
			message += pFilePath;
		}

		OutputDebugStringA(message.c_str());
		OutputDebugStringA("\n");
		MessageBoxA(nullptr, message.c_str(), "シェーダーエラー", MB_OK | MB_ICONERROR);

		return E_FAIL;
	}

	// 警告だけ出た場合は出力ウィンドウに表示
	if (pErrorBlob)
	{
		OutputDebugStringA(static_cast<const char*>(pErrorBlob->GetBufferPointer()));
	}

	return S_OK;
}
//=========================================================
// 描画パイプラインへ設定
//=========================================================
void CShader::Set(ID3D11DeviceContext* pContext)
{
	if (pContext == nullptr) return;

	pContext->IASetInputLayout(m_pInputLayout.Get());				// 入力レイアウト
	pContext->VSSetShader(m_pVertexShader.Get(), nullptr, 0);		// 頂点シェーダー
	pContext->PSSetShader(m_pPixelShader.Get(), nullptr, 0);		// ピクセルシェーダー
}
//=========================================================
// 入力レイアウトの生成
//=========================================================
HRESULT CShader::CreateInputLayout(ID3D11Device* pDevice)
{
	// 頂点構造体とシェーダーの入力を対応付ける
	HRESULT hr = pDevice->CreateInputLayout(
		SHADERINFO::LAYOUT_3D,				// レイアウト
		_countof(SHADERINFO::LAYOUT_3D),	// 要素数
		m_pVSBlob->GetBufferPointer(),		// 頂点シェーダーのバイナリ
		m_pVSBlob->GetBufferSize(),
		&m_pInputLayout);

	if (FAILED(hr))
	{
		MessageBoxA(nullptr, "入力レイアウトの生成に失敗しました\nVERTEX_3D とシェーダーの VS_INPUT が合っているか確認してください",
			"シェーダーエラー", MB_OK | MB_ICONERROR);
		return E_FAIL;
	}

	return S_OK;
}
