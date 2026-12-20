//=========================================================
//
// ビルボード処理 [ billboard_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/billboard_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/camera.h"
#include "core/shader.h"
#include "core/texture.h"
#include "object/game_object.h"
#include "component/transform_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CBillboardComponent::CBillboardComponent(const D3DXVECTOR2& size, const D3DXCOLOR& col, const char* pTexName, bool isLockY) : CComponent(),
m_pVtxBuffer(nullptr),
m_pWorldBuffer(nullptr),
m_pEffectBuffer(nullptr),
m_pTransform(nullptr),
m_param{},
m_uv0(0.0f, 0.0f),
m_uv1(1.0f, 1.0f),
m_texName(pTexName ? pTexName : ""),
m_nTexIdx(-1)
{
	m_param.size = size;
	m_param.col = col;
	m_param.isLockY = isLockY;
}
//=========================================================
// デストラクタ
//=========================================================
CBillboardComponent::~CBillboardComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CBillboardComponent::Init(void)
{
	// 位置が必要
	if (!GetOwner()->TryGetComponent(m_pTransform))
	{
		OutputDebugStringA("[CBillboardComponent] CTransformComponent を先に付けてください\n");
		return E_FAIL;
	}

	ID3D11Device* pDevice = CManager::GetInstance()->GetRenderer()->GetDevice();

	// 大きさ1の四角形
	VERTEX_3D aVtx[Config::NUM_VERTEX] = {};
	aVtx[0].pos = D3DXVECTOR3(-HALF, HALF, 0.0f);
	aVtx[1].pos = D3DXVECTOR3(HALF, HALF, 0.0f);
	aVtx[2].pos = D3DXVECTOR3(-HALF, -HALF, 0.0f);
	aVtx[3].pos = D3DXVECTOR3(HALF, -HALF, 0.0f);
	aVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
	aVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
	aVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
	aVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);
	for (auto& vtx : aVtx)
	{
		vtx.nor = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
		vtx.col = COLOR_WHITE;
	}

	D3D11_BUFFER_DESC vtxDesc = {};
	vtxDesc.ByteWidth = sizeof(VERTEX_3D) * Config::NUM_VERTEX;
	vtxDesc.Usage = D3D11_USAGE_IMMUTABLE;
	vtxDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = aVtx;
	if (FAILED(pDevice->CreateBuffer(&vtxDesc, &initData, &m_pVtxBuffer))) return E_FAIL;

	// 定数バッファ
	D3D11_BUFFER_DESC cbDesc = {};
	cbDesc.Usage = D3D11_USAGE_DEFAULT;
	cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	cbDesc.ByteWidth = sizeof(D3DXMATRIX);
	if (FAILED(pDevice->CreateBuffer(&cbDesc, nullptr, &m_pWorldBuffer))) return E_FAIL;

	cbDesc.ByteWidth = sizeof(EFFECT_BUFFER);
	if (FAILED(pDevice->CreateBuffer(&cbDesc, nullptr, &m_pEffectBuffer))) return E_FAIL;

	// テクスチャ
	if (!m_texName.empty()) SetTexture(m_texName.c_str());

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CBillboardComponent::Uninit(void)
{
	m_pEffectBuffer.Reset();
	m_pWorldBuffer.Reset();
	m_pVtxBuffer.Reset();
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CBillboardComponent::Update(void)
{

}
//=========================================================
// 描画処理
//=========================================================
void CBillboardComponent::Draw(void)
{
	// 透明なら描かない
	if (m_param.col.a <= 0.0f) return;

	// カメラを向く行列
	D3DXMATRIX mtxWorld;
	if (!CalcMatrix(mtxWorld)) return;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// ワールド行列
	D3DXMatrixTranspose(&mtxWorld, &mtxWorld);
	pContext->UpdateSubresource(m_pWorldBuffer.Get(), 0, nullptr, &mtxWorld, 0, 0);

	// 色・UV・描かない透明度
	EFFECT_BUFFER effect = {};
	effect.col = m_param.col;
	effect.aUV[0] = m_uv0.x;
	effect.aUV[1] = m_uv0.y;
	effect.aUV[2] = m_uv1.x - m_uv0.x;
	effect.aUV[3] = m_uv1.y - m_uv0.y;
	effect.fAlphaClip = m_param.fAlphaClip;
	pContext->UpdateSubresource(m_pEffectBuffer.Get(), 0, nullptr, &effect, 0, 0);

	ID3D11Buffer* pWorldBuffer = m_pWorldBuffer.Get();
	ID3D11Buffer* pEffectBuffer = m_pEffectBuffer.Get();
	pContext->VSSetConstantBuffers(Config::WORLD_SLOT, 1, &pWorldBuffer);
	pContext->VSSetConstantBuffers(Config::EFFECT_SLOT, 1, &pEffectBuffer);
	pContext->PSSetConstantBuffers(Config::EFFECT_SLOT, 1, &pEffectBuffer);

	// シェーダーとテクスチャ
	pRenderer->GetShaderEffect()->Set(pContext);

	ID3D11ShaderResourceView* pTexture = CManager::GetInstance()->GetTexture()->GetAddress(m_nTexIdx);
	if (pTexture == nullptr) pTexture = pRenderer->GetWhiteTexture();
	pContext->PSSetShaderResources(0, 1, &pTexture);

	// 重ね方・深度・両面
	pRenderer->SetBlendState(m_param.blend);
	pRenderer->SetDepthState(m_param.depth);
	pRenderer->SetRasterizerState(CRenderer::RASTER_CULL_NONE);

	// 描画
	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	ID3D11Buffer* pVtxBuffer = m_pVtxBuffer.Get();
	pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &offset);
	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	pContext->Draw(Config::NUM_VERTEX, 0);

	// 標準のステートに戻す
	pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);
	pRenderer->SetDepthState(CRenderer::DEPTH_ENABLE);
	pRenderer->SetRasterizerState(CRenderer::RASTER_CULL_BACK);
}
//=========================================================
// テクスチャの設定
//=========================================================
void CBillboardComponent::SetTexture(const char* pFileName)
{
	m_nTexIdx = CManager::GetInstance()->GetTexture()->Register(pFileName);
}
//=========================================================
// UV の設定
//=========================================================
void CBillboardComponent::SetUV(const D3DXVECTOR2& uv0, const D3DXVECTOR2& uv1)
{
	m_uv0 = uv0;
	m_uv1 = uv1;
}
//=========================================================
// 連番画像の1コマにする
//=========================================================
void CBillboardComponent::SetSprite(int nDivX, int nDivY, int nFrame)
{
	if (nDivX < 1 || nDivY < 1) return;

	// 最後まで行ったら最初へ
	const int nNumFrame = nDivX * nDivY;
	nFrame %= nNumFrame;
	if (nFrame < 0) nFrame += nNumFrame;

	// 左上から右へ、行の終わりで次の行へ
	const float fW = 1.0f / nDivX;
	const float fH = 1.0f / nDivY;
	const float fU = (nFrame % nDivX) * fW;
	const float fV = (nFrame / nDivX) * fH;
	SetUV(D3DXVECTOR2(fU, fV), D3DXVECTOR2(fU + fW, fV + fH));
}
//=========================================================
// カメラを向く行列を作る
//=========================================================
bool CBillboardComponent::CalcMatrix(D3DXMATRIX& outMtx) const
{
	if (m_pTransform == nullptr) return false;

	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr) return false;

	// 親も含めた位置
	const D3DXMATRIX& mtxOwner = m_pTransform->GetMtx();
	const D3DXVECTOR3 pos(mtxOwner._41, mtxOwner._42, mtxOwner._43);

	// 遠すぎる時は描かない
	if (m_param.fDrawRange > 0.0f)
	{
		const D3DXVECTOR3 diff = pCamera->GetPosV() - pos;
		if (D3DXVec3LengthSq(&diff) > m_param.fDrawRange * m_param.fDrawRange) return false;
	}

	// ビュー行列の回転の逆
	const D3DXMATRIX& mtxView = pCamera->GetView();
	D3DXVECTOR3 right(mtxView._11, mtxView._21, mtxView._31);
	D3DXVECTOR3 up(mtxView._12, mtxView._22, mtxView._32);
	D3DXVECTOR3 front(mtxView._13, mtxView._23, mtxView._33);

	// 縦向きのまま横だけ向く時は、右を水平にして上を真上にする
	if (m_param.isLockY)
	{
		right.y = 0.0f;
		if (D3DXVec3LengthSq(&right) < 0.0001f) right = D3DXVECTOR3(1.0f, 0.0f, 0.0f);
		D3DXVec3Normalize(&right, &right);
		up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
		D3DXVec3Cross(&front, &right, &up);
	}

	D3DXMATRIX mtxBillboard;
	D3DXMatrixIdentity(&mtxBillboard);
	mtxBillboard._11 = right.x; mtxBillboard._12 = right.y; mtxBillboard._13 = right.z;
	mtxBillboard._21 = up.x;    mtxBillboard._22 = up.y;    mtxBillboard._23 = up.z;
	mtxBillboard._31 = front.x; mtxBillboard._32 = front.y; mtxBillboard._33 = front.z;

	// 画面のピクセル数で決める時は、カメラからの奥行きで1ピクセルの大きさを出す
	float fPixel = 1.0f;
	if (m_param.isScreenSize)
	{
		const float fDepth = pos.x * mtxView._13 + pos.y * mtxView._23 + pos.z * mtxView._33 + mtxView._43;
		if (fDepth <= 0.0f) return false;	// カメラの後ろ

		const D3DXMATRIX& mtxProj = pCamera->GetProjection();
		fPixel = 2.0f * fDepth / (mtxProj._22 * SCREEN_HEIGHT);
	}

	// 大きさ
	const D3DXVECTOR3& scale = m_pTransform->GetParameter().scale;
	D3DXMATRIX mtxScale, mtxRot, mtxTrans;
	D3DXMatrixScaling(&mtxScale, m_param.size.x * scale.x * fPixel, m_param.size.y * scale.y * fPixel, 1.0f);
	D3DXMatrixRotationZ(&mtxRot, m_param.fRotation);
	D3DXMatrixTranslation(&mtxTrans, pos.x, pos.y, pos.z);

	outMtx = mtxScale * mtxRot * mtxBillboard * mtxTrans;
	return true;
}
