//=========================================================
//
// メッシュの土台コンポーネント [ mesh_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/mesh_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "core/texture.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "physics/collider_shape.h"

//=========================================================
// コンストラクタ
//=========================================================
CMeshComponent::CMeshComponent(const Mesh::Desc& desc) : CComponent(),
m_pVtxBuffer(nullptr),
m_pIdxBuffer(nullptr),
m_pWorldBuffer(nullptr),
m_pEffectBuffer(nullptr),
m_uvOffset(VECTOR2_NULL),
m_vtx(),
m_idx(),
m_nVtxCapacity(0),
m_nIdxCapacity(0),
m_desc(desc),
m_nTexIdx(-1),
m_isRebuild(false),
m_pTransform(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CMeshComponent::~CMeshComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CMeshComponent::Init(void)
{
	ID3D11Device* pDevice = CManager::GetInstance()->GetRenderer()->GetDevice();

	// ワールド行列の定数バッファの設定
	D3D11_BUFFER_DESC worldDesc = {};
	worldDesc.ByteWidth = sizeof(D3DXMATRIX);
	worldDesc.Usage = D3D11_USAGE_DEFAULT;
	worldDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	// ワールド行列の定数バッファの生成
	if (FAILED(pDevice->CreateBuffer(&worldDesc, nullptr, &m_pWorldBuffer))) return E_FAIL;

	// 光るメッシュの定数バッファの生成
	D3D11_BUFFER_DESC effectDesc = {};
	effectDesc.ByteWidth = sizeof(EffectBuffer);
	effectDesc.Usage = D3D11_USAGE_DEFAULT;
	effectDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pDevice->CreateBuffer(&effectDesc, nullptr, &m_pEffectBuffer))) return E_FAIL;

	// 形を作る
	if (FAILED(Rebuild())) return E_FAIL;

	// テクスチャの登録
	if (!m_desc.texName.empty())
	{
		SetTexture(m_desc.texName.c_str());
	}

	// 空間情報を覚えておく
	GetOwner()->TryGetComponent(m_pTransform);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CMeshComponent::Uninit(void)
{
	m_pWorldBuffer.Reset();
	m_pEffectBuffer.Reset();
	m_pIdxBuffer.Reset();
	m_pVtxBuffer.Reset();
	m_vtx.clear();
	m_idx.clear();
	m_nVtxCapacity = 0;
	m_nIdxCapacity = 0;
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CMeshComponent::Update(void)
{
	// UV を流す ( 1 を超えたら戻して小さいままにする )
	if (m_desc.uvScroll.x != 0.0f || m_desc.uvScroll.y != 0.0f)
	{
		m_uvOffset += m_desc.uvScroll;
		m_uvOffset.x = fmodf(m_uvOffset.x, 1.0f);
		m_uvOffset.y = fmodf(m_uvOffset.y, 1.0f);
	}
}
//=========================================================
// 描画処理
//=========================================================
void CMeshComponent::Draw(void)
{
	// 形が変わっていたら作り直す
	if (m_isRebuild)
	{
		if (FAILED(Rebuild())) return;
	}

	// 何も無ければ描かない
	if (m_idx.empty()) return;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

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

	// シェーダー用に転置して書き込み
	D3DXMatrixTranspose(&mtxWorld, &mtxWorld);
	pContext->UpdateSubresource(m_pWorldBuffer.Get(), 0, nullptr, &mtxWorld, 0, 0);

	// 頂点シェーダーのb1へセット
	ID3D11Buffer* pWorldBuffer = m_pWorldBuffer.Get();
	pContext->VSSetConstantBuffers(Mesh::WORLD_SLOT, 1, &pWorldBuffer);

	// シェーダーの準備
	if (m_desc.isGlow)
	{
		SetShaderGlow(pRenderer);
	}
	else
	{
		SetShaderLit(pRenderer);
	}

	// テクスチャをセット
	ID3D11ShaderResourceView* pTexture = CManager::GetInstance()->GetTexture()->GetAddress(m_nTexIdx);
	if (pTexture == nullptr) pTexture = pRenderer->GetWhiteTexture();
	pContext->PSSetShaderResources(0, 1, &pTexture);

	// 描画の状態
	pRenderer->SetBlendState(m_desc.blend);
	pRenderer->SetDepthState(m_desc.depth);
	pRenderer->SetRasterizerState(m_desc.face == Mesh::FACE_BOTH ? CRenderer::RASTER_CULL_NONE : CRenderer::RASTER_CULL_BACK);

	// 頂点・インデックスバッファをセット
	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	ID3D11Buffer* pVtxBuffer = m_pVtxBuffer.Get();
	pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &offset);
	pContext->IASetIndexBuffer(m_pIdxBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// 描画
	pContext->DrawIndexed(static_cast<UINT>(m_idx.size()), 0, 0);

	// 状態を元に戻す
	pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);
	pRenderer->SetDepthState(CRenderer::DEPTH_ENABLE);
	pRenderer->SetRasterizerState(CRenderer::RASTER_CULL_BACK);
	pRenderer->ResetMaterial();

	// 光るシェーダーの後は 3D シェーダーへ戻す
	if (m_desc.isGlow) pRenderer->GetShader3D()->Set(pContext);
}
//=========================================================
// ライトありのシェーダーを準備
//=========================================================
void CMeshComponent::SetShaderLit(CRenderer* pRenderer)
{
	// 3D描画用シェーダー
	pRenderer->GetShader3D()->Set(pRenderer->GetDeviceContext());

	// マテリアル ( 色・自己発光 )
	pRenderer->SetMaterial(m_desc.col, m_desc.emissive);
}
//=========================================================
// 光るシェーダーを準備
//=========================================================
void CMeshComponent::SetShaderGlow(CRenderer* pRenderer)
{
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// 光るメッシュ用シェーダー
	pRenderer->GetShaderMeshEffect()->Set(pContext);

	// 値を入れる ( 繰り返し回数は 0 で割らないようにする )
	EffectBuffer buffer = {};
	buffer.col = m_desc.col;
	buffer.edgeFade = m_desc.edgeFade;
	buffer.uvOffset = m_uvOffset;
	buffer.texRepeat.x = (std::max)(fabsf(m_desc.texRepeat.x), 0.0001f);
	buffer.texRepeat.y = (std::max)(fabsf(m_desc.texRepeat.y), 0.0001f);
	buffer.fIntensity = m_desc.fIntensity;
	buffer.fAlphaClip = m_desc.fAlphaClip;
	pContext->UpdateSubresource(m_pEffectBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	// 頂点・ピクセルシェーダーの b8 へセット
	ID3D11Buffer* pEffectBuffer = m_pEffectBuffer.Get();
	pContext->VSSetConstantBuffers(Mesh::EFFECT_SLOT, 1, &pEffectBuffer);
	pContext->PSSetConstantBuffers(Mesh::EFFECT_SLOT, 1, &pEffectBuffer);
}
//=========================================================
// テクスチャの設定
//=========================================================
void CMeshComponent::SetTexture(const char* pFileName)
{
	m_desc.texName = pFileName ? pFileName : "";

	// 空なら白テクスチャを使う
	if (m_desc.texName.empty())
	{
		m_nTexIdx = -1;
		return;
	}

	// 登録して番号を保存
	m_nTexIdx = CManager::GetInstance()->GetTexture()->Register(m_desc.texName.c_str());
}
//=========================================================
// 今の形で三角形の当たり判定の形を作る
//=========================================================
ColliderShape CMeshComponent::CreateColliderShape(void)
{
	// 作り直し待ちなら先に反映
	ApplyRebuild();

	// 頂点の座標だけ取り出す
	std::vector<D3DXVECTOR3> positions;
	positions.reserve(m_vtx.size());
	for (const VERTEX_3D& vtx : m_vtx)
	{
		positions.push_back(vtx.pos);
	}

	return ColliderShape::Triangles(positions, m_idx);
}
//=========================================================
// 法線の計算
//=========================================================
void CMeshComponent::CalcNormal(std::vector<VERTEX_3D>& vtx, const std::vector<UINT>& idx)
{
	// いったん0にする
	for (auto& v : vtx)
	{
		v.nor = VECTOR3_NULL;
	}

	// 三角形ごとの面の向きを 3頂点に足す
	for (size_t nCnt = 0; nCnt + 2 < idx.size(); nCnt += 3)
	{
		const UINT n0 = idx[nCnt];
		const UINT n1 = idx[nCnt + 1];
		const UINT n2 = idx[nCnt + 2];
		if (n0 >= vtx.size() || n1 >= vtx.size() || n2 >= vtx.size()) continue;

		D3DXVECTOR3 edge1 = vtx[n1].pos - vtx[n0].pos;
		D3DXVECTOR3 edge2 = vtx[n2].pos - vtx[n0].pos;

		// 時計回りが表なので edge1 × edge2 が表の向き
		D3DXVECTOR3 nor;
		D3DXVec3Cross(&nor, &edge1, &edge2);

		vtx[n0].nor += nor;
		vtx[n1].nor += nor;
		vtx[n2].nor += nor;
	}

	// 長さを1にする
	for (auto& v : vtx)
	{
		D3DXVec3Normalize(&v.nor, &v.nor);
	}
}
//=========================================================
// 形を作り直してバッファへ入れる
//=========================================================
HRESULT CMeshComponent::Rebuild(void)
{
	m_isRebuild = false;

	// 派生クラスに形を作ってもらう
	m_vtx.clear();
	m_idx.clear();
	BuildMesh(m_vtx, m_idx);

	// 何も無ければ終わり
	if (m_vtx.empty() || m_idx.empty()) return S_OK;

	// 設定を頂点へ反映
	ApplyDesc();

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11Device* pDevice = pRenderer->GetDevice();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	const UINT nNumVtx = static_cast<UINT>(m_vtx.size());
	const UINT nNumIdx = static_cast<UINT>(m_idx.size());

	// 頂点バッファ ( 入りきらない時だけ作り直す )
	if (m_pVtxBuffer.Get() == nullptr || nNumVtx > m_nVtxCapacity)
	{
		D3D11_BUFFER_DESC vtxDesc = {};
		vtxDesc.ByteWidth = sizeof(VERTEX_3D) * nNumVtx;
		vtxDesc.Usage = D3D11_USAGE_DEFAULT;
		vtxDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

		D3D11_SUBRESOURCE_DATA initData = {};
		initData.pSysMem = m_vtx.data();

		m_pVtxBuffer.Reset();
		if (FAILED(pDevice->CreateBuffer(&vtxDesc, &initData, &m_pVtxBuffer))) return E_FAIL;
		m_nVtxCapacity = nNumVtx;
	}
	else
	{
		// 使う範囲だけ書き換える
		D3D11_BOX box = { 0, 0, 0, static_cast<UINT>(sizeof(VERTEX_3D)) * nNumVtx, 1, 1 };
		pContext->UpdateSubresource(m_pVtxBuffer.Get(), 0, &box, m_vtx.data(), 0, 0);
	}

	// インデックスバッファ ( 入りきらない時だけ作り直す )
	if (m_pIdxBuffer.Get() == nullptr || nNumIdx > m_nIdxCapacity)
	{
		D3D11_BUFFER_DESC idxDesc = {};
		idxDesc.ByteWidth = sizeof(UINT) * nNumIdx;
		idxDesc.Usage = D3D11_USAGE_DEFAULT;
		idxDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

		D3D11_SUBRESOURCE_DATA initData = {};
		initData.pSysMem = m_idx.data();

		m_pIdxBuffer.Reset();
		if (FAILED(pDevice->CreateBuffer(&idxDesc, &initData, &m_pIdxBuffer))) return E_FAIL;
		m_nIdxCapacity = nNumIdx;
	}
	else
	{
		// 使う範囲だけ書き換える
		D3D11_BOX box = { 0, 0, 0, static_cast<UINT>(sizeof(UINT)) * nNumIdx, 1, 1 };
		pContext->UpdateSubresource(m_pIdxBuffer.Get(), 0, &box, m_idx.data(), 0, 0);
	}

	return S_OK;
}
//=========================================================
// 見える面・UV の繰り返し・色を頂点へ反映
//=========================================================
void CMeshComponent::ApplyDesc(void)
{
	// 裏から見る時は 三角形の向きと法線を反対にする
	if (m_desc.face == Mesh::FACE_INSIDE)
	{
		for (size_t nCnt = 0; nCnt + 2 < m_idx.size(); nCnt += 3)
		{
			std::swap(m_idx[nCnt + 1], m_idx[nCnt + 2]);
		}

		for (auto& v : m_vtx)
		{
			v.nor = -v.nor;
		}
	}

	// UV の繰り返しと色 ( 色はマテリアルで付けるので、頂点の色を使わない時は白 )
	for (auto& v : m_vtx)
	{
		v.tex.x *= m_desc.texRepeat.x;
		v.tex.y *= m_desc.texRepeat.y;
		if (!m_desc.isVertexColor) v.col = COLOR_WHITE;
	}
}
