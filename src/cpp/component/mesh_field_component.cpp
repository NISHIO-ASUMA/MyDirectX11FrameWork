//=========================================================
//
// メッシュフィールドのコンポーネント [ mesh_field_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/mesh_field_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include <algorithm>
#include "core/manager.h"
#include "core/renderer.h"
#include "core/shader.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/rigidbody_component.h"
#include "physics/collider_shape.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace FIELDINFO
{
	constexpr float BoxThickness = 100.0f;	// 平らな時の箱の厚み ( 速く落ちてもすり抜けないように )
}

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// 整数の座標から 0～1 の乱数を作る
	float Hash(int nX, int nZ, unsigned int nSeed)
	{
		unsigned int nHash = static_cast<unsigned int>(nX) * 374761393u + static_cast<unsigned int>(nZ) * 668265263u + nSeed * 2246822519u;
		nHash = (nHash ^ (nHash >> 13)) * 1274126177u;
		nHash ^= nHash >> 16;
		return static_cast<float>(nHash & 0xffffff) / static_cast<float>(0xffffff);
	}

	// なめらかなノイズ ( -1～1 )
	float ValueNoise(float fX, float fZ, unsigned int nSeed)
	{
		const float fFloorX = floorf(fX);
		const float fFloorZ = floorf(fZ);
		const int nX = static_cast<int>(fFloorX);
		const int nZ = static_cast<int>(fFloorZ);

		// マスの中の割合をなめらかにする
		float fRateX = fX - fFloorX;
		float fRateZ = fZ - fFloorZ;
		fRateX = fRateX * fRateX * (3.0f - 2.0f * fRateX);
		fRateZ = fRateZ * fRateZ * (3.0f - 2.0f * fRateZ);

		// 4つの角の値をまぜる
		const float fTop = Hash(nX, nZ, nSeed) + (Hash(nX + 1, nZ, nSeed) - Hash(nX, nZ, nSeed)) * fRateX;
		const float fBottom = Hash(nX, nZ + 1, nSeed) + (Hash(nX + 1, nZ + 1, nSeed) - Hash(nX, nZ + 1, nSeed)) * fRateX;

		return (fTop + (fBottom - fTop) * fRateZ) * 2.0f - 1.0f;
	}

	// 今ある地面の一覧 ( FindField で使う )
	std::vector<CMeshFieldComponent*>& GetFieldList(void)
	{
		static std::vector<CMeshFieldComponent*> list;
		return list;
	}
}

