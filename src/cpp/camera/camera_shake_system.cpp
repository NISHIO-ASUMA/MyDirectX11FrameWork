//=========================================================
//
// カメラを揺らすシステム [ camera_shake_system.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "camera/camera_shake_system.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include <cstdlib>

//=========================================================
// コンストラクタ
//=========================================================
CCameraShakeSystem::CCameraShakeSystem() : CCameraShakeSystem(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CCameraShakeSystem::CCameraShakeSystem(const Desc& desc) : CCameraSystemBase(),
m_desc(desc),
m_offset(VECTOR3_NULL),
m_fPhase(D3DX_PI * 2.0f * static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)),
m_nTime(0)
{
	// 時間は1以上
	m_desc.nLife = (std::max)(m_desc.nLife, 1);
}
//=========================================================
// デストラクタ
//=========================================================
CCameraShakeSystem::~CCameraShakeSystem()
{

}
//=========================================================
// 更新処理
//=========================================================
void CCameraShakeSystem::Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& /*rot*/, float& /*fDistance*/)
{
	// だんだんおさめる
	const float fAngle = m_desc.fSpeed * m_nTime;
	m_nTime++;
	const float fRate = (std::min)(static_cast<float>(m_nTime) / m_desc.nLife, 1.0f);
	float fPower = m_desc.fPower * (1.0f - Tween::Ease(m_desc.ease, fRate));

	// 遠いほど弱くする
	if (m_desc.fRange > 0.0f)
	{
		const D3DXVECTOR3 diff = posR - m_desc.pos;
		fPower *= (std::max)(1.0f - D3DXVec3Length(&diff) / m_desc.fRange, 0.0f);
	}

	// カメラから見た右と上
	D3DXVECTOR3 front = posR - posV;
	const D3DXVECTOR3 worldUp(0.0f, 1.0f, 0.0f);
	D3DXVECTOR3 right, up;
	D3DXVec3Normalize(&front, &front);
	D3DXVec3Cross(&right, &worldUp, &front);
	D3DXVec3Normalize(&right, &right);
	D3DXVec3Cross(&up, &front, &right);

	// 細かさの違う波を重ねる ( 縦は下から始める )
	const float fX = sinf(fAngle + m_fPhase) * 0.6f + sinf(fAngle * 1.9f + m_fPhase * 2.0f) * 0.4f;
	const float fY = -(cosf(fAngle) * 0.7f + cosf(fAngle * 1.7f) * 0.3f);

	m_offset = right * (fX * m_desc.fHorizontal * fPower) + up * (fY * m_desc.fVertical * fPower);
}
