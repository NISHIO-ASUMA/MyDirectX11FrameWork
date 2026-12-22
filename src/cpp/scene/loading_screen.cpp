//=========================================================
//
// ロード画面処理 [ loading_screen.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/loading_screen.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include <random>
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "core/texture.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace LOADINGINFO
{
	constexpr UINT LoadingSlot = 10;	// シェーダーへ渡す値のスロット ( b10 )
	constexpr UINT TextSlot = 1;		// 文字のテクスチャのスロット ( t1 )
	constexpr int TipsFadeFrame = 15;	// tips を切り替える時に消える・出る時間
	constexpr float FrameTime = 1.0f / 60.0f;	// 1フレームの秒数

	constexpr const char* ShaderFile = "data/SHADER/loading.hlsl";	// ロード画面のシェーダー
	constexpr const char* TextTex = "Loading/loading_text.png";		// NOW LOADING の文字

	// tips の画像 ( 増やす時はここに足すだけ。大きさは横2:縦1 )
	constexpr const char* TipsTex[] =
	{
		"Loading/tips_00.png",	// 操作説明
		"Loading/tips_01.png",	// ロックオンと回避
	};
}

//=========================================================
// コンストラクタ
//=========================================================
CLoadingScreen::CLoadingScreen() : m_pShader(nullptr),
m_pLoadingBuffer(nullptr),
m_tipsTexIdx(),
m_nTextTexIdx(-1),
m_desc(),
m_nTime(0),
m_nOutTime(0),
m_nTipsTime(0),
m_nTipsIdx(0),
m_fProgress(0.0f),
m_isTips(true),
m_isWait(true)
{

}
//=========================================================
// デストラクタ
//=========================================================
CLoadingScreen::~CLoadingScreen()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CLoadingScreen::Init(ID3D11Device* pDevice)
{
	// シェーダーの読み込み
	m_pShader = std::make_unique<CShader>();
	if (FAILED(m_pShader->Init(pDevice, LOADINGINFO::ShaderFile))) return E_FAIL;

	// シェーダーへ渡す値のバッファの生成
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(LoadingBuffer);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pLoadingBuffer))) return E_FAIL;

	// 画像の読み込み
	CTexture* pTexture = CManager::GetInstance()->GetTexture();
	m_nTextTexIdx = pTexture->Register(LOADINGINFO::TextTex);
	for (const char* pFileName : LOADINGINFO::TipsTex)
	{
		m_tipsTexIdx.push_back(pTexture->Register(pFileName));
	}

	// 最初に出す tips はランダムに決める
	std::random_device random;
	m_nTipsIdx = static_cast<int>(random() % m_tipsTexIdx.size());

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CLoadingScreen::Uninit(void)
{
	m_tipsTexIdx.clear();
	m_pLoadingBuffer.Reset();

	if (m_pShader)
	{
		m_pShader->Uninit();
		m_pShader.reset();
	}
}
//=========================================================
// 最初から表示を始める
//=========================================================
void CLoadingScreen::Start(bool isWait, bool isTips)
{
	m_isWait = isWait;
	m_isTips = isTips;
	m_nTime = 0;
	m_nOutTime = 0;
	m_nTipsTime = 0;
	m_fProgress = 0.0f;

	// 前と同じ tips にならないように次の画像にする
	if (!m_tipsTexIdx.empty()) m_nTipsIdx = (m_nTipsIdx + 1) % static_cast<int>(m_tipsTexIdx.size());
}
//=========================================================
// 全部消えて、次へ進んでいいか
//=========================================================
bool CLoadingScreen::IsEnd(void) const
{
	return m_nOutTime > m_desc.nOutFrame;
}
//=========================================================
// 更新処理
//=========================================================
void CLoadingScreen::Update(float fLoadRate)
{
	m_nTime++;

	// バーを本当の進み具合へ伸ばす ( 1フレームに伸びる長さを決めて、飛ばないようにする )
	const float fMaxMove = 1.0f / (std::max)(m_desc.nBarFrame, 1);
	m_fProgress = (std::min)(m_fProgress + fMaxMove, std::clamp(fLoadRate, 0.0f, 1.0f));

	// バーが端まで行って、表示する時間も過ぎたら消え始める
	const int nWaitFrame = m_desc.nInFrame + (m_isWait ? m_desc.nShowFrame : 0);
	if (m_fProgress >= 1.0f && m_nTime >= nWaitFrame) m_nOutTime++;

	// 時間が来たら次の tips にする
	m_nTipsTime++;
	if (m_nTipsTime >= m_desc.nTipsFrame && m_tipsTexIdx.size() > 1)
	{
		m_nTipsTime = 0;
		m_nTipsIdx = (m_nTipsIdx + 1) % static_cast<int>(m_tipsTexIdx.size());
	}
}
//=========================================================
// 描画処理
//=========================================================
void CLoadingScreen::Draw(const D3DXCOLOR& lineCol, const D3DXCOLOR& backCol)
{
	if (m_pShader == nullptr) return;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	CTexture* pTexture = CManager::GetInstance()->GetTexture();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// シェーダーへ渡す値を詰める
	LoadingBuffer buffer = {};
	buffer.lineCol = lineCol;
	buffer.backCol = backCol;
	buffer.fScreenAlpha = GetScreenAlpha();
	buffer.fTipsAlpha = GetTipsAlpha();
	buffer.fProgress = m_fProgress;
	buffer.fTime = m_nTime * LOADINGINFO::FrameTime;
	buffer.fTipsShow = m_isTips ? 1.0f : 0.0f;
	pContext->UpdateSubresource(m_pLoadingBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	// ピクセルシェーダーの b10 へセット
	ID3D11Buffer* pBuffer = m_pLoadingBuffer.Get();
	pContext->PSSetConstantBuffers(LOADINGINFO::LoadingSlot, 1, &pBuffer);

	// 文字のテクスチャを t1 へセット
	ID3D11ShaderResourceView* pText = pTexture->GetAddress(m_nTextTexIdx);
	pContext->PSSetShaderResources(LOADINGINFO::TextSlot, 1, &pText);

	// tips の画像 ( 読めていなくても後ろのシーンが見えないように、代わりに白で描く )
	ID3D11ShaderResourceView* pTips = m_tipsTexIdx.empty() ? nullptr : pTexture->GetAddress(m_tipsTexIdx[m_nTipsIdx]);
	if (pTips == nullptr) pTips = pRenderer->GetWhiteTexture();

	// 画面全体を上書きで描く
	pRenderer->SetBlendState(CRenderer::BLEND_NONE);
	pRenderer->DrawFullScreen(pTips, m_pShader.get());
	pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);

	// 他の描画に残らないように外す
	ID3D11ShaderResourceView* pNull = nullptr;
	pContext->PSSetShaderResources(LOADINGINFO::TextSlot, 1, &pNull);
}
//=========================================================
// 部品全体の濃さを計算
//=========================================================
float CLoadingScreen::GetScreenAlpha(void) const
{
	// 出てくる時は 0→1、消える時は 1→0。小さい方を使えば両方をまとめて計算できる
	const float fIn = static_cast<float>(m_nTime) / (std::max)(m_desc.nInFrame, 1);
	const float fOut = static_cast<float>(m_desc.nOutFrame - m_nOutTime) / (std::max)(m_desc.nOutFrame, 1);

	return std::clamp((std::min)(fIn, fOut), 0.0f, 1.0f);
}
//=========================================================
// tips の画像の濃さを計算
//=========================================================
float CLoadingScreen::GetTipsAlpha(void) const
{
	// 切り替わった直後はだんだん出て、次に切り替わる前はだんだん消える
	const float fIn = static_cast<float>(m_nTipsTime) / LOADINGINFO::TipsFadeFrame;
	const float fOut = static_cast<float>(m_desc.nTipsFrame - m_nTipsTime) / LOADINGINFO::TipsFadeFrame;

	return std::clamp((std::min)(fIn, fOut), 0.0f, 1.0f);
}
