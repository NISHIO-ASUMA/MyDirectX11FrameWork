//=========================================================
//
// コンピュートシェーダー処理 [ compute_shader.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/compute_shader.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/shader.h"

//=========================================================
// コンストラクタ
//=========================================================
CComputeShader::CComputeShader() : m_pShader(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CComputeShader::~CComputeShader()
{
	Uninit();
}
//=========================================================
// 読み込み処理
//=========================================================
HRESULT CComputeShader::Init(ID3D11Device* pDevice, const char* pFilePath, const char* pEntry)
{
	if (pDevice == nullptr) return E_FAIL;

	// コンパイル
	ComPtr<ID3DBlob> pBlob;
	if (FAILED(CShader::Compile(pFilePath, pEntry, "cs_5_0", &pBlob))) return E_FAIL;

	// 生成
	return pDevice->CreateComputeShader(pBlob->GetBufferPointer(), pBlob->GetBufferSize(), nullptr, &m_pShader);
}
//=========================================================
// 終了処理
//=========================================================
void CComputeShader::Uninit(void)
{
	m_pShader.Reset();
}
//=========================================================
// 計算パイプラインへ設定
//=========================================================
void CComputeShader::Set(ID3D11DeviceContext* pContext)
{
	if (pContext) pContext->CSSetShader(m_pShader.Get(), nullptr, 0);
}
