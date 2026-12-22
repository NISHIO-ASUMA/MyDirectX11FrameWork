//=========================================================
//
// 2Dポリゴンに関するコンポーネント [ polygon_2d_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/polygon_2d_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "core/texture.h"
#include "object/game_object.h"
#include "component/transform_component.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace POLYGON2DINFO
{
	constexpr UINT WorldSlot = 1;	// ワールド行列の定数バッファのスロット
}

//=========================================================
// コンストラクタ
//=========================================================
CPolygon2DComponent::CPolygon2DComponent(const D3DXVECTOR2& size, const D3DXCOLOR& col, const char* pTexName) : CComponent(),
m_pVtxBuffer(nullptr),
m_pWorldBuffer(nullptr),
m_size(size),
m_col(col),
m_texName(pTexName ? pTexName : ""),
m_nTexIdx(-1),
m_isDirty(false),
m_pTextureView(nullptr),
m_pShader(nullptr),
m_onDraw(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CPolygon2DComponent::~CPolygon2DComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CPolygon2DComponent::Init(void)
{
	ID3D11Device* pDevice = CManager::GetInstance()->GetRenderer()->GetDevice();

	// 頂点情報の作成
	VERTEX_3D pVtx[BASEVERTEX];
	SetVertex(pVtx);

	// 頂点バッファの設定
	D3D11_BUFFER_DESC vtxDesc = {};
	vtxDesc.ByteWidth = sizeof(VERTEX_3D) * BASEVERTEX;
	vtxDesc.Usage = D3D11_USAGE_DEFAULT;
	vtxDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	// 初期データ
	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = pVtx;

	// 頂点バッファの生成
	if (FAILED(pDevice->CreateBuffer(&vtxDesc, &initData, &m_pVtxBuffer))) return E_FAIL;

	// ワールド行列の定数バッファの設定
	D3D11_BUFFER_DESC worldDesc = {};
	worldDesc.ByteWidth = sizeof(D3DXMATRIX);
	worldDesc.Usage = D3D11_USAGE_DEFAULT;
	worldDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	// ワールド行列の定数バッファの生成
	if (FAILED(pDevice->CreateBuffer(&worldDesc, nullptr, &m_pWorldBuffer))) return E_FAIL;

	// テクスチャの登録
	if (!m_texName.empty())
	{
		SetTexture(m_texName.c_str());
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CPolygon2DComponent::Uninit(void)
{
	m_pWorldBuffer.Reset();
	m_pVtxBuffer.Reset();
}
//=========================================================
// 更新処理
//=========================================================
void CPolygon2DComponent::Update(void)
{

}
//=========================================================
// 描画処理
//=========================================================
void CPolygon2DComponent::Draw(void)
{
	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// 大きさ・色が変わっていたら頂点を作り直す
	if (m_isDirty)
	{
		VERTEX_3D pVtx[BASEVERTEX];
		SetVertex(pVtx);
		pContext->UpdateSubresource(m_pVtxBuffer.Get(), 0, nullptr, pVtx, 0, 0);
		m_isDirty = false;
	}

	// ワールド行列の取得
	D3DXMATRIX mtxWorld;
	CTransformComponent* pTransform = GetOwner()->GetComponent<CTransformComponent>();
	if (pTransform)
	{
		mtxWorld = pTransform->GetMtx();
	}

	// シェーダー用に転置して書き込み
	D3DXMatrixTranspose(&mtxWorld, &mtxWorld);
	pContext->UpdateSubresource(m_pWorldBuffer.Get(), 0, nullptr, &mtxWorld, 0, 0);

	// 頂点シェーダーのb1へセット
	ID3D11Buffer* pWorldBuffer = m_pWorldBuffer.Get();
	pContext->VSSetConstantBuffers(POLYGON2DINFO::WorldSlot, 1, &pWorldBuffer);

	// シェーダーをセット ( 決めていなければ普通の 2D シェーダー )
	CShader* pShader = m_pShader ? m_pShader : pRenderer->GetShader2D();
	pShader->Set(pContext);

	// テクスチャをセット
	ID3D11ShaderResourceView* pTexture = m_pTextureView.Get();
	if (pTexture == nullptr) pTexture = CManager::GetInstance()->GetTexture()->GetAddress(m_nTexIdx);
	if (pTexture == nullptr) pTexture = pRenderer->GetWhiteTexture();
	pContext->PSSetShaderResources(0, 1, &pTexture);

	// 2Dは深度テストをしない
	pRenderer->SetDepthState(CRenderer::DEPTH_DISABLE);

	// 端を引き延ばすサンプラー
	pRenderer->SetSamplerState(CRenderer::SAMPLER_LINEAR_CLAMP, 0);

	// 頂点バッファをセット
	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	ID3D11Buffer* pVtxBuffer = m_pVtxBuffer.Get();
	pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &offset);

	// 自分のシェーダーに値を渡す
	if (m_onDraw) m_onDraw(pContext);

	// 四角形をトライアングルストリップで描画
	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	pContext->Draw(BASEVERTEX, 0);

	// 元に戻す
	pRenderer->SetDepthState(CRenderer::DEPTH_ENABLE);
	pRenderer->SetSamplerState(CRenderer::SAMPLER_LINEAR_WRAP, 0);
}
//=========================================================
// テクスチャの設定
//=========================================================
void CPolygon2DComponent::SetTexture(const char* pFileName)
{
	// 登録して番号を保存
	m_nTexIdx = CManager::GetInstance()->GetTexture()->Register(pFileName);
}
//=========================================================
// 頂点情報の作成
//=========================================================
void CPolygon2DComponent::SetVertex(VERTEX_3D* pVtx) const
{
	const float fHalfW = m_size.x * HALF;
	const float fHalfH = m_size.y * HALF;

	// 中心を原点にした四角形
	pVtx[0].pos = D3DXVECTOR3(-fHalfW, -fHalfH, 0.0f);
	pVtx[1].pos = D3DXVECTOR3(fHalfW, -fHalfH, 0.0f);
	pVtx[2].pos = D3DXVECTOR3(-fHalfW, fHalfH, 0.0f);
	pVtx[3].pos = D3DXVECTOR3(fHalfW, fHalfH, 0.0f);

	// テクスチャ座標
	pVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
	pVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
	pVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
	pVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);

	// 法線・色
	for (int nCnt = 0; nCnt < BASEVERTEX; nCnt++)
	{
		pVtx[nCnt].nor = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
		pVtx[nCnt].col = m_col;
	}
}
