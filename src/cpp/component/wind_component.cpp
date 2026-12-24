//=========================================================
//
// 風の線のコンポーネント [ wind_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/wind_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include <cmath>
#include "component/transform_component.h"
#include "core/camera.h"
#include "core/manager.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace WINDINFO
{
	constexpr float SpeedRate = 0.25f;		// 速さの変わり方 ( 小さいほどゆっくり変わる )
	constexpr float WarpDistance = 60.0f;	// 1フレームでこれより動いたら、ワープしたとみなす
	constexpr float HeadTime = 0.7f;		// 寿命のどこで線が伸びきるか
	constexpr float TailTime = 0.25f;		// 寿命のどこから後ろが消え始めるか
	constexpr float MinLength = 2.0f;		// これより短い線は描かない
	constexpr float CameraNear = 40.0f;		// カメラからこれより近い所は見えない
	constexpr float CameraFade = 60.0f;		// 見えない所から、はっきり見えるまでの距離
}

//=========================================================
// コンストラクタ
//=========================================================
CWindComponent::CWindComponent(const Desc& wind, const Mesh::Desc& desc) : CMeshComponent(desc),
m_wind(wind),
m_lines(),
m_random(std::random_device{}()),
m_pTarget(nullptr),
m_posOld(VECTOR3_NULL),
m_dir(VECTOR3_NULL),
m_fSpeed(0.0f),
m_fRateCount(0.0f),
m_isEmit(true)
{
	m_lines.reserve((std::max)(m_wind.nMaxLine, 1));
}
//=========================================================
// デストラクタ
//=========================================================
CWindComponent::~CWindComponent()
{

}
//=========================================================
// 風をまとう相手の設定
//=========================================================
void CWindComponent::SetTarget(CTransformComponent* pTarget)
{
	m_pTarget = pTarget;
	m_posOld = pTarget ? pTarget->GetWorldPos() : VECTOR3_NULL;
	m_fSpeed = 0.0f;
}
//=========================================================
// 更新処理
//=========================================================
void CWindComponent::Update(void)
{
	// UV を流すなど共通の更新
	CMeshComponent::Update();

	// 何も出ていなくて、出す相手もいなければ何もしない
	if (m_pTarget == nullptr && m_lines.empty()) return;

	// 相手が動いた量 ( 上下は見ない )
	D3DXVECTOR3 pos = m_posOld;
	if (m_pTarget) pos = m_pTarget->GetWorldPos();

	D3DXVECTOR3 move = pos - m_posOld;
	move.y = 0.0f;
	m_posOld = pos;

	// 最初の位置へ戻された時などは、動いていない事にする
	float fSpeed = D3DXVec3Length(&move);
	if (fSpeed > WINDINFO::WarpDistance)
	{
		move = VECTOR3_NULL;
		fSpeed = 0.0f;
	}

	// 速さと向き
	m_fSpeed += (fSpeed - m_fSpeed) * WINDINFO::SpeedRate;
	if (fSpeed > 0.01f) m_dir = move / fSpeed;

	// 線を動かして、寿命が来たら消す
	for (Line& line : m_lines)
	{
		line.nTime++;
		line.pos += move * m_wind.fFollow;
	}
	std::erase_if(m_lines, [](const Line& line) { return line.nTime >= line.nLife; });

	// 速いほどたくさん出す
	const float fRange = (std::max)(m_wind.fMaxSpeed - m_wind.fMinSpeed, 0.01f);
	const float fPower = std::clamp((m_fSpeed - m_wind.fMinSpeed) / fRange, 0.0f, 1.0f);
	if (m_isEmit && m_pTarget && fPower > 0.0f)
	{
		m_fRateCount += m_wind.fRate * fPower;
		while (m_fRateCount >= 1.0f)
		{
			m_fRateCount -= 1.0f;
			AddLine(pos);
		}
	}

	RequestRebuild();
}
//=========================================================
// 線を1本出す
//=========================================================
void CWindComponent::AddLine(const D3DXVECTOR3& pos)
{
	if (static_cast<int>(m_lines.size()) >= m_wind.nMaxLine) return;

	// 左右のどちらか
	const float fSign = RandomRange(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f;

	Line line = {};
	line.dir = m_dir;
	line.side = D3DXVECTOR3(m_dir.z, 0.0f, -m_dir.x) * fSign;

	// 体の横で、少し前から流し始める
	line.pos = pos + line.side * RandomRange(m_wind.fSideMin, m_wind.fSideMax);
	line.pos += m_dir * (m_wind.fAhead * RandomRange(0.4f, 1.0f));
	line.pos.y += RandomRange(m_wind.fHeightMin, m_wind.fHeightMax);

	// 1本ずつ形を変える
	line.fLength = RandomRange(m_wind.fLengthMin, m_wind.fLengthMax);
	line.fWidth = RandomRange(m_wind.fWidthMin, m_wind.fWidthMax);
	line.fWave = m_wind.fWave * RandomRange(0.5f, 1.0f);
	line.fWaveNum = RandomRange(0.6f, 1.1f);
	line.fPhase = RandomRange(0.0f, D3DX_PI * 2.0f);
	line.nLife = static_cast<int>(RandomRange(static_cast<float>(m_wind.nLifeMin), static_cast<float>(m_wind.nLifeMax)));
	line.nLife = (std::max)(line.nLife, 1);

	m_lines.push_back(line);
}
//=========================================================
// 線の上の位置
//=========================================================
D3DXVECTOR3 CWindComponent::GetLinePos(const Line& line, float fDist) const
{
	// 後ろへ行くほど大きく波打つ
	const float fRate = fDist / line.fLength;
	const float fAngle = line.fPhase + D3DX_PI * 2.0f * line.fWaveNum * fRate;
	const float fWave = line.fWave * (0.3f + 0.7f * fRate);

	D3DXVECTOR3 pos = line.pos - line.dir * fDist;
	pos += line.side * (fWave * sinf(fAngle));
	pos.y += fWave * 0.7f * cosf(fAngle);

	return pos;
}
//=========================================================
// 形の頂点とインデックスを作る
//=========================================================
void CWindComponent::BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx)
{
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr || m_lines.empty()) return;

	const D3DXVECTOR3 posV = pCamera->GetPosV();
	const int nDiv = (std::max)(m_wind.nDiv, 1);
	outVtx.reserve(m_lines.size() * (nDiv + 1) * 2);
	outIdx.reserve(m_lines.size() * nDiv * 6);

	for (const Line& line : m_lines)
	{
		// 前から後ろへ伸びて、後から前の方が消えていく
		const float fTime = static_cast<float>(line.nTime) / line.nLife;
		const float fRest = 1.0f - (std::min)(fTime / WINDINFO::HeadTime, 1.0f);
		const float fErase = (std::max)((fTime - WINDINFO::TailTime) / (1.0f - WINDINFO::TailTime), 0.0f);
		const float fEnd = line.fLength * (1.0f - fRest * fRest);
		const float fStart = line.fLength * powf(fErase, 1.5f);
		if (fEnd - fStart < WINDINFO::MinLength) continue;

		// 出る時と消える時は薄くする
		const float fAlpha = m_wind.col.a * powf((std::max)(sinf(D3DX_PI * fTime), 0.0f), 0.6f);

		const UINT nTop = static_cast<UINT>(outVtx.size());
		for (int nCnt = 0; nCnt <= nDiv; nCnt++)
		{
			const float fU = static_cast<float>(nCnt) / nDiv;
			const float fDist = fStart + (fEnd - fStart) * fU;
			const D3DXVECTOR3 pos = GetLinePos(line, fDist);

			// 線の向きとカメラへの向きから、太さの向きを決める ( いつもカメラを向く )
			D3DXVECTOR3 tangent = GetLinePos(line, fDist + 1.0f) - pos;
			D3DXVECTOR3 toCamera = posV - pos;
			D3DXVECTOR3 width;
			D3DXVec3Cross(&width, &tangent, &toCamera);
			if (D3DXVec3LengthSq(&width) > 0.0001f) D3DXVec3Normalize(&width, &width);
			else width = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
			width *= line.fWidth * 0.5f;

			// カメラのすぐ前は、じゃまにならないように消す
			const float fCamera = std::clamp((D3DXVec3Length(&toCamera) - WINDINFO::CameraNear) / WINDINFO::CameraFade, 0.0f, 1.0f);

			VERTEX_3D vtx = {};
			vtx.nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
			vtx.col = D3DXCOLOR(m_wind.col.r, m_wind.col.g, m_wind.col.b, fAlpha * fCamera);

			vtx.pos = pos + width;
			vtx.tex = D3DXVECTOR2(fU, 0.0f);
			outVtx.push_back(vtx);

			vtx.pos = pos - width;
			vtx.tex = D3DXVECTOR2(fU, 1.0f);
			outVtx.push_back(vtx);
		}

		// インデックス ( 両面描くので向きは気にしない )
		for (int nCnt = 0; nCnt < nDiv; nCnt++)
		{
			const UINT nIdx = nTop + static_cast<UINT>(nCnt * 2);
			outIdx.push_back(nIdx);
			outIdx.push_back(nIdx + 2);
			outIdx.push_back(nIdx + 1);

			outIdx.push_back(nIdx + 2);
			outIdx.push_back(nIdx + 3);
			outIdx.push_back(nIdx + 1);
		}
	}
}
//=========================================================
// 範囲の中の乱数
//=========================================================
float CWindComponent::RandomRange(float fMin, float fMax)
{
	return fMin + (fMax - fMin) * std::uniform_real_distribution<float>(0.0f, 1.0f)(m_random);
}
