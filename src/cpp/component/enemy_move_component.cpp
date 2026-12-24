//=========================================================
//
// 敵の移動のコンポーネント [ enemy_move_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/enemy_move_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "component/enemy_attack_component.h"
#include "component/mesh_field_component.h"
#include "component/motion_component.h"
#include "component/transform_component.h"
#include "object/game_object.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace ENEMYMOVEINFO
{
	constexpr int BlendFrame = 10;		// モーションを切り替える時になじませる時間
	constexpr float MinSpeed = 0.01f;	// これより遅い時は止まっているのと同じ
}

//=========================================================
// コンストラクタ
//=========================================================
CEnemyMoveComponent::CEnemyMoveComponent() : CEnemyMoveComponent(Desc())
{

}
//=========================================================
// コンストラクタ
//=========================================================
CEnemyMoveComponent::CEnemyMoveComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pTransform(nullptr),
m_pMotion(nullptr),
m_pAttack(nullptr),
m_fSpeed(0.0f),
m_isMove(false),
m_isFind(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CEnemyMoveComponent::~CEnemyMoveComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CEnemyMoveComponent::Init(void)
{
	// 使う物を探す ( 先に付けておく )
	if (!GetOwner()->TryGetComponent(m_pTransform)) return E_FAIL;
	if (!GetOwner()->TryGetComponent(m_pMotion)) return E_FAIL;
	if (!GetOwner()->TryGetComponent(m_pAttack)) return E_FAIL;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CEnemyMoveComponent::Uninit(void)
{
	m_pTransform = nullptr;
	m_pMotion = nullptr;
	m_pAttack = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CEnemyMoveComponent::Update(void)
{
	// 攻撃中・よろけている時は、すぐに止まる
	const CEnemyAttackComponent::STATE state = m_pAttack->GetState();
	if (state == CEnemyAttackComponent::STATE_ATTACK || state == CEnemyAttackComponent::STATE_STAGGER)
	{
		m_isMove = false;
		m_fSpeed = 0.0f;
		return;
	}

	SetMove(CheckMove());
	UpdatePosition();
}
//=========================================================
// 歩くかを決める
//=========================================================
bool CEnemyMoveComponent::CheckMove(void)
{
	const CTransformComponent* pTarget = m_pAttack->GetTarget();
	if (pTarget == nullptr) return false;

	// 相手までの距離 ( 高さは見ない )
	D3DXVECTOR3 diff = pTarget->GetWorldPos() - m_pTransform->GetWorldPos();
	diff.y = 0.0f;
	const float fDist = D3DXVec3Length(&diff);

	// 近くに来たら見つけて、遠くへ離れたら見失う
	m_isFind = fDist <= (m_isFind ? m_desc.fLoseRange : m_desc.fFindRange);
	if (!m_isFind) return false;

	// 予兆を出している時と、行動した後の少しの間は止まる
	if (m_pAttack->GetState() != CEnemyAttackComponent::STATE_WAIT) return false;
	if (m_pAttack->GetTime() < m_desc.nRestFrame) return false;

	// 歩き出す距離と止まる距離を分ける ( 境目で歩く・止まるをくり返さないように )
	return fDist > (m_isMove ? m_desc.fStopRange : m_desc.fStartRange);
}
//=========================================================
// 歩く・止まるを切り替える
//=========================================================
void CEnemyMoveComponent::SetMove(bool isMove)
{
	if (m_isMove == isMove) return;

	m_isMove = isMove;
	m_pMotion->SetMotion(m_isMove ? m_desc.nMoveMotion : m_desc.nIdleMotion, ENEMYMOVEINFO::BlendFrame);
}
//=========================================================
// 向いている方へ進む
//=========================================================
void CEnemyMoveComponent::UpdatePosition(void)
{
	// なめらかに歩き出して、なめらかに止まる
	const float fTargetSpeed = m_isMove ? m_desc.fMoveSpeed : 0.0f;
	m_fSpeed += (fTargetSpeed - m_fSpeed) * m_desc.fMoveRate;
	if (m_fSpeed < ENEMYMOVEINFO::MinSpeed) return;

	// モデルの正面は -Z
	const float fAngle = m_pAttack->GetAngle();
	const D3DXVECTOR3 dir(-sinf(fAngle), 0.0f, -cosf(fAngle));
	const D3DXVECTOR3 pos = m_pTransform->GetWorldPos() + dir * m_fSpeed;

	// 地面の外へは出ない
	if (CMeshFieldComponent::FindField(pos)) m_pTransform->SetWorldPosition(pos);
}
