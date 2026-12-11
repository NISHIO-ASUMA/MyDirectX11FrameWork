//=========================================================
//
// フェード処理 [ fade.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/fade.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "scene/scene.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace FADEINFO
{
	constexpr UINT WorldSlot = 1;	// ワールド行列の定数バッファのスロット
}

//=========================================================
// コンストラクタ
//=========================================================
CFade::CFade() : m_pVtxBuffer(nullptr),
m_pWorldBuffer(nullptr),
m_col(COLOR_BLACK),
m_fade(FADE_NONE),
m_isDirty(false),
m_pScene(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CFade::~CFade()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CFade::Init(ID3D11Device* pDevice)
{
	// 頂点情報の作成
	VERTEX_3D pVtx[BASEVERTEX];
	SetVertex(pVtx);

	// 頂点バッファの生成
	D3D11_BUFFER_DESC vtxDesc = {};
	vtxDesc.ByteWidth = sizeof(VERTEX_3D) * BASEVERTEX;
	vtxDesc.Usage = D3D11_USAGE_DEFAULT;
	vtxDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA vtxData = {};
	vtxData.pSysMem = pVtx;

	if (FAILED(pDevice->CreateBuffer(&vtxDesc, &vtxData, &m_pVtxBuffer))) return E_FAIL;

	// ワールド行列は単位行列のまま使う
	D3DXMATRIX mtxWorld;
	D3DXMatrixIdentity(&mtxWorld);

	D3D11_BUFFER_DESC worldDesc = {};
	worldDesc.ByteWidth = sizeof(D3DXMATRIX);
	worldDesc.Usage = D3D11_USAGE_IMMUTABLE;
	worldDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	D3D11_SUBRESOURCE_DATA worldData = {};
	worldData.pSysMem = &mtxWorld;

	if (FAILED(pDevice->CreateBuffer(&worldDesc, &worldData, &m_pWorldBuffer))) return E_FAIL;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CFade::Uninit(void)
{
	m_pScene.reset();
	m_pWorldBuffer.Reset();
	m_pVtxBuffer.Reset();
}
//=========================================================
// 更新処理
//=========================================================
void CFade::Update(void)
{
	if (m_fade == FADE_NONE) return;

	if (m_fade == FADE_IN)
	{
		// だんだん透明にする
		m_col.a -= AlphaFade;

		if (m_col.a <= 0.0f)
		{
			m_col.a = 0.0f;
			m_fade = FADE_NONE;
		}
	}
	else if (m_fade == FADE_OUT)
	{
		// だんだん不透明にする
		m_col.a += AlphaFade;

		if (m_col.a >= 1.0f)
		{
			m_col.a = 1.0f;
			m_fade = FADE_IN;

			// 真っ暗になったらシーンを切り替える
			CManager::GetInstance()->SetScene(std::move(m_pScene));
		}
	}

	m_isDirty = true;
}
//=========================================================
// 描画処理
//=========================================================
void CFade::Draw(void)
{
	// 完全に透明なら描画しない
	if (m_col.a <= 0.0f) return;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// 色が変わっていたら頂点を作り直す
	if (m_isDirty)
	{
		VERTEX_3D pVtx[BASEVERTEX];
		SetVertex(pVtx);
		pContext->UpdateSubresource(m_pVtxBuffer.Get(), 0, nullptr, pVtx, 0, 0);
		m_isDirty = false;
	}

	// 頂点シェーダーのb1へセット
	ID3D11Buffer* pWorldBuffer = m_pWorldBuffer.Get();
	pContext->VSSetConstantBuffers(FADEINFO::WorldSlot, 1, &pWorldBuffer);

	// 2D描画用シェーダーをセット
	pRenderer->GetShader2D()->Set(pContext);

	// 白テクスチャをセット
	ID3D11ShaderResourceView* pTexture = pRenderer->GetWhiteTexture();
	pContext->PSSetShaderResources(0, 1, &pTexture);

	// 一番手前に半透明で描画
	pRenderer->SetDepthState(CRenderer::DEPTH_DISABLE);
	pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);

	// 頂点バッファをセット
	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	ID3D11Buffer* pVtxBuffer = m_pVtxBuffer.Get();
	pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &offset);

	// 描画
	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	pContext->Draw(BASEVERTEX, 0);

	// 元に戻す
	pRenderer->SetDepthState(CRenderer::DEPTH_ENABLE);
}
//=========================================================
// フェードの設定
//=========================================================
void CFade::SetFade(std::unique_ptr<CScene> pNewScene)
{
	// フェード中なら受け付けない
	if (m_fade != FADE_NONE) return;

	// 次のシーンを預かってフェードアウト開始
	m_pScene = std::move(pNewScene);
	m_fade = FADE_OUT;
}
//=========================================================
// 頂点情報の作成
//=========================================================
void CFade::SetVertex(VERTEX_3D* pVtx) const
{
	// 画面全体を覆う四角形
	pVtx[0].pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	pVtx[1].pos = D3DXVECTOR3(SCREEN_WIDTH, 0.0f, 0.0f);
	pVtx[2].pos = D3DXVECTOR3(0.0f, SCREEN_HEIGHT, 0.0f);
	pVtx[3].pos = D3DXVECTOR3(SCREEN_WIDTH, SCREEN_HEIGHT, 0.0f);

	pVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
	pVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
	pVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
	pVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);

	for (int nCnt = 0; nCnt < BASEVERTEX; nCnt++)
	{
		pVtx[nCnt].nor = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
		pVtx[nCnt].col = m_col;
	}
}
