//=========================================================
//
// 物理のデバッグ描画処理 [ physics_debug_renderer.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "physics/physics_debug_renderer.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "core/input.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace PHYSICSDEBUGINFO
{
	constexpr const char* ShaderPath = "data/SHADER/debug_line.hlsl";	// 線用シェーダー
	constexpr UINT WorldSlot = 1;										// ワールド行列のスロット
	constexpr float PI = 3.14159265f;
}

//=========================================================
// コンストラクタ
//=========================================================
CPhysicsDebugRenderer::CPhysicsDebugRenderer() : m_pDevice(nullptr),
m_pShader(nullptr),
m_pVtxBuffer(nullptr),
m_pWorldBuffer(nullptr),
m_nCapacity(0),
m_vertices{},
#ifdef _DEBUG
m_isVisible(false)
#else
m_isVisible(false)
#endif
{

}
//=========================================================
// デストラクタ
//=========================================================
CPhysicsDebugRenderer::~CPhysicsDebugRenderer()
{
	Uninit();
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CPhysicsDebugRenderer::Init(ID3D11Device* pDevice)
{
	if (pDevice == nullptr) return E_FAIL;

	m_pDevice = pDevice;

	// 線用シェーダー
	m_pShader = std::make_unique<CShader>();
	if (FAILED(m_pShader->Init(pDevice, PHYSICSDEBUGINFO::ShaderPath))) return E_FAIL;

	// 単位行列の定数バッファ
	D3DXMATRIX mtxIdentity;
	D3DXMatrixIdentity(&mtxIdentity);

	D3D11_BUFFER_DESC worldDesc = {};
	worldDesc.ByteWidth = sizeof(D3DXMATRIX);
	worldDesc.Usage = D3D11_USAGE_IMMUTABLE;
	worldDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	D3D11_SUBRESOURCE_DATA worldData = {};
	worldData.pSysMem = &mtxIdentity;

	if (FAILED(pDevice->CreateBuffer(&worldDesc, &worldData, &m_pWorldBuffer))) return E_FAIL;

	// 頂点バッファ
	if (FAILED(CreateVertexBuffer(INIT_VERTEX))) return E_FAIL;

	m_vertices.reserve(INIT_VERTEX);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CPhysicsDebugRenderer::Uninit(void)
{
	m_vertices.clear();
	m_pVtxBuffer.Reset();
	m_pWorldBuffer.Reset();
	m_nCapacity = 0;

	if (m_pShader)
	{
		m_pShader->Uninit();
		m_pShader.reset();
	}

	m_pDevice = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CPhysicsDebugRenderer::Update(void)
{
#ifdef _DEBUG
	// F5で表示切り替え
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard && pKeyboard->GetTrigger(DIK_F5))
	{
		m_isVisible = !m_isVisible;
	}
#endif
}
//=========================================================
// 描画処理
//=========================================================
void CPhysicsDebugRenderer::Draw(void)
{
	if (!m_isVisible || m_vertices.empty() || m_pShader == nullptr)
	{
		m_vertices.clear();
		return;
	}

	// 足りなければ頂点バッファを作り直す
	const UINT nNumVertex = static_cast<UINT>(m_vertices.size());
	if (nNumVertex > m_nCapacity)
	{
		if (FAILED(CreateVertexBuffer(nNumVertex * 2)))
		{
			m_vertices.clear();
			return;
		}
	}

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// 頂点を書き込む
	D3D11_MAPPED_SUBRESOURCE mapped = {};
	if (FAILED(pContext->Map(m_pVtxBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		m_vertices.clear();
		return;
	}

	memcpy(mapped.pData, m_vertices.data(), sizeof(VERTEX_3D) * nNumVertex);
	pContext->Unmap(m_pVtxBuffer.Get(), 0);

	// 線用シェーダーと単位行列をセット
	m_pShader->Set(pContext);

	ID3D11Buffer* pWorldBuffer = m_pWorldBuffer.Get();
	pContext->VSSetConstantBuffers(PHYSICSDEBUGINFO::WorldSlot, 1, &pWorldBuffer);

	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	ID3D11Buffer* pVtxBuffer = m_pVtxBuffer.Get();
	pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &offset);
	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

	// モデルに隠れないように一番手前に描く
	pRenderer->SetDepthState(CRenderer::DEPTH_DISABLE);
	pContext->Draw(nNumVertex, 0);
	pRenderer->SetDepthState(CRenderer::DEPTH_ENABLE);

	// 次のフレーム用に空にする
	m_vertices.clear();
}
//=========================================================
// 線
//=========================================================
void CPhysicsDebugRenderer::AddLine(const D3DXVECTOR3& start, const D3DXVECTOR3& end, const D3DXCOLOR& col)
{
	if (!m_isVisible) return;

	VERTEX_3D vtx;
	vtx.nor = VECTOR3_NULL;
	vtx.col = col;
	vtx.tex = D3DXVECTOR2(0.0f, 0.0f);

	vtx.pos = start;
	m_vertices.push_back(vtx);

	vtx.pos = end;
	m_vertices.push_back(vtx);
}
//=========================================================
// 箱
//=========================================================
void CPhysicsDebugRenderer::AddBox(const D3DXMATRIX& mtx, const D3DXVECTOR3& halfSize, const D3DXCOLOR& col)
{
	if (!m_isVisible) return;

	// 8つの角
	D3DXVECTOR3 aCorner[8];
	for (int nCnt = 0; nCnt < 8; nCnt++)
	{
		const D3DXVECTOR3 local(
			(nCnt & 1) ? halfSize.x : -halfSize.x,
			(nCnt & 2) ? halfSize.y : -halfSize.y,
			(nCnt & 4) ? halfSize.z : -halfSize.z);

		D3DXVec3TransformCoord(&aCorner[nCnt], &local, &mtx);
	}

	// 12本の辺
	for (int nCnt = 0; nCnt < 8; nCnt++)
	{
		for (int nBit = 1; nBit <= 4; nBit <<= 1)
		{
			if ((nCnt & nBit) == 0)
			{
				AddLine(aCorner[nCnt], aCorner[nCnt | nBit], col);
			}
		}
	}
}
//=========================================================
// 球
//=========================================================
void CPhysicsDebugRenderer::AddSphere(const D3DXMATRIX& mtx, float fRadius, const D3DXCOLOR& col)
{
	if (!m_isVisible) return;

	const D3DXVECTOR3 axisX(1.0f, 0.0f, 0.0f);
	const D3DXVECTOR3 axisY(0.0f, 1.0f, 0.0f);
	const D3DXVECTOR3 axisZ(0.0f, 0.0f, 1.0f);
	const float fFull = PHYSICSDEBUGINFO::PI * 2.0f;

	AddArc(mtx, VECTOR3_NULL, axisX, axisY, fRadius, 0.0f, fFull, col);
	AddArc(mtx, VECTOR3_NULL, axisY, axisZ, fRadius, 0.0f, fFull, col);
	AddArc(mtx, VECTOR3_NULL, axisZ, axisX, fRadius, 0.0f, fFull, col);
}
//=========================================================
// カプセル
//=========================================================
void CPhysicsDebugRenderer::AddCapsule(const D3DXMATRIX& mtx, float fRadius, float fHalfHeight, const D3DXCOLOR& col)
{
	if (!m_isVisible) return;

	const D3DXVECTOR3 axisX(1.0f, 0.0f, 0.0f);
	const D3DXVECTOR3 axisY(0.0f, 1.0f, 0.0f);
	const D3DXVECTOR3 axisZ(0.0f, 0.0f, 1.0f);
	const D3DXVECTOR3 top(0.0f, fHalfHeight, 0.0f);
	const D3DXVECTOR3 bottom(0.0f, -fHalfHeight, 0.0f);
	const float PI = PHYSICSDEBUGINFO::PI;

	// 上下の輪
	AddArc(mtx, top, axisZ, axisX, fRadius, 0.0f, PI * 2.0f, col);
	AddArc(mtx, bottom, axisZ, axisX, fRadius, 0.0f, PI * 2.0f, col);

	// 上下の半球 ( 正面と横から見た半円 )
	AddArc(mtx, top, axisX, axisY, fRadius, 0.0f, PI, col);
	AddArc(mtx, top, axisZ, axisY, fRadius, 0.0f, PI, col);
	AddArc(mtx, bottom, axisX, axisY, fRadius, PI, PI * 2.0f, col);
	AddArc(mtx, bottom, axisZ, axisY, fRadius, PI, PI * 2.0f, col);

	// 縦の線
	const D3DXVECTOR3 aSide[4] =
	{
		D3DXVECTOR3(fRadius, 0.0f, 0.0f), D3DXVECTOR3(-fRadius, 0.0f, 0.0f),
		D3DXVECTOR3(0.0f, 0.0f, fRadius), D3DXVECTOR3(0.0f, 0.0f, -fRadius)
	};

	for (const auto& side : aSide)
	{
		D3DXVECTOR3 start = side + top;
		D3DXVECTOR3 end = side + bottom;
		D3DXVec3TransformCoord(&start, &start, &mtx);
		D3DXVec3TransformCoord(&end, &end, &mtx);
		AddLine(start, end, col);
	}
}
//=========================================================
// 円弧
//=========================================================
void CPhysicsDebugRenderer::AddArc(const D3DXMATRIX& mtx, const D3DXVECTOR3& center, const D3DXVECTOR3& axis1, const D3DXVECTOR3& axis2,
	float fRadius, float fStart, float fEnd, const D3DXCOLOR& col)
{
	const float fStep = (fEnd - fStart) / CIRCLE_DIVISION;

	D3DXVECTOR3 prev;
	for (int nCnt = 0; nCnt <= CIRCLE_DIVISION; nCnt++)
	{
		const float fAngle = fStart + fStep * nCnt;
		D3DXVECTOR3 pos = center + axis1 * (cosf(fAngle) * fRadius) + axis2 * (sinf(fAngle) * fRadius);
		D3DXVec3TransformCoord(&pos, &pos, &mtx);

		if (nCnt > 0) AddLine(prev, pos, col);
		prev = pos;
	}
}
//=========================================================
// 頂点バッファの生成
//=========================================================
HRESULT CPhysicsDebugRenderer::CreateVertexBuffer(UINT nNumVertex)
{
	if (m_pDevice == nullptr) return E_FAIL;

	m_pVtxBuffer.Reset();

	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(VERTEX_3D) * nNumVertex;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	if (FAILED(m_pDevice->CreateBuffer(&desc, nullptr, &m_pVtxBuffer)))
	{
		m_nCapacity = 0;
		return E_FAIL;
	}

	m_nCapacity = nNumVertex;
	return S_OK;
}
