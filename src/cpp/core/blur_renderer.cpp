//=========================================================
//
// 画面のブラー処理 [ blur_renderer.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/blur_renderer.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/shader.h"
#include "utility/profiler.h"

//=========================================================
// コンストラクタ
//=========================================================
CBlurRenderer::CBlurRenderer() :
m_pRenderer(nullptr),
m_aTarget(),
m_pShader(nullptr),
m_pBlurBuffer(nullptr),
m_param(),
m_request(),
m_hasRequest(false),
m_nPrev(0),
m_isActive(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CBlurRenderer::~CBlurRenderer()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CBlurRenderer::Init(CRenderer* pRenderer)
{
	if (pRenderer == nullptr) return E_FAIL;
	m_pRenderer = pRenderer;

	ID3D11Device* pDevice = pRenderer->GetDevice();

	// 交互に使う描画先
	for (auto& target : m_aTarget)
	{
		if (FAILED(pRenderer->CreateScreenTarget(target))) return E_FAIL;
	}

	// シェーダー
	m_pShader = std::make_unique<CShader>();
	if (FAILED(m_pShader->Init(pDevice, "data/SHADER/blur.hlsl"))) return E_FAIL;

	// 定数バッファ
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(BLUR_BUFFER);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pBlurBuffer))) return E_FAIL;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CBlurRenderer::Uninit(void)
{
	if (m_pShader)
	{
		m_pShader->Uninit();
		m_pShader.reset();
	}

	for (auto& target : m_aTarget) target = CRenderer::ScreenTarget();
	m_pBlurBuffer.Reset();
	m_pRenderer = nullptr;
	m_isActive = false;
}
//=========================================================
// 3D を描いた画面にブラーをかける
//=========================================================
ID3D11ShaderResourceView* CBlurRenderer::Apply(ID3D11ShaderResourceView* pScene)
{
	// ずっとかける強さと、このフレームの頼みの強い方
	const Param param = (m_hasRequest && m_request.fAlpha > m_param.fAlpha) ? m_request : m_param;
	m_hasRequest = false;

	// かけない時はそのまま ( 残像も消しておく )
	if (m_pRenderer == nullptr || m_pShader == nullptr || param.fAlpha <= 0.0f)
	{
		m_isActive = false;
		return pScene;
	}

	CProfiler::CScope scope("ブラー");

	ID3D11DeviceContext* pContext = m_pRenderer->GetDeviceContext();

	// かけ始めのフレームは前の画面が無いので、今の画面だけにする
	const float fAlpha = m_isActive ? (std::min)(param.fAlpha, Config::MAX_ALPHA) : 0.0f;
	m_isActive = true;

	// 前の画面と、今回描く先
	const int nNext = (m_nPrev + 1) % Config::NUM_TARGET;
	ID3D11ShaderResourceView* pPrev = m_aTarget[m_nPrev].pSRV.Get();
	ID3D11RenderTargetView* pRTV = m_aTarget[nNext].pRTV.Get();

	// 描画先 ( 深度は使わない )
	pContext->OMSetRenderTargets(1, &pRTV, nullptr);

	// ブラーの値
	BLUR_BUFFER buffer = {};
	buffer.aCenter[0] = param.center.x;
	buffer.aCenter[1] = param.center.y;
	buffer.fScale = (std::max)(param.fScale, 0.01f);
	buffer.fAlpha = fAlpha;
	pContext->UpdateSubresource(m_pBlurBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	ID3D11Buffer* pBlurBuffer = m_pBlurBuffer.Get();
	pContext->PSSetConstantBuffers(Config::BLUR_SLOT, 1, &pBlurBuffer);

	// 前の画面は t1、今の画面は t0 ( DrawFullScreen が設定する )
	pContext->PSSetShaderResources(Config::PREV_SLOT, 1, &pPrev);

	// 上書きで描く
	m_pRenderer->SetBlendState(CRenderer::BLEND_NONE);
	m_pRenderer->DrawFullScreen(pScene, m_pShader.get());
	m_pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);

	// 次に描画先にする時にぶつからないように外す
	ID3D11ShaderResourceView* pNull = nullptr;
	pContext->PSSetShaderResources(Config::PREV_SLOT, 1, &pNull);

	// 今回の結果が次のフレームの「前の画面」
	m_nPrev = nNext;

	return m_aTarget[nNext].pSRV.Get();
}
//=========================================================
// このフレームだけかけてもらう
//=========================================================
void CBlurRenderer::Request(const Param& param)
{
	// 一番強い頼みを残す
	if (!m_hasRequest || param.fAlpha > m_request.fAlpha)
	{
		m_request = param;
		m_hasRequest = true;
	}
}
