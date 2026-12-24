//=========================================================
//
// 敵の攻撃のコンポーネント [ enemy_attack_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/enemy_attack_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include <cmath>
#include "Factory/effect_factory.h"
#include "component/mesh_field_component.h"
#include "component/motion_component.h"
#include "component/trail_component.h"
#include "component/transform_component.h"
#include "component/weapon_hit_component.h"
#include "object/game_object.h"
#include "utility/tween.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace ENEMYATTACKINFO
{
	constexpr int BlendFrame = 8;		// モーションを切り替える時になじませる時間
	constexpr int StandFrame = 20;		// よろけた後に立ち上がる時になじませる時間
	constexpr int FlashLife = 30;		// 閃光の出ている時間
	constexpr float FlashPos = 0.6f;	// 閃光を出す所 ( 刃の根元を0、先を1とした位置 )
}

//=========================================================
// コンストラクタ
//=========================================================
CEnemyAttackComponent::CEnemyAttackComponent() : CEnemyAttackComponent(Desc())
{

}
//=========================================================
// コンストラクタ
//=========================================================
CEnemyAttackComponent::CEnemyAttackComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pTransform(nullptr),
m_pMotion(nullptr),
m_pWeaponHit(nullptr),
m_pTarget(nullptr),
m_state(STATE_WAIT),
m_nTime(0),
m_slideDir(VECTOR3_NULL),
m_fAngle(0.0f),
m_isHitStart(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CEnemyAttackComponent::~CEnemyAttackComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CEnemyAttackComponent::Init(void)
{
	// 使う物を探す ( 先に付けておく )
	if (!GetOwner()->TryGetComponent(m_pTransform)) return E_FAIL;
	if (!GetOwner()->TryGetComponent(m_pMotion)) return E_FAIL;
	if (!GetOwner()->TryGetComponent(m_pWeaponHit)) return E_FAIL;

	// 今の向きから始める
	const D3DXQUATERNION& q = m_pTransform->GetWorldQuaternion();
	m_fAngle = atan2f(2.0f * (q.w * q.y + q.x * q.z), 1.0f - 2.0f * (q.x * q.x + q.y * q.y));

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CEnemyAttackComponent::Uninit(void)
{
	m_pTransform = nullptr;
	m_pMotion = nullptr;
	m_pWeaponHit = nullptr;
	m_pTarget = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CEnemyAttackComponent::Update(void)
{
	if (m_pTarget == nullptr) return;

	m_nTime++;

	switch (m_state)
	{
	case STATE_WAIT:
		UpdateTurn();
		UpdateWait();
		break;

	case STATE_WARNING:
		UpdateTurn();
		UpdateWarning();
		break;

	case STATE_ATTACK:
		// 振っている間は向きを変えない ( 横に避けられるように )
		UpdateAttack();
		break;

	case STATE_STAGGER:
		UpdateStagger();
		break;

	default:
		break;
	}
}
//=========================================================
// 相手の方を少しずつ向く
//=========================================================
void CEnemyAttackComponent::UpdateTurn(void)
{
	const D3DXVECTOR3 dir = m_pTarget->GetWorldPos() - m_pTransform->GetWorldPos();
	if (fabsf(dir.x) < 0.01f && fabsf(dir.z) < 0.01f) return;

	// 向きたい角度との差 ( モデルの正面は -Z )。近い方から回るように -π～π に直す
	float fDiff = atan2f(-dir.x, -dir.z) - m_fAngle;
	fDiff = atan2f(sinf(fDiff), cosf(fDiff));

	m_fAngle += fDiff * m_desc.fTurnRate;
	m_pTransform->QuaternionYawPitchRoll(D3DXVECTOR3(0.0f, m_fAngle, 0.0f));
}
//=========================================================
// 待っている時
//=========================================================
void CEnemyAttackComponent::UpdateWait(void)
{
	// 時間が来て、相手が近くにいたら予兆を出す
	if (m_nTime < m_desc.nInterval || !IsInRange()) return;

	CreateFlash();
	ChangeState(STATE_WARNING);
}
//=========================================================
// 閃光を出している時
//=========================================================
void CEnemyAttackComponent::UpdateWarning(void)
{
	if (m_nTime < m_desc.nWarningFrame) return;

	// 攻撃を始める ( 当たり判定は、刀を振る所まで待ってから出す )
	m_pMotion->SetMotion(m_desc.nAttackMotion, ENEMYATTACKINFO::BlendFrame, true);
	m_isHitStart = false;

	const CWeaponHitComponent::Desc& weapon = m_pWeaponHit->GetDesc();
	EffectFactory::StartSwordTrail(GetOwner(), weapon.nPartIdx, weapon.base, weapon.tip,
		m_desc.nHitStart + m_desc.nHitFrame, m_desc.trailCol);

	ChangeState(STATE_ATTACK);
}
//=========================================================
// 攻撃中
//=========================================================
void CEnemyAttackComponent::UpdateAttack(void)
{
	// 刀を振る所まで来たら当たり判定を出す
	if (!m_isHitStart && m_pMotion->GetFrame() >= m_desc.nHitStart)
	{
		m_isHitStart = true;
		m_pWeaponHit->Start(m_desc.nHitFrame);
	}

	// モーションが終わったら待ちに戻る
	if (!m_pMotion->IsFinish()) return;

	m_pMotion->SetMotion(m_desc.nIdleMotion, ENEMYATTACKINFO::BlendFrame);
	ChangeState(STATE_WAIT);
}
//=========================================================
// 今避けたらジャスト回避になるか
//=========================================================
bool CEnemyAttackComponent::IsJustTiming(void) const
{
	if (m_pTarget == nullptr || m_pTransform == nullptr || m_pMotion == nullptr) return false;

	// 当たり始めるまでの残りの時間 ( 当たり始めた後はマイナス )
	int nRemain = 0;
	if (m_state == STATE_WARNING) nRemain = m_desc.nWarningFrame - m_nTime + m_desc.nHitStart;
	else if (m_state == STATE_ATTACK) nRemain = m_desc.nHitStart - m_pMotion->GetFrame();
	else return false;

	if (nRemain > m_desc.nJustFrame || nRemain < -m_desc.nHitFrame) return false;

	D3DXVECTOR3 diff = m_pTarget->GetWorldPos() - m_pTransform->GetWorldPos();
	diff.y = 0.0f;
	return D3DXVec3Length(&diff) <= m_desc.fJustRange;
}
//=========================================================
// よろける
//=========================================================
void CEnemyAttackComponent::Stagger(const D3DXVECTOR3& fromPos)
{
	// 出している攻撃を止める ( 当たり判定と軌跡 )
	m_pWeaponHit->Stop();
	CTrailComponent::StopAll(GetOwner());

	// 相手と反対の方へ滑る
	m_slideDir = m_pTransform->GetWorldPos() - fromPos;
	m_slideDir.y = 0.0f;
	D3DXVec3Normalize(&m_slideDir, &m_slideDir);

	m_pMotion->SetMotion(m_desc.nStaggerMotion, ENEMYATTACKINFO::BlendFrame, true);
	ChangeState(STATE_STAGGER);
}
//=========================================================
// よろけている時
//=========================================================
void CEnemyAttackComponent::UpdateStagger(void)
{
	UpdateSlide();

	if (m_nTime < m_desc.nStaggerFrame) return;

	// ゆっくり立ち上がって、待ちに戻る
	m_pMotion->SetMotion(m_desc.nIdleMotion, ENEMYATTACKINFO::StandFrame);
	ChangeState(STATE_WAIT);
}
//=========================================================
// 後ろへ滑る
//=========================================================
void CEnemyAttackComponent::UpdateSlide(void)
{
	const int nFrame = (std::max)(m_desc.nSlideFrame, 1);
	if (m_nTime > nFrame) return;

	// なめらかに動き出して、長めに減速して止まる ( プレイヤーと同じ動き方 )
	const float fLast = Tween::EaseSlide(static_cast<float>(m_nTime - 1) / nFrame);
	const float fNow = Tween::EaseSlide(static_cast<float>(m_nTime) / nFrame);
	const D3DXVECTOR3 pos = m_pTransform->GetWorldPos() + m_slideDir * (m_desc.fSlideDistance * (fNow - fLast));

	// 地面の外へは出ない
	if (CMeshFieldComponent::FindField(pos)) m_pTransform->SetWorldPosition(pos);
}
//=========================================================
// 状態を変える
//=========================================================
void CEnemyAttackComponent::ChangeState(STATE state)
{
	m_state = state;
	m_nTime = 0;
}
//=========================================================
// 武器に予兆の閃光を出す
//=========================================================
void CEnemyAttackComponent::CreateFlash(void)
{
	// 武器のパーツに付けて、武器と一緒に動かす
	const CWeaponHitComponent::Desc& weapon = m_pWeaponHit->GetDesc();
	CGameObject* pWeapon = m_pMotion->GetPart(weapon.nPartIdx);
	CTransformComponent* pFollow = nullptr;
	if (pWeapon == nullptr || !pWeapon->TryGetComponent(pFollow)) return;

	EffectFactory::FlashDesc flash;
	flash.nLife = ENEMYATTACKINFO::FlashLife;
	flash.pFollow = pFollow;

	// 刃の途中から光らせる ( 位置は武器から見た値 )
	EffectFactory::CreateWarningFlash(weapon.base + (weapon.tip - weapon.base) * ENEMYATTACKINFO::FlashPos, flash);
}
//=========================================================
// 相手が攻撃の届く所にいるか
//=========================================================
bool CEnemyAttackComponent::IsInRange(void) const
{
	D3DXVECTOR3 diff = m_pTarget->GetWorldPos() - m_pTransform->GetWorldPos();
	diff.y = 0.0f;
	return D3DXVec3Length(&diff) <= m_desc.fRange;
}
