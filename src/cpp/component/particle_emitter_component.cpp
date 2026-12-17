//=========================================================
//
// パーティクルのエミッターコンポーネント [ particle_emitter_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/particle_emitter_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>

#include "core/manager.h"
#include "core/camera.h"
#include "core/shader.h"
#include "core/texture.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "core/instancing_renderer.h"
#include "manager/model_manager.h"
#include "utility/profiler.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// 設定のおかしな値を直す
	void FixDesc(CParticleEmitterComponent::Desc& desc)
	{
		desc.nMaxParticle = (std::max)(1, desc.nMaxParticle);
		desc.nLifeMin = (std::max)(1, desc.nLifeMin);
		desc.nLifeMax = (std::max)(desc.nLifeMin, desc.nLifeMax);
		desc.fSpeedMax = (std::max)(desc.fSpeedMin, desc.fSpeedMax);
		desc.fSizeMax = (std::max)(desc.fSizeMin, desc.fSizeMax);
		desc.fSpinMax = (std::max)(desc.fSpinMin, desc.fSpinMax);
		desc.nDivX = (std::max)(1, desc.nDivX);
		desc.nDivY = (std::max)(1, desc.nDivY);
		desc.fDrag = (std::min)(1.0f, (std::max)(0.0f, desc.fDrag));
	}
}