//=========================================================
// コンストラクタ
//=========================================================
CMeshFieldComponent::CMeshFieldComponent(const Mesh::FieldParam& field, const Mesh::Desc& desc) : CMeshComponent(desc),
m_field(field),
m_heights(),
m_waves(),
m_pWaveBuffer(nullptr)
{
	// 分割数を範囲内にする
	m_field.nDivX = Mesh::ClampDiv(m_field.nDivX);
	m_field.nDivZ = Mesh::ClampDiv(m_field.nDivZ);

	// 起伏は平らで始める
	ResizeHeight();
}
//=========================================================
// デストラクタ
//=========================================================
CMeshFieldComponent::~CMeshFieldComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CMeshFieldComponent::Init(void)
{
	if (FAILED(CMeshComponent::Init())) return E_FAIL;

	// 波の定数バッファの生成
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(WaveBuffer);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	if (FAILED(CManager::GetInstance()->GetRenderer()->GetDevice()->CreateBuffer(&desc, nullptr, &m_pWaveBuffer))) return E_FAIL;

	// 地面の一覧に入れる
	GetFieldList().push_back(this);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CMeshFieldComponent::Uninit(void)
{
	// 地面の一覧から外す
	std::vector<CMeshFieldComponent*>& list = GetFieldList();
	list.erase(std::remove(list.begin(), list.end(), this), list.end());

	m_waves.clear();
	m_pWaveBuffer.Reset();
	CMeshComponent::Uninit();
}
//=========================================================
// 更新処理
//=========================================================
void CMeshFieldComponent::Update(void)
{
	// UV を流すなど共通の更新
	CMeshComponent::Update();

	// 時間を進めて、終わった波を消す
	for (Wave& wave : m_waves)
	{
		wave.nTime++;
	}
	m_waves.erase(std::remove_if(m_waves.begin(), m_waves.end(),
		[](const Wave& wave) { return wave.nTime >= wave.param.nLife; }), m_waves.end());
}
//=========================================================
// 分割数の設定
//=========================================================
void CMeshFieldComponent::SetDiv(int nDivX, int nDivZ)
{
	m_field.nDivX = Mesh::ClampDiv(nDivX);
	m_field.nDivZ = Mesh::ClampDiv(nDivZ);

	// 頂点の数が変わるので起伏と波は作り直し
	m_heights.clear();
	m_waves.clear();
	ResizeHeight();
	RequestRebuild();
}
//=========================================================
// 1マスの大きさの設定
//=========================================================
void CMeshFieldComponent::SetBlockSize(const D3DXVECTOR2& blockSize)
{
	m_field.blockSize = blockSize;
	RequestRebuild();
}
//=========================================================
// 頂点の高さの設定
//=========================================================
void CMeshFieldComponent::SetHeight(int nX, int nZ, float fHeight)
{
	if (!IsInRange(nX, nZ)) return;

	m_heights[GetVtxIdx(nX, nZ)] = fHeight;
	RequestRebuild();
}
//=========================================================
// 頂点の高さを足す
//=========================================================
void CMeshFieldComponent::AddHeight(int nX, int nZ, float fHeight)
{
	if (!IsInRange(nX, nZ)) return;

	m_heights[GetVtxIdx(nX, nZ)] += fHeight;
	RequestRebuild();
}
//=========================================================
// 起伏を消す
//=========================================================
void CMeshFieldComponent::ClearHeight(void)
{
	std::fill(m_heights.begin(), m_heights.end(), 0.0f);
	RequestRebuild();
}
//=========================================================
// 丘・くぼみを足す
//=========================================================
void CMeshFieldComponent::AddHill(const Mesh::HillParam& hill)
{
	if (hill.fRadius <= 0.0f) return;

	for (int nZ = 0; nZ <= m_field.nDivZ; nZ++)
	{
		for (int nX = 0; nX <= m_field.nDivX; nX++)
		{
			// 中心からの距離
			const D3DXVECTOR2 diff = GetVertexXZ(nX, nZ) - hill.center;
			const float fDist = sqrtf(diff.x * diff.x + diff.y * diff.y);
			if (fDist >= hill.fRadius) continue;

			// 中心が一番高く、端で0になる ( cos でなめらかに )
			const float fRate = (1.0f + cosf(D3DX_PI * fDist / hill.fRadius)) * HALF;
			m_heights[GetVtxIdx(nX, nZ)] += hill.fHeight * fRate;
		}
	}

	RequestRebuild();
}
//=========================================================
// ノイズの起伏を足す
//=========================================================
void CMeshFieldComponent::AddNoise(const Mesh::NoiseParam& noise)
{
	if (noise.fAmplitude == 0.0f || noise.nOctave <= 0) return;

	for (int nZ = 0; nZ <= m_field.nDivZ; nZ++)
	{
		for (int nX = 0; nX <= m_field.nDivX; nX++)
		{
			const D3DXVECTOR2 xz = GetVertexXZ(nX, nZ);

			// 細かさを倍・強さを半分にしながら重ねる
			float fValue = 0.0f;
			float fTotal = 0.0f;
			float fScale = noise.fScale;
			float fPower = 1.0f;
			for (int nCnt = 0; nCnt < noise.nOctave; nCnt++)
			{
				fValue += ValueNoise(xz.x * fScale, xz.y * fScale, noise.nSeed + static_cast<unsigned int>(nCnt)) * fPower;
				fTotal += fPower;
				fScale *= 2.0f;
				fPower *= HALF;
			}

			m_heights[GetVtxIdx(nX, nZ)] += noise.fAmplitude * (fValue / fTotal);
		}
	}

	RequestRebuild();
}
//=========================================================
// 円の中を同じ高さにする
//=========================================================
void CMeshFieldComponent::Flatten(const D3DXVECTOR2& center, float fRadius, float fHeight)
{
	if (fRadius <= 0.0f) return;

	// 外側の2割はなめらかにつなぐ
	const float fInner = fRadius * 0.8f;

	for (int nZ = 0; nZ <= m_field.nDivZ; nZ++)
	{
		for (int nX = 0; nX <= m_field.nDivX; nX++)
		{
			const D3DXVECTOR2 diff = GetVertexXZ(nX, nZ) - center;
			const float fDist = sqrtf(diff.x * diff.x + diff.y * diff.y);
			if (fDist >= fRadius) continue;

			float& fVtxHeight = m_heights[GetVtxIdx(nX, nZ)];

			// 内側はそのまま、外側は元の高さとまぜる
			float fRate = 1.0f;
			if (fDist > fInner)
			{
				const float fT = 1.0f - (fDist - fInner) / (fRadius - fInner);
				fRate = fT * fT * (3.0f - 2.0f * fT);
			}

			fVtxHeight += (fHeight - fVtxHeight) * fRate;
		}
	}

	RequestRebuild();
}
//=========================================================
// 当たり判定へ反映
//=========================================================
bool CMeshFieldComponent::RebuildCollider(void)
{
	CRigidBodyComponent* pRigidBody = nullptr;
	if (!GetOwner()->TryGetComponent(pRigidBody)) return false;

	return pRigidBody->SetShape(CreateColliderShape());
}
//=========================================================
// 当たり判定の形 ( 波は入れない )
//=========================================================
ColliderShape CMeshFieldComponent::CreateColliderShape(void)
{
	// 平らなら箱1個で済ませる ( 上の面を地面の高さに合わせる )
	const float fHeight = m_heights.front();
	const bool isFlat = std::all_of(m_heights.begin(), m_heights.end(), [fHeight](float fValue) { return fValue == fHeight; });
	if (isFlat)
	{
		const D3DXVECTOR2 size = GetSize();
		return ColliderShape::BoxFromSize(D3DXVECTOR3(size.x, FIELDINFO::BoxThickness, size.y),
			D3DXVECTOR3(0.0f, fHeight - FIELDINFO::BoxThickness * HALF, 0.0f));
	}

	// インデックスは今の形の物を使う
	ApplyRebuild();

	// 頂点は波を入れない高さで作る ( BuildMesh と同じ並び )
	std::vector<D3DXVECTOR3> positions;
	positions.reserve(static_cast<size_t>(m_field.nDivX + 1) * (m_field.nDivZ + 1));
	for (int nZ = 0; nZ <= m_field.nDivZ; nZ++)
	{
		for (int nX = 0; nX <= m_field.nDivX; nX++)
		{
			positions.push_back(GetVertexPos(nX, nZ, false));
		}
	}

	return ColliderShape::Triangles(positions, GetIndices());
}
//=========================================================
// 波を起こす
//=========================================================
void CMeshFieldComponent::AddWave(const D3DXVECTOR3& pos, const Mesh::WaveParam& wave)
{
	if (wave.nLife <= 0 || wave.fWaveLength <= 0.0f || wave.nNumWave <= 0) return;

	// 中心をローカルの XZ にする
	const D3DXMATRIX mtxWorld = GetWorldMtx();
	D3DXMATRIX mtxInv;
	D3DXMatrixInverse(&mtxInv, nullptr, &mtxWorld);
	D3DXVECTOR3 local;
	D3DXVec3TransformCoord(&local, &pos, &mtxInv);

	Wave newWave;
	newWave.center = D3DXVECTOR2(local.x, local.z);
	newWave.param = wave;
	newWave.nTime = 0;

	// 多すぎる時は一番古い波を消す
	if (static_cast<int>(m_waves.size()) >= Mesh::MAX_WAVE) m_waves.erase(m_waves.begin());
	m_waves.push_back(newWave);
}
//=========================================================
// 波を消す
//=========================================================
void CMeshFieldComponent::ClearWave(void)
{
	m_waves.clear();
}
//=========================================================
// その場所の地面の高さ
//=========================================================
bool CMeshFieldComponent::GetHeightAt(const D3DXVECTOR3& pos, float& outHeight) const
{
	return CalcHeightAt(pos, true, outHeight);
}
//=========================================================
// その場所の波を入れない地面の高さ
//=========================================================
bool CMeshFieldComponent::GetBaseHeightAt(const D3DXVECTOR3& pos, float& outHeight) const
{
	return CalcHeightAt(pos, false, outHeight);
}
//=========================================================
// 位置の下にある地面を探す
//=========================================================
CMeshFieldComponent* CMeshFieldComponent::FindField(const D3DXVECTOR3& pos)
{
	CMeshFieldComponent* pResult = nullptr;
	float fBest = 0.0f;

	for (CMeshFieldComponent* pField : GetFieldList())
	{
		float fHeight = 0.0f;
		if (!pField->GetHeightAt(pos, fHeight)) continue;

		// 重なっていたら一番高い地面
		if (pResult == nullptr || fHeight > fBest)
		{
			pResult = pField;
			fBest = fHeight;
		}
	}

	return pResult;
}
//=========================================================
// その場所の高さ ( 波を入れるか )
//=========================================================
bool CMeshFieldComponent::CalcHeightAt(const D3DXVECTOR3& pos, bool isWave, float& outHeight) const
{
	Cell cell;
	D3DXVECTOR3 local;
	if (!FindCell(pos, cell, local)) return false;

	// マスの4つの角の高さ
	const float fLT = GetVertexPos(cell.nX, cell.nZ, isWave).y;
	const float fRT = GetVertexPos(cell.nX + 1, cell.nZ, isWave).y;
	const float fLB = GetVertexPos(cell.nX, cell.nZ + 1, isWave).y;
	const float fRB = GetVertexPos(cell.nX + 1, cell.nZ + 1, isWave).y;

	// 描いている三角形と同じ分け方で高さを出す
	if (cell.fRateX + cell.fRateZ <= 1.0f)
	{
		// 奥の左・奥の右・手前の左 の三角形
		local.y = fLT + (fRT - fLT) * cell.fRateX + (fLB - fLT) * cell.fRateZ;
	}
	else
	{
		// 奥の右・手前の右・手前の左 の三角形
		local.y = fRB + (fLB - fRB) * (1.0f - cell.fRateX) + (fRT - fRB) * (1.0f - cell.fRateZ);
	}

	// ワールドへ戻す
	const D3DXMATRIX mtxWorld = GetWorldMtx();
	D3DXVECTOR3 world;
	D3DXVec3TransformCoord(&world, &local, &mtxWorld);
	outHeight = world.y;

	return true;
}
//=========================================================
// その場所の地面の向き
//=========================================================
bool CMeshFieldComponent::GetNormalAt(const D3DXVECTOR3& pos, D3DXVECTOR3& outNor) const
{
	Cell cell;
	D3DXVECTOR3 local;
	if (!FindCell(pos, cell, local)) return false;

	const D3DXVECTOR3 posLT = GetVertexPos(cell.nX, cell.nZ);
	const D3DXVECTOR3 posRT = GetVertexPos(cell.nX + 1, cell.nZ);
	const D3DXVECTOR3 posLB = GetVertexPos(cell.nX, cell.nZ + 1);
	const D3DXVECTOR3 posRB = GetVertexPos(cell.nX + 1, cell.nZ + 1);

	// 入っている三角形の面の向き ( 時計回りが表 )
	D3DXVECTOR3 edge1, edge2;
	if (cell.fRateX + cell.fRateZ <= 1.0f)
	{
		edge1 = posRT - posLT;
		edge2 = posLB - posLT;
	}
	else
	{
		edge1 = posRB - posRT;
		edge2 = posLB - posRT;
	}

	D3DXVECTOR3 nor;
	D3DXVec3Cross(&nor, &edge1, &edge2);

	// ワールドの向きへ
	const D3DXMATRIX mtxWorld = GetWorldMtx();
	D3DXVec3TransformNormal(&nor, &nor, &mtxWorld);
	D3DXVec3Normalize(&outNor, &nor);

	return true;
}
//=========================================================
// 頂点の高さの取得
//=========================================================
float CMeshFieldComponent::GetHeight(int nX, int nZ) const
{
	if (!IsInRange(nX, nZ)) return 0.0f;

	return m_heights[GetVtxIdx(nX, nZ)];
}
//=========================================================
// 全体の大きさの取得
//=========================================================
D3DXVECTOR2 CMeshFieldComponent::GetSize(void) const
{
	return D3DXVECTOR2(m_field.blockSize.x * m_field.nDivX, m_field.blockSize.y * m_field.nDivZ);
}
//=========================================================
// 形の頂点とインデックスを作る
//=========================================================
void CMeshFieldComponent::BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx)
{
	const int nDivX = m_field.nDivX;
	const int nDivZ = m_field.nDivZ;
	const int nNumX = nDivX + 1;	// 横の頂点数
	const int nNumZ = nDivZ + 1;	// 奥の頂点数

	// 頂点 ( 奥の左から右へ、手前へ向かって並べる )
	outVtx.resize(static_cast<size_t>(nNumX) * nNumZ);
	for (int nZ = 0; nZ < nNumZ; nZ++)
	{
		for (int nX = 0; nX < nNumX; nX++)
		{
			VERTEX_3D& vtx = outVtx[GetVtxIdx(nX, nZ)];
			vtx.pos = GetVertexPos(nX, nZ, false);	// 波はシェーダーで足す
			vtx.nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
			vtx.tex = D3DXVECTOR2(static_cast<float>(nX) / nDivX, static_cast<float>(nZ) / nDivZ);
		}
	}

	// インデックス ( 1マス = 三角形2枚 / 上から見て時計回り )
	outIdx.reserve(static_cast<size_t>(nDivX) * nDivZ * 6);
	for (int nZ = 0; nZ < nDivZ; nZ++)
	{
		for (int nX = 0; nX < nDivX; nX++)
		{
			const UINT nLT = static_cast<UINT>(GetVtxIdx(nX, nZ));	// 奥の左
			const UINT nRT = nLT + 1;								// 奥の右
			const UINT nLB = nLT + nNumX;							// 手前の左
			const UINT nRB = nLB + 1;								// 手前の右

			outIdx.push_back(nLT);
			outIdx.push_back(nRT);
			outIdx.push_back(nLB);

			outIdx.push_back(nRT);
			outIdx.push_back(nRB);
			outIdx.push_back(nLB);
		}
	}

	// 起伏に合わせて法線を計算
	CalcNormal(outVtx, outIdx);
}
//=========================================================
// ワールドの位置からマスを探す
//=========================================================
bool CMeshFieldComponent::FindCell(const D3DXVECTOR3& pos, Cell& outCell, D3DXVECTOR3& outLocal) const
{
	// ローカルの位置へ
	const D3DXMATRIX mtxWorld = GetWorldMtx();
	D3DXMATRIX mtxInv;
	D3DXMatrixInverse(&mtxInv, nullptr, &mtxWorld);
	D3DXVec3TransformCoord(&outLocal, &pos, &mtxInv);

	// 奥の左の角から何マス目か
	const D3DXVECTOR2 size = GetSize();
	const float fCellX = (outLocal.x + size.x * HALF) / m_field.blockSize.x;
	const float fCellZ = (size.y * HALF - outLocal.z) / m_field.blockSize.y;

	// 地面の外
	if (fCellX < 0.0f || fCellZ < 0.0f || fCellX > static_cast<float>(m_field.nDivX) || fCellZ > static_cast<float>(m_field.nDivZ)) return false;

	// 右端・手前の端は最後のマスに入れる
	outCell.nX = (std::min)(static_cast<int>(fCellX), m_field.nDivX - 1);
	outCell.nZ = (std::min)(static_cast<int>(fCellZ), m_field.nDivZ - 1);
	outCell.fRateX = fCellX - outCell.nX;
	outCell.fRateZ = fCellZ - outCell.nZ;

	return true;
}
//=========================================================
// 波がある時は波用のシェーダーを使う
//=========================================================
void CMeshFieldComponent::SetShaderLit(CRenderer* pRenderer)
{
	// 波が無ければ普通に描く
	if (m_waves.empty())
	{
		CMeshComponent::SetShaderLit(pRenderer);
		return;
	}

	// 波の値を詰める
	WaveBuffer buffer = {};
	buffer.nNumWave = (std::min)(static_cast<int>(m_waves.size()), Mesh::MAX_WAVE);
	buffer.blockSize = m_field.blockSize;
	for (int nCnt = 0; nCnt < buffer.nNumWave; nCnt++)
	{
		const Wave& wave = m_waves[nCnt];
		WaveData& data = buffer.waves[nCnt];
		data.center = wave.center;
		data.fFront = wave.param.fSpeed * wave.nTime;
		data.fRange = wave.param.fWaveLength * wave.param.nNumWave;
		data.fWaveLength = wave.param.fWaveLength;
		data.fHeight = wave.param.fHeight * CalcWaveTime(wave);
	}

	// 頂点シェーダーの b9 へセット
	ID3D11DeviceContext* pContext = pRenderer->GetDeviceContext();
	pContext->UpdateSubresource(m_pWaveBuffer.Get(), 0, nullptr, &buffer, 0, 0);
	ID3D11Buffer* pBuffer = m_pWaveBuffer.Get();
	pContext->VSSetConstantBuffers(Mesh::WAVE_SLOT, 1, &pBuffer);

	// 波用シェーダーとマテリアル
	pRenderer->GetShaderFieldWave()->Set(pContext);
	pRenderer->SetMaterial(GetDesc().col, GetDesc().emissive);
}
//=========================================================
// 頂点の波の高さ
//=========================================================
float CMeshFieldComponent::CalcWaveHeight(int nX, int nZ) const
{
	const D3DXVECTOR2 xz = GetVertexXZ(nX, nZ);

	float fHeight = 0.0f;
	for (const Wave& wave : m_waves)
	{
		const D3DXVECTOR2 diff = xz - wave.center;
		fHeight += CalcWave(wave, sqrtf(diff.x * diff.x + diff.y * diff.y));
	}

	return fHeight;
}
//=========================================================
// 時間での弱まり方 ( 始めは強いまま、終わりに向けて消える )
//=========================================================
float CMeshFieldComponent::CalcWaveTime(const Wave& wave)
{
	const float fRate = static_cast<float>(wave.nTime) / wave.param.nLife;
	return 1.0f - fRate * fRate;
}
//=========================================================
// 中心からの距離の波の高さ ( field_wave3d.hlsl と同じ式 )
//=========================================================
float CMeshFieldComponent::CalcWave(const Wave& wave, float fDist)
{
	const Mesh::WaveParam& param = wave.param;

	// 先頭からどれだけ後ろか ( 0 で先頭 )
	const float fBehind = param.fSpeed * wave.nTime - fDist;
	const float fLength = param.fWaveLength * param.nNumWave;
	if (fBehind <= 0.0f || fBehind >= fLength) return 0.0f;

	// 先頭は山から始まり、後ろへ行くほど小さくなる
	const float fShape = sinf(D3DX_PI * 2.0f * fBehind / param.fWaveLength);
	const float fFront = (std::min)(fBehind / (param.fWaveLength * 0.25f), 1.0f);
	const float fTail = 1.0f - fBehind / fLength;

	return param.fHeight * fShape * fFront * fTail * CalcWaveTime(wave);
}
//=========================================================
// 頂点の位置 ( ローカル )
//=========================================================
D3DXVECTOR3 CMeshFieldComponent::GetVertexPos(int nX, int nZ, bool isWave) const
{
	const D3DXVECTOR2 xz = GetVertexXZ(nX, nZ);
	float fHeight = GetHeight(nX, nZ);

	// 波を足す
	if (isWave) fHeight += CalcWaveHeight(nX, nZ);

	return D3DXVECTOR3(xz.x, fHeight, xz.y);
}
//=========================================================
// 頂点の XZ ( ローカル )
//=========================================================
D3DXVECTOR2 CMeshFieldComponent::GetVertexXZ(int nX, int nZ) const
{
	const D3DXVECTOR2 size = GetSize();
	return D3DXVECTOR2(-size.x * HALF + m_field.blockSize.x * nX, size.y * HALF - m_field.blockSize.y * nZ);
}
//=========================================================
// ワールド行列
//=========================================================
D3DXMATRIX CMeshFieldComponent::GetWorldMtx(void) const
{
	D3DXMATRIX mtxWorld;
	D3DXMatrixIdentity(&mtxWorld);

	CTransformComponent* pTransform = nullptr;
	if (GetOwner() && GetOwner()->TryGetComponent(pTransform))
	{
		mtxWorld = pTransform->GetMtx();
	}

	return mtxWorld;
}
//=========================================================
// 起伏の数を分割数に合わせる
//=========================================================
void CMeshFieldComponent::ResizeHeight(void)
{
	const size_t nNumVtx = static_cast<size_t>(m_field.nDivX + 1) * (m_field.nDivZ + 1);
	m_heights.resize(nNumVtx, 0.0f);
}
