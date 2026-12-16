//=========================================================
//
// Xファイルモデルコンポーネント処理 [ model_x_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/model_x_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "core/texture.h"
#include "manager/model_manager.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "core/instancing_renderer.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace MODELXINFO
{
	constexpr UINT WorldSlot = 1;	// ワールド行列の定数バッファのスロット
}

//=========================================================
// コンストラクタ
//=========================================================
CModelXComponent::CModelXComponent(const char* pModelName, const D3DXCOLOR& col, bool isInstancing) : CComponent(),
m_pWorldBuffer(nullptr),
m_modelName(pModelName ? pModelName : ""),
m_col(col),
m_nModelIdx(-1),
m_isInstancing(isInstancing),
m_pTransform(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CModelXComponent::~CModelXComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CModelXComponent::Init(void)
{
	// デバイスの取得
	ID3D11Device* pDevice = CManager::GetInstance()->GetRenderer()->GetDevice();

	// ワールド行列の定数バッファの生成
	D3D11_BUFFER_DESC worldDesc = {};
	worldDesc.ByteWidth = sizeof(D3DXMATRIX);
	worldDesc.Usage = D3D11_USAGE_DEFAULT;
	worldDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	// ワールド行列のバッファの生成
	if (FAILED(pDevice->CreateBuffer(&worldDesc, nullptr, &m_pWorldBuffer))) return E_FAIL;

	// モデルの登録
	if (!m_modelName.empty())
	{
		SetModel(m_modelName.c_str());
	}

	// 空間情報を覚えておく
	GetOwner()->TryGetComponent(m_pTransform);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CModelXComponent::Uninit(void)
{
	m_pWorldBuffer.Reset();
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CModelXComponent::Update(void)
{

}
//=========================================================
// 描画処理
//=========================================================
void CModelXComponent::Draw(void)
{
	// 空間情報 ( 後から付いた時のために、無ければ探し直す )
	if (m_pTransform == nullptr) GetOwner()->TryGetComponent(m_pTransform);

	// ワールド行列の取得
	D3DXMATRIX mtxWorld;
	if (m_pTransform)
	{
		mtxWorld = m_pTransform->GetMtx();
	}
	else
	{
		D3DXMatrixIdentity(&mtxWorld);
	}

	// インスタンシングならためるだけ ( モデルの中身は CInstancingRenderer が描く時に見る )
	if (m_isInstancing)
	{
		if (m_nModelIdx >= 0) CInstancingRenderer::GetInstance()->Add(m_nModelIdx, mtxWorld, m_col);
		return;
	}

	// モデルの取得
	const CModelManager::MODEL_DATA* pModel = CManager::GetInstance()->GetModelManager()->GetData(m_nModelIdx);
	if (pModel == nullptr) return;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();
	CTexture* pTexture = CManager::GetInstance()->GetTexture();

	// シェーダー用に転置して書き込み
	D3DXMatrixTranspose(&mtxWorld, &mtxWorld);
	pContext->UpdateSubresource(m_pWorldBuffer.Get(), 0, nullptr, &mtxWorld, 0, 0);

	// 頂点シェーダーのb1へセット
	ID3D11Buffer* pWorldBuffer = m_pWorldBuffer.Get();
	pContext->VSSetConstantBuffers(MODELXINFO::WorldSlot, 1, &pWorldBuffer);

	// 3D描画用シェーダーをセット
	pRenderer->GetShader3D()->Set(pContext);

	// 頂点・インデックスバッファをセット
	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	ID3D11Buffer* pVtxBuffer = pModel->pVtxBuffer.Get();
	pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &offset);
	pContext->IASetIndexBuffer(pModel->pIdxBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// マテリアルごとに描画
	for (const auto& subset : pModel->Subsets)
	{
		const CModelXLoad::MATERIAL& mat = pModel->Materials[subset.nMaterialIdx];

		// マテリアルの色にモデル全体の色を掛ける
		D3DXCOLOR diffuse(mat.Diffuse.r * m_col.r, mat.Diffuse.g * m_col.g, mat.Diffuse.b * m_col.b, mat.Diffuse.a * m_col.a);
		pRenderer->SetMaterial(diffuse, mat.Emissive);

		// テクスチャ
		ID3D11ShaderResourceView* pTex = pTexture ? pTexture->GetAddress(pModel->TexIdx[subset.nMaterialIdx]) : nullptr;
		if (pTex == nullptr) pTex = pRenderer->GetWhiteTexture();
		pContext->PSSetShaderResources(0, 1, &pTex);

		pContext->DrawIndexed(subset.nIndexCount, subset.nIndexStart, 0);
	}

	// マテリアルを元に戻す
	pRenderer->ResetMaterial();
}
//=========================================================
// モデルの設定
//=========================================================
void CModelXComponent::SetModel(const char* pModelName)
{
	// 登録して番号を保存
	m_nModelIdx = CManager::GetInstance()->GetModelManager()->Register(pModelName);
}
//=========================================================
// モデルの大きさの取得
//=========================================================
D3DXVECTOR3 CModelXComponent::GetSize(void) const
{
	const CModelManager::MODEL_DATA* pModel = CManager::GetInstance()->GetModelManager()->GetData(m_nModelIdx);
	if (pModel == nullptr) return VECTOR3_NULL;

	// モデル本体の大きさを返す
	return pModel->Size;
}