//=========================================================
// コンストラクタ
//=========================================================
CParticleEmitterComponent::CParticleEmitterComponent(const Desc& desc) : CComponent(),
m_pVtxBuffer(nullptr),
m_pParticleBuffer(nullptr),
m_pInstanceBuffer(nullptr),
m_pInstanceSRV(nullptr),
m_pTransform(nullptr),
m_desc(desc),
m_particles(),
m_sortList(),
m_random(std::random_device{}()),
m_emitterPos(VECTOR3_NULL),
m_fRateCount(0.0f),
m_nCapacity(0),
m_nTime(0),
m_nPendingBurst(0),
m_nTexIdx(-1),
m_nModelIdx(-1),
m_isEmitting(false)
{
	// 空間情報の行列ができてから出す
	SetPriority(PRIORITY_POSTTRANSFORM);

	FixDesc(m_desc);
}
//=========================================================
// デストラクタ
//=========================================================
CParticleEmitterComponent::~CParticleEmitterComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CParticleEmitterComponent::Init(void)
{
	// シェーダーへ渡す形が合っているか
	static_assert(sizeof(PARTICLE_DATA) == 64, "PARTICLE_DATA は particle3d.hlsl と同じ 64 バイトにする");
	static_assert(sizeof(PARTICLE_BUFFER) % 16 == 0, "定数バッファは16バイト単位にする");

	// 位置が必要
	if (!GetOwner()->TryGetComponent(m_pTransform))
	{
		OutputDebugStringA("[CParticleEmitterComponent] CTransformComponent を先に付けてください\n");
		return E_FAIL;
	}

	ID3D11Device* pDevice = CManager::GetInstance()->GetRenderer()->GetDevice();

	// 大きさ1の四角形 ( ビルボードと同じ )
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
	cbDesc.ByteWidth = sizeof(PARTICLE_BUFFER);
	cbDesc.Usage = D3D11_USAGE_DEFAULT;
	cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(pDevice->CreateBuffer(&cbDesc, nullptr, &m_pParticleBuffer))) return E_FAIL;

	// 粒の配列
	if (FAILED(CreateParticleBuffer(m_desc.nMaxParticle))) return E_FAIL;
	m_particles.reserve(m_desc.nMaxParticle);

	// テクスチャ・モデル
	RegisterResource();

	// 付けた時から出す
	if (m_desc.isPlayOnStart) Play();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CParticleEmitterComponent::Uninit(void)
{
	m_particles.clear();
	m_sortList.clear();
	m_pInstanceSRV.Reset();
	m_pInstanceBuffer.Reset();
	m_pParticleBuffer.Reset();
	m_pVtxBuffer.Reset();
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CParticleEmitterComponent::Update(void)
{
	if (m_pTransform == nullptr) return;

	// 親も含めた位置と向き
	const D3DXMATRIX& mtxEmitter = m_pTransform->GetMtx();
	m_emitterPos = D3DXVECTOR3(mtxEmitter._41, mtxEmitter._42, mtxEmitter._43);

	// 出ている粒を動かす
	UpdateParticle();

	// 一度に出す
	const int nMax = m_desc.nMaxParticle;
	for (int nCnt = 0; nCnt < m_nPendingBurst && GetNumParticle() < nMax; nCnt++) Emit(mtxEmitter);
	m_nPendingBurst = 0;

	// 出し続ける
	if (m_isEmitting)
	{
		// 出す数が0なら始めの数だけで終わり
		if (m_desc.fRate <= 0.0f)
		{
			m_isEmitting = false;
		}
		else
		{
			// 端数はためて次のフレームへ
			m_fRateCount += m_desc.fRate;
			while (m_fRateCount >= 1.0f)
			{
				m_fRateCount -= 1.0f;
				if (GetNumParticle() < nMax) Emit(mtxEmitter);
			}

			// 出し続ける時間が過ぎたら止める
			m_nTime++;
			if (m_desc.nDuration > 0 && m_nTime >= m_desc.nDuration) m_isEmitting = false;
		}
	}

	// 出し終わって粒も無くなったら消える
	if (m_desc.isDeathOnEnd && !IsAlive()) GetOwner()->SetDeath();
}
//=========================================================
// 描画処理
//=========================================================
void CParticleEmitterComponent::Draw(void)
{
	if (m_particles.empty()) return;

	CProfiler::CScope scope("パーティクル描画");

	// モデルか四角形か
	if (m_nModelIdx >= 0)
	{
		DrawModel();
	}
	else
	{
		DrawBillboard();
	}
}
//=========================================================
// 四角形で描く
//=========================================================
void CParticleEmitterComponent::DrawBillboard(void)
{
	if (m_pInstanceBuffer.Get() == nullptr) return;

	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr) return;

	// ビュー行列の回転の逆 = カメラの右・上・前
	const D3DXMATRIX& mtxView = pCamera->GetView();
	D3DXVECTOR3 right(mtxView._11, mtxView._21, mtxView._31);
	D3DXVECTOR3 up(mtxView._12, mtxView._22, mtxView._32);
	const D3DXVECTOR3 front(mtxView._13, mtxView._23, mtxView._33);

	// 縦向きのまま横だけ向く時は、右を水平にして上を真上にする
	if (m_desc.isLockY)
	{
		right.y = 0.0f;
		if (D3DXVec3LengthSq(&right) < 0.0001f) right = D3DXVECTOR3(1.0f, 0.0f, 0.0f);
		D3DXVec3Normalize(&right, &right);
		up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	}

	const int nNumParticle = GetNumParticle();
	const D3DXVECTOR3 offset = m_desc.isWorldSpace ? VECTOR3_NULL : m_emitterPos;

	// 半透明は奥から順に描く ( 加算は順番で見た目が変わらないので並べない )
	const bool isSort = m_desc.isSort && m_desc.blend == CRenderer::BLEND_ALPHA;
	if (isSort)
	{
		const D3DXVECTOR3 camPos = pCamera->GetPosV();
		m_sortList.resize(nNumParticle);
		for (int nCnt = 0; nCnt < nNumParticle; nCnt++)
		{
			const D3DXVECTOR3 diff = m_particles[nCnt].pos + offset - camPos;
			m_sortList[nCnt] = { D3DXVec3Dot(&diff, &front), nCnt };
		}
		std::sort(m_sortList.begin(), m_sortList.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
	}

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// 粒の配列を書き込む
	D3D11_MAPPED_SUBRESOURCE mapped = {};
	if (FAILED(pContext->Map(m_pInstanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return;

	PARTICLE_DATA* pDst = static_cast<PARTICLE_DATA*>(mapped.pData);
	const int nNumFrame = m_desc.nDivX * m_desc.nDivY;
	const float fW = 1.0f / m_desc.nDivX;
	const float fH = 1.0f / m_desc.nDivY;

	for (int nCnt = 0; nCnt < nNumParticle; nCnt++)
	{
		const PARTICLE& particle = m_particles[isSort ? m_sortList[nCnt].second : nCnt];

		// 寿命の進み
		float fRate, fEase;
		CalcLife(particle, fRate, fEase);

		// 大きさ・色
		const float fSize = particle.fSize * (1.0f + (m_desc.fEndScale - 1.0f) * fEase);

		// 連番画像のマス
		int nFrame = particle.nFrame;
		if (!m_desc.isRandomFrame) nFrame = (std::min)(static_cast<int>(fRate * nNumFrame), nNumFrame - 1);

		PARTICLE_DATA& data = pDst[nCnt];
		data.pos = particle.pos + offset;
		data.fRot = particle.fRot;
		data.col = Tween::Lerp(m_desc.startCol, m_desc.endCol, fEase);
		data.aUV[0] = (nFrame % m_desc.nDivX) * fW;
		data.aUV[1] = (nFrame / m_desc.nDivX) * fH;
		data.aUV[2] = fW;
		data.aUV[3] = fH;
		data.size = D3DXVECTOR2(fSize, fSize);
		data.aPadding[0] = data.aPadding[1] = 0.0f;
	}
	pContext->Unmap(m_pInstanceBuffer.Get(), 0);

	// カメラの向きと描かない透明度
	PARTICLE_BUFFER buffer = {};
	buffer.aRight[0] = right.x; buffer.aRight[1] = right.y; buffer.aRight[2] = right.z;
	buffer.aUp[0] = up.x;       buffer.aUp[1] = up.y;       buffer.aUp[2] = up.z;
	buffer.fAlphaClip = m_desc.fAlphaClip;
	pContext->UpdateSubresource(m_pParticleBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	ID3D11Buffer* pParticleBuffer = m_pParticleBuffer.Get();
	pContext->VSSetConstantBuffers(Config::PARTICLE_SLOT, 1, &pParticleBuffer);
	pContext->PSSetConstantBuffers(Config::PARTICLE_SLOT, 1, &pParticleBuffer);

	ID3D11ShaderResourceView* pSRV = m_pInstanceSRV.Get();
	pContext->VSSetShaderResources(Config::INSTANCE_SLOT, 1, &pSRV);

	// シェーダーとテクスチャ
	pRenderer->GetShaderParticle()->Set(pContext);

	ID3D11ShaderResourceView* pTexture = CManager::GetInstance()->GetTexture()->GetAddress(m_nTexIdx);
	if (pTexture == nullptr) pTexture = pRenderer->GetWhiteTexture();
	pContext->PSSetShaderResources(0, 1, &pTexture);

	// 重ね方・深度は書かない・両面
	pRenderer->SetBlendState(m_desc.blend);
	pRenderer->SetDepthState(CRenderer::DEPTH_NOWRITE);
	pRenderer->SetRasterizerState(CRenderer::RASTER_CULL_NONE);

	// 全部の粒を1回で描く
	UINT stride = sizeof(VERTEX_3D);
	UINT vtxOffset = 0;
	ID3D11Buffer* pVtxBuffer = m_pVtxBuffer.Get();
	pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &vtxOffset);
	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	pContext->DrawInstanced(Config::NUM_VERTEX, static_cast<UINT>(nNumParticle), 0, 0);

	// 後の描画に残らないように外す
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	pContext->VSSetShaderResources(Config::INSTANCE_SLOT, 1, &pNullSRV);

	// 標準のステートに戻す
	pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);
	pRenderer->SetDepthState(CRenderer::DEPTH_ENABLE);
	pRenderer->SetRasterizerState(CRenderer::RASTER_CULL_BACK);
}
//=========================================================
// モデルで描く ( CInstancingRenderer へためる )
//=========================================================
void CParticleEmitterComponent::DrawModel(void)
{
	CInstancingRenderer* pInstancing = CInstancingRenderer::GetInstance();
	const D3DXVECTOR3 offset = m_desc.isWorldSpace ? VECTOR3_NULL : m_emitterPos;

	for (const PARTICLE& particle : m_particles)
	{
		// 寿命の進み
		float fRate, fEase;
		CalcLife(particle, fRate, fEase);

		// 大きさが0なら描かない
		const float fScale = particle.fSize * (1.0f + (m_desc.fEndScale - 1.0f) * fEase);
		if (fScale <= 0.0f) continue;

		// 大きさ → 回転 → 位置
		D3DXMATRIX mtxScale, mtxRot;
		D3DXMatrixScaling(&mtxScale, fScale, fScale, fScale);
		D3DXMatrixRotationAxis(&mtxRot, &particle.axis, particle.fRot);

		D3DXMATRIX mtxWorld = mtxScale * mtxRot;
		mtxWorld._41 = particle.pos.x + offset.x;
		mtxWorld._42 = particle.pos.y + offset.y;
		mtxWorld._43 = particle.pos.z + offset.z;

		// 描画番号のリストの最後にまとめて描かれる
		pInstancing->Add(m_nModelIdx, mtxWorld, Tween::Lerp(m_desc.startCol, m_desc.endCol, fEase));
	}
}
//=========================================================
// 寿命の進み ( 0 → 1 ) と変わり方
//=========================================================
void CParticleEmitterComponent::CalcLife(const PARTICLE& particle, float& fRate, float& fEase) const
{
	fRate = 1.0f - static_cast<float>(particle.nLife) / static_cast<float>(particle.nMaxLife);
	fEase = Tween::Ease(m_desc.ease, fRate);
}
//=========================================================
// テクスチャ・モデルの登録
//=========================================================
void CParticleEmitterComponent::RegisterResource(void)
{
	CManager* pManager = CManager::GetInstance();
	m_nTexIdx = m_desc.pTexName ? pManager->GetTexture()->Register(m_desc.pTexName) : -1;
	m_nModelIdx = m_desc.pModelName ? pManager->GetModelManager()->Register(m_desc.pModelName) : -1;
}
//=========================================================
// 出し始める
//=========================================================
void CParticleEmitterComponent::Play(void)
{
	m_isEmitting = true;
	m_nTime = 0;
	m_fRateCount = 0.0f;
	m_nPendingBurst += m_desc.nBurst;
}
//=========================================================
// 次の更新で一度に出す
//=========================================================
void CParticleEmitterComponent::Burst(int nNum)
{
	if (nNum > 0) m_nPendingBurst += nNum;
}
//=========================================================
// 設定をまとめて変える
//=========================================================
void CParticleEmitterComponent::SetDesc(const Desc& desc)
{
	m_desc = desc;
	FixDesc(m_desc);

	// 最大数が増えたら配列を作り直す
	if (m_desc.nMaxParticle > m_nCapacity) CreateParticleBuffer(m_desc.nMaxParticle);

	// 最大数が減ったら多い分を消す
	if (GetNumParticle() > m_desc.nMaxParticle) m_particles.resize(m_desc.nMaxParticle);

	// テクスチャ・モデル
	RegisterResource();
}
//=========================================================
// 粒の配列を作る
//=========================================================
HRESULT CParticleEmitterComponent::CreateParticleBuffer(int nNumParticle)
{
	ID3D11Device* pDevice = CManager::GetInstance()->GetRenderer()->GetDevice();
	if (pDevice == nullptr || nNumParticle <= 0) return E_FAIL;

	m_pInstanceSRV.Reset();
	m_pInstanceBuffer.Reset();
	m_nCapacity = 0;

	// CPU から毎フレーム書き換える配列
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(PARTICLE_DATA) * nNumParticle;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	desc.StructureByteStride = sizeof(PARTICLE_DATA);
	if (FAILED(pDevice->CreateBuffer(&desc, nullptr, &m_pInstanceBuffer))) return E_FAIL;

	// シェーダーで読むためのビュー
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.NumElements = nNumParticle;
	if (FAILED(pDevice->CreateShaderResourceView(m_pInstanceBuffer.Get(), &srvDesc, &m_pInstanceSRV))) return E_FAIL;

	m_nCapacity = nNumParticle;

	return S_OK;
}
//=========================================================
// 粒を動かす・消す
//=========================================================
void CParticleEmitterComponent::UpdateParticle(void)
{
	const float fKeep = 1.0f - m_desc.fDrag;

	for (size_t nCnt = 0; nCnt < m_particles.size();)
	{
		PARTICLE& particle = m_particles[nCnt];

		// 寿命が尽きたら最後の粒と入れ替えて消す
		particle.nLife--;
		if (particle.nLife <= 0)
		{
			particle = m_particles.back();
			m_particles.pop_back();
			continue;
		}

		// 重力・減速・移動・回転
		particle.move += m_desc.gravity;
		particle.move *= fKeep;
		particle.pos += particle.move;
		particle.fRot += particle.fSpin;

		nCnt++;
	}
}
//=========================================================
// 粒を1つ出す
//=========================================================
void CParticleEmitterComponent::Emit(const D3DXMATRIX& mtxEmitter)
{
	// 形の中のどこから出すか
	D3DXVECTOR3 shapePos = VECTOR3_NULL;
	switch (m_desc.shape)
	{
	case Particle::SHAPE_SPHERE:
		// 球の中に入るまで選び直す
		do
		{
			shapePos = D3DXVECTOR3(Random(-1.0f, 1.0f), Random(-1.0f, 1.0f), Random(-1.0f, 1.0f));
		} while (D3DXVec3LengthSq(&shapePos) > 1.0f);
		shapePos *= m_desc.shapeSize.x;
		break;

	case Particle::SHAPE_BOX:
		shapePos = D3DXVECTOR3(
			Random(-m_desc.shapeSize.x, m_desc.shapeSize.x),
			Random(-m_desc.shapeSize.y, m_desc.shapeSize.y),
			Random(-m_desc.shapeSize.z, m_desc.shapeSize.z));
		break;

	default:
		break;
	}

	// エミッターの向き・拡大率で回す
	D3DXVECTOR3 offset;
	D3DXVec3TransformNormal(&offset, &shapePos, &mtxEmitter);

	D3DXVECTOR3 dir;
	D3DXVec3TransformNormal(&dir, &m_desc.dir, &mtxEmitter);
	if (D3DXVec3LengthSq(&dir) < 0.000001f) dir = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	D3DXVec3Normalize(&dir, &dir);

	PARTICLE particle = {};
	particle.pos = m_desc.isWorldSpace ? m_emitterPos + offset : offset;
	particle.move = RandomDir(dir) * Random(m_desc.fSpeedMin, m_desc.fSpeedMax);
	particle.fSize = Random(m_desc.fSizeMin, m_desc.fSizeMax);
	particle.fRot = m_desc.isRandomRot ? Random(0.0f, D3DX_PI * 2.0f) : 0.0f;
	particle.fSpin = Random(m_desc.fSpinMin, m_desc.fSpinMax);
	particle.nLife = Random(m_desc.nLifeMin, m_desc.nLifeMax);
	particle.nMaxLife = particle.nLife;
	particle.nFrame = m_desc.isRandomFrame ? Random(0, m_desc.nDivX * m_desc.nDivY - 1) : 0;
	particle.axis = m_desc.pModelName ? RandomAxis() : D3DXVECTOR3(0.0f, 0.0f, 1.0f);

	m_particles.push_back(particle);
}
//=========================================================
// 向きをばらつかせる
//=========================================================
D3DXVECTOR3 CParticleEmitterComponent::RandomDir(const D3DXVECTOR3& dir)
{
	if (m_desc.fSpread <= 0.0f) return dir;

	// 中心からの角度 ( 面積が同じになるように cos で選ぶ ) と、周りの角度
	const float fCosMin = cosf((std::min)(m_desc.fSpread, D3DX_PI));
	const float fCos = Random(fCosMin, 1.0f);
	const float fSin = sqrtf((std::max)(0.0f, 1.0f - fCos * fCos));
	const float fAround = Random(0.0f, D3DX_PI * 2.0f);

	// dir に直角な2本の軸
	const D3DXVECTOR3 helper = fabsf(dir.y) < 0.99f ? D3DXVECTOR3(0.0f, 1.0f, 0.0f) : D3DXVECTOR3(1.0f, 0.0f, 0.0f);
	D3DXVECTOR3 axisU, axisV;
	D3DXVec3Cross(&axisU, &helper, &dir);
	D3DXVec3Normalize(&axisU, &axisU);
	D3DXVec3Cross(&axisV, &dir, &axisU);

	return axisU * (cosf(fAround) * fSin) + axisV * (sinf(fAround) * fSin) + dir * fCos;
}
//=========================================================
// ばらばらの向きの軸
//=========================================================
D3DXVECTOR3 CParticleEmitterComponent::RandomAxis(void)
{
	const float fZ = Random(-1.0f, 1.0f);
	const float fAround = Random(0.0f, D3DX_PI * 2.0f);
	const float fR = sqrtf((std::max)(0.0f, 1.0f - fZ * fZ));
	return D3DXVECTOR3(fR * cosf(fAround), fR * sinf(fAround), fZ);
}
//=========================================================
// 範囲の乱数
//=========================================================
float CParticleEmitterComponent::Random(float fMin, float fMax)
{
	if (fMax <= fMin) return fMin;
	return std::uniform_real_distribution<float>(fMin, fMax)(m_random);
}
//=========================================================
// 範囲の乱数
//=========================================================
int CParticleEmitterComponent::Random(int nMin, int nMax)
{
	if (nMax <= nMin) return nMin;
	return std::uniform_int_distribution<int>(nMin, nMax)(m_random);
}
