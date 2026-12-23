//=========================================================
//
// 画面全体の演出処理 [ screen_effect_renderer.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/screen_effect_renderer.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include "core/shader.h"

//=========================================================
// コンストラクタ
//=========================================================
CScreenEffectRenderer::CScreenEffectRenderer() :
m_pRenderer(nullptr),
m_pShader(nullptr),
m_pEffectBuffer(nullptr),
m_request(),
m_hasRequest(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CScreenEffectRenderer::~CScreenEffectRenderer()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CScreenEffectRenderer::Init(CRenderer* pRenderer)
{
	if (pRenderer == nullptr) return E_FAIL;
	m_pRenderer = pRenderer;

	ID3D11Device* pDevice = pRenderer->GetDevice();

	// シェーダー
	m_pShader = std::make_unique<CShader>();
	if (FAILED(m_pShader->Init(pDevice, "data/SHADER/screen_effect.hlsl"))) return E_FAIL;

	// 定数バッファ
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(EFFECT_BUFFER);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pEffectBuffer))) return E_FAIL;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CScreenEffectRenderer::Uninit(void)
{
	if (m_pShader)
	{
		m_pShader->Uninit();
		m_pShader.reset();
	}

	m_pEffectBuffer.Reset();
	m_pRenderer = nullptr;
	m_hasRequest = false;
}
//=========================================================
// このフレームだけ掛けてもらう
//=========================================================
void CScreenEffectRenderer::Request(const Param& param)
{
	// 一番強い頼みを残す ( 色と線の強い方で比べる )
	const float fNew = (std::max)(param.fColorRate, param.fLineRate);
	const float fNow = (std::max)(m_request.fColorRate, m_request.fLineRate);
	if (m_hasRequest && fNew <= fNow) return;

	m_request = param;
	m_hasRequest = true;
}
//=========================================================
// 画面を写す時に使うシェーダーを準備する
//=========================================================
CShader* CScreenEffectRenderer::Prepare(void)
{
	// 頼まれていなければ普通に写す
	if (!m_hasRequest || m_pRenderer == nullptr || m_pShader == nullptr) return nullptr;
	m_hasRequest = false;

	// シェーダーへ渡す値を詰める
	EFFECT_BUFFER buffer = {};
	buffer.tintCol = m_request.tintCol;
	buffer.lineCol = m_request.lineCol;
	buffer.center = m_request.center;
	buffer.fColorRate = std::clamp(m_request.fColorRate, 0.0f, 1.0f);
	buffer.fLineRate = (std::max)(m_request.fLineRate, 0.0f);
	buffer.fGray = m_request.fGray;
	buffer.fDark = m_request.fDark;
	buffer.fLineNum = static_cast<float>((std::max)(m_request.nLineNum, 1));
	buffer.fLineSeed = static_cast<float>(m_request.nLineSeed % 100);

	ID3D11DeviceContext* pContext = m_pRenderer->GetDeviceContext();
	pContext->UpdateSubresource(m_pEffectBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	// ピクセルシェーダーの b12 へセット
	ID3D11Buffer* pBuffer = m_pEffectBuffer.Get();
	pContext->PSSetConstantBuffers(EFFECT_SLOT, 1, &pBuffer);

	return m_pShader.get();
}
