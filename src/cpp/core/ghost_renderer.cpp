//=========================================================
//
// 光るモデルの描画処理 [ ghost_renderer.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/ghost_renderer.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "manager/model_manager.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/model_x_component.h"
#include "component/motion_component.h"
#include "utility/profiler.h"

//=========================================================
// コンストラクタ
//=========================================================
CGhostRenderer::CGhostRenderer() :
	m_pDevice(nullptr),
	m_pShader(nullptr),
	m_pGhostBuffer(nullptr),
	m_pGhostSRV(nullptr),
	m_pOffsetBuffer(nullptr),
	m_nCapacity(0),
	m_batches{},
	m_nLastNumGhost(0)
{

}
//=========================================================
// デストラクタ
//=========================================================
CGhostRenderer::~CGhostRenderer()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CGhostRenderer::Init(ID3D11Device* pDevice)
{
	if (pDevice == nullptr) return E_FAIL;

	m_pDevice = pDevice;

	// シェーダー
	m_pShader = std::make_unique<CShader>();
	if (FAILED(m_pShader->Init(pDevice, "data/SHADER/ghost3d.hlsl"))) return E_FAIL;

	// 開始位置の定数バッファ
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(OFFSET_BUFFER);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pOffsetBuffer))) return E_FAIL;

	// 1体ごとのデータの配列
	return CreateGhostBuffer(Config::INIT_GHOST);
}
//=========================================================
// 終了処理
//=========================================================
void CGhostRenderer::Uninit(void)
{
	if (m_pShader)
	{
		m_pShader->Uninit();
		m_pShader.reset();
	}

	m_pGhostSRV.Reset();
	m_pGhostBuffer.Reset();
	m_pOffsetBuffer.Reset();
	m_batches.clear();
	m_nCapacity = 0;
	m_pDevice = nullptr;
}
//=========================================================
// 描くモデルをためる
//=========================================================
void CGhostRenderer::Add(int nModelIdx, const D3DXMATRIX& mtxWorld, const Style& style)
{
	if (nModelIdx < 0 || style.col.a <= 0.0f) return;

	// シェーダー用に転置しておく
	GHOST_DATA data;
	D3DXMatrixTranspose(&data.mtxWorld, &mtxWorld);
	data.col = style.col;
	data.aParam[0] = style.fInflate;
	data.aParam[1] = style.fRimPower;
	data.aParam[2] = style.fBase;
	data.aParam[3] = 0.0f;

	m_batches[nModelIdx].push_back(data);
}
//=========================================================
// オブジェクトの今の姿をためる
//=========================================================
void CGhostRenderer::AddObject(CGameObject* pObject, const Style& style)
{
	// 今の姿を集めて全部足す ( 配列は使い回す )
	static std::vector<MODEL_POSE> pose;
	pose.clear();
	CollectPose(pObject, pose);

	for (const MODEL_POSE& model : pose) Add(model.nModelIdx, model.mtxWorld, style);
}
//=========================================================
// オブジェクトの今の姿を集める
//=========================================================
void CGhostRenderer::CollectPose(CGameObject* pObject, std::vector<MODEL_POSE>& outPose)
{
	if (pObject == nullptr) return;

	// 1つのモデルを足す
	auto AddModel = [&](CGameObject* pTarget)
	{
		CModelXComponent* pModel = nullptr;
		CTransformComponent* pTransform = nullptr;
		if (!pTarget->TryGetComponent(pModel) || !pTarget->TryGetComponent(pTransform)) return;
		if (pModel->GetModelIdx() < 0) return;

		outPose.push_back({ pModel->GetModelIdx(), pTransform->GetMtx() });
	};

	// 自分のモデル
	AddModel(pObject);

	// モーションのパーツ全部
	CMotionComponent* pMotion = nullptr;
	if (pObject->TryGetComponent(pMotion))
	{
		const int nNumPart = pMotion->GetPartCount();
		for (int nCnt = 0; nCnt < nNumPart; nCnt++)
		{
			CGameObject* pPart = pMotion->GetPart(nCnt);
			if (pPart) AddModel(pPart);
		}
	}
}
//=========================================================
// ためた分を描く
//=========================================================
void CGhostRenderer::Draw(void)
{
	if (m_pShader == nullptr)
	{
		ClearBatches();
		return;
	}

	// 全部の数
	UINT nTotal = 0;
	for (const auto& batch : m_batches) nTotal += static_cast<UINT>(batch.second.size());
	m_nLastNumGhost = static_cast<int>(nTotal);
	if (nTotal == 0) return;

	CProfiler::CScope scope("光るモデル描画");

	// 足りなければ作り直す
	if (nTotal > m_nCapacity)
	{
		if (FAILED(CreateGhostBuffer(nTotal * 2)))
		{
			ClearBatches();
			return;
		}
	}

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();
	CModelManager* pModelManager = CManager::GetInstance()->GetModelManager();

	// 全モデルのデータを1つの配列にまとめて書き込む
	D3D11_MAPPED_SUBRESOURCE mapped = {};
	if (FAILED(pContext->Map(m_pGhostBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		ClearBatches();
		return;
	}

	GHOST_DATA* pDst = static_cast<GHOST_DATA*>(mapped.pData);
	UINT nWrite = 0;
	for (const auto& batch : m_batches)
	{
		memcpy(pDst + nWrite, batch.second.data(), sizeof(GHOST_DATA) * batch.second.size());
		nWrite += static_cast<UINT>(batch.second.size());
	}
	pContext->Unmap(m_pGhostBuffer.Get(), 0);

	// シェーダーと配列
	m_pShader->Set(pContext);

	ID3D11ShaderResourceView* pSRV = m_pGhostSRV.Get();
	pContext->VSSetShaderResources(Config::INSTANCE_SLOT, 1, &pSRV);

	ID3D11Buffer* pOffsetBuffer = m_pOffsetBuffer.Get();
	pContext->VSSetConstantBuffers(Config::OFFSET_SLOT, 1, &pOffsetBuffer);

	// 加算・奥行きは書かない・表だけ ( 膨らませた殻の手前側だけ描く )
	pRenderer->SetBlendState(CRenderer::BLEND_ADD);
	pRenderer->SetDepthState(CRenderer::DEPTH_NOWRITE);
	pRenderer->SetRasterizerState(CRenderer::RASTER_CULL_BACK);

	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// モデルごとにまとめて描く ( マテリアルは関係ないので全部の面を1回で )
	UINT nOffset = 0;
	for (const auto& batch : m_batches)
	{
		const UINT nNumGhost = static_cast<UINT>(batch.second.size());
		const CModelManager::MODEL_DATA* pModel = pModelManager ? pModelManager->GetData(batch.first) : nullptr;

		if (pModel && nNumGhost > 0)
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

			for (const auto& subset : pModel->Subsets)
			{
				pContext->DrawIndexedInstanced(subset.nIndexCount, nNumGhost, subset.nIndexStart, 0, 0);
			}
		}

		nOffset += nNumGhost;
	}

	// 後の描画に残らないように外す
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	pContext->VSSetShaderResources(Config::INSTANCE_SLOT, 1, &pNullSRV);

	// 標準のステートと3D描画用シェーダーに戻す
	pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);
	pRenderer->SetDepthState(CRenderer::DEPTH_ENABLE);
	pRenderer->GetShader3D()->Set(pContext);

	// 次のフレーム用に空にする
	ClearBatches();
}
//=========================================================
// 配列のバッファを作る
//=========================================================
HRESULT CGhostRenderer::CreateGhostBuffer(UINT nNumGhost)
{
	if (m_pDevice == nullptr || nNumGhost == 0) return E_FAIL;

	m_pGhostSRV.Reset();
	m_pGhostBuffer.Reset();
	m_nCapacity = 0;

	// CPU から毎フレーム書き換える配列
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(GHOST_DATA) * nNumGhost;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	desc.StructureByteStride = sizeof(GHOST_DATA);
	if (FAILED(m_pDevice->CreateBuffer(&desc, nullptr, &m_pGhostBuffer))) return E_FAIL;

	// シェーダーで読むためのビュー
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.NumElements = nNumGhost;
	if (FAILED(m_pDevice->CreateShaderResourceView(m_pGhostBuffer.Get(), &srvDesc, &m_pGhostSRV))) return E_FAIL;

	m_nCapacity = nNumGhost;

	return S_OK;
}
//=========================================================
// ためたデータを空にする
//=========================================================
void CGhostRenderer::ClearBatches(void)
{
	// 中身だけ空にして確保した大きさは残す
	for (auto& batch : m_batches) batch.second.clear();
}
