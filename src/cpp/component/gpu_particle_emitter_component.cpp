//=========================================================
//
// GPUパーティクルのエミッターコンポーネント [ gpu_particle_emitter_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/gpu_particle_emitter_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/camera.h"
#include "core/shader.h"
#include "core/compute_shader.h"
#include "core/texture.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "utility/profiler.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// 設定のおかしな値を直す
	void FixDesc(CGPUParticleEmitterComponent::Desc& desc)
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

	// 4つの float に入れる
	void SetFloat4(float* pOut, const D3DXVECTOR3& v, float w)
	{
		pOut[0] = v.x;
		pOut[1] = v.y;
		pOut[2] = v.z;
		pOut[3] = w;
	}
}

//=========================================================
// コンストラクタ
//=========================================================
CGPUParticleEmitterComponent::CGPUParticleEmitterComponent(const Desc& desc) : CComponent(),
m_pVtxBuffer(nullptr),
m_pComputeBuffer(nullptr),
m_pDrawBuffer(nullptr),
m_pParticleBuffer(nullptr),
m_pParticleUAV(nullptr),
m_pParticleSRV(nullptr),
m_pTransform(nullptr),
m_desc(desc),
m_aEaseTable(),
m_emitterPos(VECTOR3_NULL),
m_fRateCount(0.0f),
m_nTime(0),
m_nPendingBurst(0),
m_nHead(0),
m_nEmitNum(0),
m_nIdleTime(0),
m_nSeed(1),
m_nTexIdx(-1),
m_isEmitting(false)
{
	// 空間情報の行列ができてから出す
	SetPriority(PRIORITY_POSTTRANSFORM);

	FixDesc(m_desc);

	// 粒がまだ無い状態から始める
	m_nIdleTime = m_desc.nLifeMax + 1;
}
//=========================================================
// デストラクタ
//=========================================================
CGPUParticleEmitterComponent::~CGPUParticleEmitterComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CGPUParticleEmitterComponent::Init(void)
{
	// シェーダーへ渡す形が合っているか
	static_assert(sizeof(GPU_PARTICLE) == 48, "GPU_PARTICLE は particle_gpu_cs.hlsl と同じ 48 バイトにする");
	static_assert(sizeof(COMPUTE_BUFFER) % 16 == 0, "定数バッファは16バイト単位にする");
	static_assert(sizeof(DRAW_BUFFER) % 16 == 0, "定数バッファは16バイト単位にする");

	// 位置が必要
	if (!GetOwner()->TryGetComponent(m_pTransform))
	{
		OutputDebugStringA("[CGPUParticleEmitterComponent] CTransformComponent を先に付けてください\n");
		return E_FAIL;
	}

	// 使えない設定のお知らせ
	if (m_desc.pModelName) OutputDebugStringA("[CGPUParticleEmitterComponent] モデルは使えません。四角形で描きます\n");
	if (m_desc.isSort) OutputDebugStringA("[CGPUParticleEmitterComponent] 並べ替えは使えません\n");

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
	cbDesc.Usage = D3D11_USAGE_DEFAULT;
	cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	cbDesc.ByteWidth = sizeof(COMPUTE_BUFFER);
	if (FAILED(pDevice->CreateBuffer(&cbDesc, nullptr, &m_pComputeBuffer))) return E_FAIL;

	cbDesc.ByteWidth = sizeof(DRAW_BUFFER);
	if (FAILED(pDevice->CreateBuffer(&cbDesc, nullptr, &m_pDrawBuffer))) return E_FAIL;

	// 粒の配列
	if (FAILED(CreateParticleBuffer())) return E_FAIL;

	// 変わり方の表・テクスチャ
	MakeEaseTable();
	if (m_desc.pTexName) m_nTexIdx = CManager::GetInstance()->GetTexture()->Register(m_desc.pTexName);

	// 付けた時から出す
	if (m_desc.isPlayOnStart) Play();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CGPUParticleEmitterComponent::Uninit(void)
{
	m_pParticleSRV.Reset();
	m_pParticleUAV.Reset();
	m_pParticleBuffer.Reset();
	m_pDrawBuffer.Reset();
	m_pComputeBuffer.Reset();
	m_pVtxBuffer.Reset();
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CGPUParticleEmitterComponent::Update(void)
{
	if (m_pTransform == nullptr) return;

	// 親も含めた位置と向き
	const D3DXMATRIX& mtxEmitter = m_pTransform->GetMtx();
	m_emitterPos = D3DXVECTOR3(mtxEmitter._41, mtxEmitter._42, mtxEmitter._43);

	// このフレームに出す数
	int nEmit = m_nPendingBurst;
	m_nPendingBurst = 0;

	if (m_isEmitting)
	{
		if (m_desc.fRate <= 0.0f)
		{
			// 出す数が0なら始めの数だけで終わり
			m_isEmitting = false;
		}
		else
		{
			// 端数はためて次のフレームへ
			m_fRateCount += m_desc.fRate;
			const int nRate = static_cast<int>(m_fRateCount);
			m_fRateCount -= static_cast<float>(nRate);
			nEmit += nRate;

			// 出し続ける時間が過ぎたら止める
			m_nTime++;
			if (m_desc.nDuration > 0 && m_nTime >= m_desc.nDuration) m_isEmitting = false;
		}
	}

	// 配列より多くは出せない
	nEmit = (std::min)(nEmit, m_desc.nMaxParticle);
	m_nEmitNum = nEmit;

	// 粒が残っている間だけ GPU で動かす
	if (nEmit > 0)
	{
		m_nIdleTime = 0;
	}
	else if (m_nIdleTime <= m_desc.nLifeMax)
	{
		m_nIdleTime++;
	}

	if (m_nIdleTime <= m_desc.nLifeMax) Dispatch(nEmit, mtxEmitter);

	// 出し終わって粒も無くなったら消える
	if (m_desc.isDeathOnEnd && !IsAlive()) GetOwner()->SetDeath();
}
//=========================================================
// 描画処理
//=========================================================
void CGPUParticleEmitterComponent::Draw(void)
{
	// 粒が全部消えた後は描かない
	if (m_nIdleTime > m_desc.nLifeMax || m_pParticleSRV.Get() == nullptr) return;

	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr) return;

	CProfiler::CScope scope("GPUパーティクル描画");

	// ビュー行列の回転の逆 = カメラの右・上
	const D3DXMATRIX& mtxView = pCamera->GetView();
	D3DXVECTOR3 right(mtxView._11, mtxView._21, mtxView._31);
	D3DXVECTOR3 up(mtxView._12, mtxView._22, mtxView._32);

	// 縦向きのまま横だけ向く時は、右を水平にして上を真上にする
	if (m_desc.isLockY)
	{
		right.y = 0.0f;
		if (D3DXVec3LengthSq(&right) < 0.0001f) right = D3DXVECTOR3(1.0f, 0.0f, 0.0f);
		D3DXVec3Normalize(&right, &right);
		up = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	}

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// 描画の値
	DRAW_BUFFER buffer = {};
	SetFloat4(buffer.aRight, right, 0.0f);
	SetFloat4(buffer.aUp, up, 0.0f);
	buffer.startCol = m_desc.startCol;
	buffer.endCol = m_desc.endCol;
	SetFloat4(buffer.aOffset, m_desc.isWorldSpace ? VECTOR3_NULL : m_emitterPos, 0.0f);
	buffer.fEndScale = m_desc.fEndScale;
	buffer.fAlphaClip = m_desc.fAlphaClip;
	buffer.nDivX = static_cast<UINT>(m_desc.nDivX);
	buffer.nDivY = static_cast<UINT>(m_desc.nDivY);
	buffer.nRandomFrame = m_desc.isRandomFrame ? 1 : 0;
	std::copy(m_aEaseTable.begin(), m_aEaseTable.end(), buffer.aEaseTable);
	pContext->UpdateSubresource(m_pDrawBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	ID3D11Buffer* pDrawBuffer = m_pDrawBuffer.Get();
	pContext->VSSetConstantBuffers(Config::DRAW_SLOT, 1, &pDrawBuffer);
	pContext->PSSetConstantBuffers(Config::DRAW_SLOT, 1, &pDrawBuffer);

	// GPU で動かした粒の配列をそのまま読む
	ID3D11ShaderResourceView* pSRV = m_pParticleSRV.Get();
	pContext->VSSetShaderResources(Config::INSTANCE_SLOT, 1, &pSRV);

	// シェーダーとテクスチャ
	pRenderer->GetShaderGPUParticle()->Set(pContext);

	ID3D11ShaderResourceView* pTexture = CManager::GetInstance()->GetTexture()->GetAddress(m_nTexIdx);
	if (pTexture == nullptr) pTexture = pRenderer->GetWhiteTexture();
	pContext->PSSetShaderResources(0, 1, &pTexture);

	// 重ね方・深度は書かない・両面
	pRenderer->SetBlendState(m_desc.blend);
	pRenderer->SetDepthState(CRenderer::DEPTH_NOWRITE);
	pRenderer->SetRasterizerState(CRenderer::RASTER_CULL_NONE);

	// 配列の全部を1回で描く ( 出ていない粒はシェーダーで捨てる )
	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	ID3D11Buffer* pVtxBuffer = m_pVtxBuffer.Get();
	pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &offset);
	pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	pContext->DrawInstanced(Config::NUM_VERTEX, static_cast<UINT>(m_desc.nMaxParticle), 0, 0);

	// 次のフレームの計算で書き込めるように外す
	ID3D11ShaderResourceView* pNullSRV = nullptr;
	pContext->VSSetShaderResources(Config::INSTANCE_SLOT, 1, &pNullSRV);

	// 標準のステートに戻す
	pRenderer->SetBlendState(CRenderer::BLEND_ALPHA);
	pRenderer->SetDepthState(CRenderer::DEPTH_ENABLE);
	pRenderer->SetRasterizerState(CRenderer::RASTER_CULL_BACK);
}
//=========================================================
// 出し始める
//=========================================================
void CGPUParticleEmitterComponent::Play(void)
{
	m_isEmitting = true;
	m_nTime = 0;
	m_fRateCount = 0.0f;
	m_nPendingBurst += m_desc.nBurst;
}
//=========================================================
// 出ている粒を全部消す ( 配列を作り直す )
//=========================================================
void CGPUParticleEmitterComponent::Clear(void)
{
	CreateParticleBuffer();
	m_nHead = 0;
	m_nIdleTime = m_desc.nLifeMax + 1;
}
//=========================================================
// 設定をまとめて変える
//=========================================================
void CGPUParticleEmitterComponent::SetDesc(const Desc& desc)
{
	const int nOldMax = m_desc.nMaxParticle;
	m_desc = desc;
	FixDesc(m_desc);

	// 最大数が変わったら配列を作り直す
	if (m_desc.nMaxParticle != nOldMax) Clear();

	// 変わり方の表・テクスチャ
	MakeEaseTable();
	m_nTexIdx = m_desc.pTexName ? CManager::GetInstance()->GetTexture()->Register(m_desc.pTexName) : -1;
}
//=========================================================
// 次の更新で一度に出す
//=========================================================
void CGPUParticleEmitterComponent::Burst(int nNum)
{
	if (nNum > 0) m_nPendingBurst += nNum;
}
//=========================================================
// 出している最中か、粒が残っているかもしれないか
//=========================================================
bool CGPUParticleEmitterComponent::IsAlive(void) const
{
	return m_isEmitting || m_nPendingBurst > 0 || m_nIdleTime <= m_desc.nLifeMax;
}
//=========================================================
// 粒の配列を作る
//=========================================================
HRESULT CGPUParticleEmitterComponent::CreateParticleBuffer(void)
{
	ID3D11Device* pDevice = CManager::GetInstance()->GetRenderer()->GetDevice();
	if (pDevice == nullptr) return E_FAIL;

	m_pParticleSRV.Reset();
	m_pParticleUAV.Reset();
	m_pParticleBuffer.Reset();

	const UINT nNum = static_cast<UINT>(m_desc.nMaxParticle);

	// GPU だけで読み書きする配列 ( 最初は全部0 = 寿命0 で出ていない )
	std::vector<GPU_PARTICLE> initParticle(nNum);
	for (auto& particle : initParticle) particle = {};

	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(GPU_PARTICLE) * nNum;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;
	desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	desc.StructureByteStride = sizeof(GPU_PARTICLE);

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = initParticle.data();
	if (FAILED(pDevice->CreateBuffer(&desc, &initData, &m_pParticleBuffer))) return E_FAIL;

	// 計算で読み書きするビュー
	D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc = {};
	uavDesc.Format = DXGI_FORMAT_UNKNOWN;
	uavDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
	uavDesc.Buffer.FirstElement = 0;
	uavDesc.Buffer.NumElements = nNum;
	if (FAILED(pDevice->CreateUnorderedAccessView(m_pParticleBuffer.Get(), &uavDesc, &m_pParticleUAV))) return E_FAIL;

	// 描画で読むビュー
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.NumElements = nNum;
	if (FAILED(pDevice->CreateShaderResourceView(m_pParticleBuffer.Get(), &srvDesc, &m_pParticleSRV))) return E_FAIL;

	return S_OK;
}
//=========================================================
// GPU で動かして出す
//=========================================================
void CGPUParticleEmitterComponent::Dispatch(int nEmit, const D3DXMATRIX& mtxEmitter)
{
	if (m_pParticleUAV.Get() == nullptr) return;

	CRenderer* pRenderer = CManager::GetInstance()->GetRenderer();
	CComputeShader* pUpdate = pRenderer->GetComputeParticleUpdate();
	CComputeShader* pEmit = pRenderer->GetComputeParticleEmit();
	if (pUpdate == nullptr || pEmit == nullptr) return;

	CProfiler::CScope scope("GPUパーティクル計算");

	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();

	// 出す向き ( エミッターの向きで回す )
	D3DXVECTOR3 dir;
	D3DXVec3TransformNormal(&dir, &m_desc.dir, &mtxEmitter);
	if (D3DXVec3LengthSq(&dir) < 0.000001f) dir = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	D3DXVec3Normalize(&dir, &dir);

	// 計算の値 ( 動かす・出すの両方で使う )
	COMPUTE_BUFFER buffer = {};
	SetFloat4(buffer.aEmitterPos, m_desc.isWorldSpace ? m_emitterPos : VECTOR3_NULL, 0.0f);
	SetFloat4(buffer.aAxisX, D3DXVECTOR3(mtxEmitter._11, mtxEmitter._12, mtxEmitter._13), 0.0f);
	SetFloat4(buffer.aAxisY, D3DXVECTOR3(mtxEmitter._21, mtxEmitter._22, mtxEmitter._23), 0.0f);
	SetFloat4(buffer.aAxisZ, D3DXVECTOR3(mtxEmitter._31, mtxEmitter._32, mtxEmitter._33), 0.0f);
	SetFloat4(buffer.aEmitDir, dir, m_desc.fSpread);
	SetFloat4(buffer.aGravity, m_desc.gravity, 1.0f - m_desc.fDrag);
	SetFloat4(buffer.aShapeSize, m_desc.shapeSize, static_cast<float>(m_desc.shape));
	buffer.fSpeedMin = m_desc.fSpeedMin;
	buffer.fSpeedMax = m_desc.fSpeedMax;
	buffer.fSizeMin = m_desc.fSizeMin;
	buffer.fSizeMax = m_desc.fSizeMax;
	buffer.fSpinMin = m_desc.fSpinMin;
	buffer.fSpinMax = m_desc.fSpinMax;
	buffer.fLifeMin = static_cast<float>(m_desc.nLifeMin);
	buffer.fLifeMax = static_cast<float>(m_desc.nLifeMax);
	buffer.nEmitStart = static_cast<UINT>(m_nHead);
	buffer.nEmitCount = static_cast<UINT>(nEmit);
	buffer.nMaxParticle = static_cast<UINT>(m_desc.nMaxParticle);
	buffer.nSeed = m_nSeed++;
	buffer.nRandomRot = m_desc.isRandomRot ? 1 : 0;
	buffer.nNumFrame = static_cast<UINT>(m_desc.nDivX * m_desc.nDivY);
	buffer.nRandomFrame = m_desc.isRandomFrame ? 1 : 0;
	pContext->UpdateSubresource(m_pComputeBuffer.Get(), 0, nullptr, &buffer, 0, 0);

	ID3D11Buffer* pComputeBuffer = m_pComputeBuffer.Get();
	ID3D11UnorderedAccessView* pUAV = m_pParticleUAV.Get();
	pContext->CSSetConstantBuffers(Config::COMPUTE_SLOT, 1, &pComputeBuffer);
	pContext->CSSetUnorderedAccessViews(Config::UAV_SLOT, 1, &pUAV, nullptr);

	// 全部の粒を動かす
	const UINT nMax = static_cast<UINT>(m_desc.nMaxParticle);
	pUpdate->Set(pContext);
	pContext->Dispatch((nMax + Config::UPDATE_THREAD - 1) / Config::UPDATE_THREAD, 1, 1);

	// 出す ( 動かした後なので、出た粒はこのフレームは動かない )
	if (nEmit > 0)
	{
		pEmit->Set(pContext);
		pContext->Dispatch((static_cast<UINT>(nEmit) + Config::EMIT_THREAD - 1) / Config::EMIT_THREAD, 1, 1);

		// 次に書き込む番号 ( 端まで行ったら最初へ )
		m_nHead = (m_nHead + nEmit) % m_desc.nMaxParticle;
	}

	// 描画で読めるように外す
	ID3D11UnorderedAccessView* pNullUAV = nullptr;
	pContext->CSSetUnorderedAccessViews(Config::UAV_SLOT, 1, &pNullUAV, nullptr);
	pContext->CSSetShader(nullptr, nullptr, 0);
}
//=========================================================
// 変わり方の表を作る ( シェーダーでイージングを計算しなくて済むように )
//=========================================================
void CGPUParticleEmitterComponent::MakeEaseTable(void)
{
	for (int nCnt = 0; nCnt < Config::NUM_EASE; nCnt++)
	{
		const float fRate = static_cast<float>(nCnt) / static_cast<float>(Config::NUM_EASE - 1);
		m_aEaseTable[nCnt] = Tween::Ease(m_desc.ease, fRate);
	}
}
