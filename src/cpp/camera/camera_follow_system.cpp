//=========================================================
//
// 後ろから追いかけるカメラシステム [ camera_follow_system.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "camera/camera_follow_system.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "component/transform_component.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace CAMERAFOLLOWINFO
{
	constexpr float DistanceCheck = 1.0f;	// これより近づいたら距離を戻し終わり
	constexpr float RotCheck = 0.0001f;		// これより角度が変わっていたら外から動かされた
}

//=========================================================
// コンストラクタ
//=========================================================
CCameraFollowSystem::CCameraFollowSystem(CTransformComponent* pTarget) : CCameraFollowSystem(pTarget, Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CCameraFollowSystem::CCameraFollowSystem(CTransformComponent* pTarget, const Desc& desc) : CCameraSystemBase(),
m_desc(desc),
m_pTarget(pTarget),
m_lastTargetPos(VECTOR3_NULL),
m_lastRot(VECTOR3_NULL),
m_fReturnDistance(0.0f),
m_fLastDistance(0.0f),
m_nWait(0),
m_isFirst(true),
m_isSnap(true)
{

}
//=========================================================
// デストラクタ
//=========================================================
CCameraFollowSystem::~CCameraFollowSystem()
{

}
//=========================================================
// 更新処理
//=========================================================
void CCameraFollowSystem::Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& rot, float& fDistance)
{
	if (m_pTarget == nullptr) return;

	const D3DXVECTOR3 targetPos = m_pTarget->GetWorldPos();
	const D3DXVECTOR3 lookPos = targetPos + m_desc.offset;

	// 始めは角度・距離を決めて、注視点をすぐ相手に合わせる
	if (m_isFirst)
	{
		if (m_desc.fStartPitch > 0.0f) rot.x = m_desc.fStartPitch;
		if (m_desc.fStartDistance > 0.0f) fDistance = m_desc.fStartDistance;
		posR = lookPos;
		m_lastTargetPos = targetPos;
		m_lastRot = rot;
		m_isFirst = false;
	}

	// マウスなどで角度が変わっていたら、少しの間は後ろへ回らない
	const float fDiffY = NormalAngle(rot.y - m_lastRot.y);
	if (fabsf(fDiffY) > CAMERAFOLLOWINFO::RotCheck || fabsf(rot.x - m_lastRot.x) > CAMERAFOLLOWINFO::RotCheck)
	{
		m_nWait = m_desc.nTurnWait;
	}
	else if (m_nWait > 0)
	{
		m_nWait--;
	}

	// 注視点をなめらかに寄せる
	posR += (lookPos - posR) * m_desc.fFollowRate;

	// 相手が動いたか ( 横の移動だけ見る )
	const D3DXVECTOR3 move = targetPos - m_lastTargetPos;
	const bool isMove = (move.x * move.x + move.z * move.z) > (m_desc.fMoveCheck * m_desc.fMoveCheck);
	m_lastTargetPos = targetPos;

	// 横の向きを相手の後ろへ回す
	if (m_desc.isBehind)
	{
		const float fBehind = CalcBehindAngle();

		if (m_isSnap)
		{
			// すぐ後ろへ
			rot.y = fBehind;
			m_isSnap = false;
		}
		else if (m_nWait <= 0 && (isMove || !m_desc.isTurnOnlyMove))
		{
			// 近い方から回る
			rot.y = NormalAngle(rot.y + NormalAngle(fBehind - rot.y) * m_desc.fTurnRate);
		}
	}

	// 距離を戻す ( 途中でホイールを動かしたらやめる )
	if (m_fReturnDistance > 0.0f)
	{
		const bool isTouch = m_fLastDistance > 0.0f && m_fLastDistance != fDistance;
		if (!isTouch) fDistance += (m_fReturnDistance - fDistance) * m_desc.fFollowRate;
		m_fLastDistance = fDistance;

		if (isTouch || fabsf(m_fReturnDistance - fDistance) < CAMERAFOLLOWINFO::DistanceCheck) m_fReturnDistance = 0.0f;
	}

	// 注視点・角度・距離から視点を出す
	posV = CalcPosV(posR, rot, fDistance);

	m_lastRot = rot;
}
//=========================================================
// 追いかける相手の設定
//=========================================================
void CCameraFollowSystem::SetTarget(CTransformComponent* pTarget)
{
	m_pTarget = pTarget;

	// 新しい相手は始めからやり直す
	m_isFirst = true;
	m_isSnap = true;
}
//=========================================================
// 相手の後ろから見る横の角度
//=========================================================
float CCameraFollowSystem::CalcBehindAngle(void) const
{
	// モデルの正面は -Z なので、前方向の反対が向いている方
	const D3DXVECTOR3 forward = m_pTarget->GetForward();
	const D3DXVECTOR3 face(-forward.x, 0.0f, -forward.z);

	// カメラが見る向き = 相手が向いている向き
	return atan2f(face.x, face.z);
}
