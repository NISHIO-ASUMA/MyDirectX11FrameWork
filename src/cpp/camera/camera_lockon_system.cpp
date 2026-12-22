//=========================================================
//
// ロックオンのカメラシステム [ camera_lockon_system.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "camera/camera_lockon_system.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "component/transform_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CCameraLockOnSystem::CCameraLockOnSystem(CTransformComponent* pPlayer, CTransformComponent* pEnemy) : CCameraLockOnSystem(pPlayer, pEnemy, Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CCameraLockOnSystem::CCameraLockOnSystem(CTransformComponent* pPlayer, CTransformComponent* pEnemy, const Desc& desc) : CCameraSystemBase(),
m_desc(desc),
m_pPlayer(pPlayer),
m_pEnemy(pEnemy),
m_isEnd(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CCameraLockOnSystem::~CCameraLockOnSystem()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CCameraLockOnSystem::Init(void)
{
	// 両方いないとロックオンできない
	return (m_pPlayer && m_pEnemy) ? S_OK : E_FAIL;
}
//=========================================================
// 更新処理
//=========================================================
void CCameraLockOnSystem::Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& rot, float& fDistance)
{
	const D3DXVECTOR3 playerPos = m_pPlayer->GetWorldPos() + m_desc.offset;
	const D3DXVECTOR3 enemyPos = m_pEnemy->GetWorldPos() + m_desc.enemyOffset;

	// 横の距離
	const D3DXVECTOR3 diff = enemyPos - playerPos;
	const float fRange = sqrtf(diff.x * diff.x + diff.z * diff.z);

	// 離れすぎたら終わる
	if (m_desc.fMaxRange > 0.0f && fRange > m_desc.fMaxRange)
	{
		m_isEnd = true;
		return;
	}

	// 注視点は自分と敵の間
	const D3DXVECTOR3 lookPos = playerPos + diff * m_desc.fLookRate;
	posR += (lookPos - posR) * m_desc.fMoveRate;

	// 自分の後ろから敵の方を見る ( 近い方から回る )
	if (fRange > m_desc.fMinTurnRange)
	{
		const float fTarget = atan2f(diff.x, diff.z) + m_desc.fSideAngle;
		rot.y = NormalAngle(rot.y + NormalAngle(fTarget - rot.y) * m_desc.fTurnRate);
	}

	// 敵が遠いほどカメラを引く
	const float fTargetDistance = (std::min)(m_desc.fBaseDistance + fRange * m_desc.fDistanceRate, m_desc.fMaxDistance);
	fDistance += (fTargetDistance - fDistance) * m_desc.fMoveRate;

	// 注視点・角度・距離から視点を出す
	posV = CalcPosV(posR, rot, fDistance);
}