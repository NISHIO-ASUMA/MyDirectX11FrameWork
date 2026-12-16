//=========================================================
//
// インスタンシング描画処理 [ instancing_renderer.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/instancing_renderer.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "core/texture.h"
#include "manager/model_manager.h"
#include "utility/profiler.h"

//=========================================================
// コンストラクタ
//=========================================================
CInstancingRenderer::CInstancingRenderer() :
	m_pDevice(nullptr),
	m_pShader(nullptr),
	m_pInstanceBuffer(nullptr),
	m_pInstanceSRV(nullptr),
	m_pOffsetBuffer(nullptr),
	m_nCapacity(0),
	m_batches{},
	m_nNumInstance(0),
	m_nNumDrawCall(0),
	m_nLastNumInstance(0),
	m_nLastNumDrawCall(0)
{

}
//=========================================================
// デストラクタ
//=========================================================
CInstancingRenderer::~CInstancingRenderer()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CInstancingRenderer::Init(ID3D11Device* pDevice)
{
	if (pDevice == nullptr) return E_FAIL;

	m_pDevice = pDevice;

	// シェーダー
	m_pShader = std::make_unique<CShader>();
	if (FAILED(m_pShader->Init(pDevice, "data/SHADER/instancing3d.hlsl"))) return E_FAIL;

	// 開始位置の定数バッファ
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(OFFSET_BUFFER);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pOffsetBuffer))) return E_FAIL;

	// 1体ごとのデータの配列
	return CreateInstanceBuffer(Config::INIT_INSTANCE);
}
//=========================================================
// 終了処理
//=========================================================
void CInstancingRenderer::Uninit(void)
{
	m_batches.clear();

	m_pInstanceSRV.Reset();
	m_pInstanceBuffer.Reset();
	m_pOffsetBuffer.Reset();

	if (m_pShader)
	{
		m_pShader->Uninit();
		m_pShader.reset();
	}

	m_pDevice = nullptr;
	m_nCapacity = 0;
}
//=========================================================
// 描くモデルをためる
//=========================================================
void CInstancingRenderer::Add(int nModelIdx, const D3DXMATRIX& mtxWorld, const D3DXCOLOR& col)
{
	if (nModelIdx < 0) return;

	// シェーダー用に転置しておく
	INSTANCE_DATA data;
	D3DXMatrixTranspose(&data.mtxWorld, &mtxWorld);
	data.col = col;

	m_batches[nModelIdx].push_back(data);
}
//=========================================================
// 描画処理
//=========================================================
void CInstancingRenderer::Draw(void)
{
	if (m_pShader == nullptr)
	{
		ClearBatches();
		return;
	}

	// 全部の数
	UINT nTotal = 0;
	for (const auto& batch : m_batches) nTotal += static_cast<UINT>(batch.second.size());
	if (nTotal == 0) return;

	// 1フレームに何回呼ばれても合計で測る
	CProfiler::CScope scope("インスタンシング描画");

	// 足りなければ作り直す
	if (nTotal > m_nCapacity)
	{
		if (FAILED(CreateInstanceBuffer(nTotal * 2)))
		{
			ClearBatches();
			return;
		}
	}

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();
	CModelManager* pModelManager = CManager::GetInstance()->GetModelManager();
	CTexture* pTexture = CManager::GetInstance()->GetTexture();

	// 全モデルのデータを1つの配列にまとめて書き込む
	D3D11_MAPPED_SUBRESOURCE mapped = {};
	if (FAILED(pContext->Map(m_pInstanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		ClearBatches();
		return;
	}

	INSTANCE_DATA* pDst = static_cast<INSTANCE_DATA*>(mapped.pData);
	UINT nWrite = 0;
	for (const auto& batch : m_batches)
	{
		memcpy(pDst + nWrite, batch.second.data(), sizeof(INSTANCE_DATA) * batch.second.size());
		nWrite += static_cast<UINT>(batch.second.size());
	}
	pContext->Unmap(m_pInstanceBuffer.Get(), 0);

	// シェーダーと配列をセット
	m_pShader->Set(pContext);

	ID3D11ShaderResourceView* pSRV = m_pInstanceSRV.Get();
	pContext->VSSetShaderResources(Config::INSTANCE_SLOT, 1, &pSRV);

	ID3D11Buffer* pOffsetBuffer = m_pOffsetBuffer.Get();
	pContext->VSSetConstantBuffers(Config::OFFSET_SLOT, 1, &pOffsetBuffer);

	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// モデルごとにまとめて描く
	UINT nOffset = 0;
	for (const auto& batch : m_batches)
	{
		const UINT nNumInstance = static_cast<UINT>(batch.second.size());
		const CModelManager::MODEL_DATA* pModel = pModelManager ? pModelManager->GetData(batch.first) : nullptr;

		if (pModel && nNumInstance > 0)
		{
			// 配列のどこから読むか
			OFFSET_BUFFER offset = {};
			offset.nOffset = nOffset;
			pContext->UpdateSubresource(m_pOffsetBuffer.Get(), 0, nullptr, &offset, 0, 0);

			// 頂点・インデックスバッファ
			UINT stride = sizeof(VERTEX_3D);
			UINT vtxOffset = 0;
			ID3D11Buffer* pVtxBuffer = pModel->pVtxBuffer.Get();
			pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &vtxOffset);
			pContext->IASetIndexBuffer(pModel->pIdxBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);

			// マテリアルごとに全員分を1回で描く
			for (const auto& subset : pModel->Subsets)
			{
				const CModelXLoad::MATERIAL& mat = pModel->Materials[subset.nMaterialIdx];
				pRenderer->SetMaterial(mat.Diffuse, mat.Emissive);

				ID3D11ShaderResourceView* pTex = pTexture ? pTexture->GetAddress(pModel->TexIdx[subset.nMaterialIdx]) : nullptr;
				if (pTex == nullptr) pTex = pRenderer->GetWhiteTexture();
				pContext->PSSetShaderResources(0, 1, &pTex);

				pContext->DrawIndexedInstanced(subset.nIndexCount, nNumInstance, subset.nIndexStart, 0, 0);
				m_nNumDrawCall++;
			}

			m_nNumInstance += static_cast<int>(nNumInstance);
		}

		nOffset += nNumInstance;
	}

	// 後の描画に残らないように外す
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	pContext->VSSetShaderResources(Config::INSTANCE_SLOT, 1, &pNullSRV);

	pRenderer->ResetMaterial();

	// 通常の3D描画用シェーダーに戻す
	pRenderer->GetShader3D()->Set(pContext);

	// 次のフレーム用に空にする
	ClearBatches();
}
//=========================================================
// 1フレームの描画の始まり
//=========================================================
void CInstancingRenderer::BeginFrame(void)
{
	// 描画番号のリストごとに何回も描くので、フレームの区切りで数え直す
	m_nLastNumInstance = m_nNumInstance;
	m_nLastNumDrawCall = m_nNumDrawCall;
	m_nNumInstance = 0;
	m_nNumDrawCall = 0;
}
//=========================================================
// ためたデータを空にする
//=========================================================
void CInstancingRenderer::ClearBatches(void)
{
	// マップごと消すと配列を毎フレーム作り直すので、中身だけ空にして確保した大きさは残す
	for (auto& batch : m_batches)
	{
		batch.second.clear();
	}
}
//=========================================================
// 配列のバッファを作る
//=========================================================
HRESULT CInstancingRenderer::CreateInstanceBuffer(UINT nNumInstance)
{
	if (m_pDevice == nullptr || nNumInstance == 0) return E_FAIL;

	m_pInstanceSRV.Reset();
	m_pInstanceBuffer.Reset();
	m_nCapacity = 0;

	// CPU から毎フレーム書き換える配列
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(INSTANCE_DATA) * nNumInstance;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	desc.StructureByteStride = sizeof(INSTANCE_DATA);
	if (FAILED(m_pDevice->CreateBuffer(&desc, nullptr, &m_pInstanceBuffer))) return E_FAIL;

	// シェーダーで読むためのビュー
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.NumElements = nNumInstance;
	if (FAILED(m_pDevice->CreateShaderResourceView(m_pInstanceBuffer.Get(), &srvDesc, &m_pInstanceSRV))) return E_FAIL;

	m_nCapacity = nNumInstance;

	return S_OK;
}