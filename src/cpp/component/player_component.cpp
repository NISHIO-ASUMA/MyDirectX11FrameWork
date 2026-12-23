//=========================================================
//
// プレイヤーコンポーネント処理 [ player_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/player_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/input.h"
#include "core/camera.h"
#include "object/game_object.h"
#include "component/character_component.h"
#include "component/motion_component.h"
#include "component/dodge_component.h"
#include "component/trail_component.h"
#include "component/transform_component.h"
#include "component/weapon_hit_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CPlayerComponent::CPlayerComponent() : CComponent(),
m_pCharacter(nullptr),
m_pTransform(nullptr),
m_pDodge(nullptr),
m_pMotion(nullptr),
m_nActionMotion(-1),
m_nActionTime(0),
m_isAction(false)
{
	// キャラクターより先に入力を渡す
	SetPriority(PRIORITY_NONE);
}
//=========================================================
// デストラクタ
//=========================================================
CPlayerComponent::~CPlayerComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CPlayerComponent::Init(void)
{
	// 動かす先が必要
	if (!GetOwner()->TryGetComponent(m_pCharacter))
	{
		OutputDebugStringA("[CPlayerComponent] CCharacterComponent を先に付けてください\n");
		return E_FAIL;
	}

	GetOwner()->TryGetComponent(m_pTransform);
	GetOwner()->TryGetComponent(m_pMotion);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CPlayerComponent::Uninit(void)
{
	m_pCharacter = nullptr;
	m_pTransform = nullptr;
	m_pDodge = nullptr;
	m_pMotion = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CPlayerComponent::Update(void)
{
	if (m_pCharacter == nullptr) return;

	// 回避中は何もしない ( 後から付いた時のために無ければ探し直す )
	if (m_pDodge == nullptr) GetOwner()->TryGetComponent(m_pDodge);
	if (m_pDodge && m_pDodge->IsDodge()) return;

	// ロックオン中は敵の方を向く ( 攻撃中も )
	CTransformComponent* pEnemy = GetLockOnEnemy();
	if (pEnemy) m_pCharacter->LookAt(pEnemy->GetWorldPos());

	// 攻撃などのモーション中は動かない ( 終わるか別のモーションになったら戻る )
	if (m_isAction)
	{
		m_pCharacter->Move(VECTOR3_NULL);

		const bool isEnd = m_pMotion == nullptr || m_pMotion->IsFinish() || m_pMotion->GetMotionType() != m_nActionMotion;
		const bool isTimeUp = m_nActionTime > 0 && --m_nActionTime == 0;
		if (!isEnd && !isTimeUp) return;

		m_isAction = false;
	}

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	const D3DXVECTOR3 dir = GetInputDir(pEnemy);

	// 回避
	if (m_pDodge && pKeyboard && pKeyboard->GetTrigger(DIK_LCONTROL))
	{
		// 入力が無い時、ロックオン中なら敵から離れる
		D3DXVECTOR3 dodgeDir = dir;
		if (pEnemy && m_pTransform && D3DXVec3LengthSq(&dodgeDir) <= 0.0f)
		{
			dodgeDir = m_pTransform->GetWorldPos() - pEnemy->GetWorldPos();
		}

		if (m_pDodge->Start(dodgeDir)) return;
	}

	// 移動
	m_pCharacter->Move(dir);

	// ジャンプ
	if (pKeyboard && pKeyboard->GetTrigger(DIK_SPACE))
	{
		m_pCharacter->Jump();
	}

	UpdateMotion();
}
//=========================================================
// 自分がロックオンしている敵
//=========================================================
CTransformComponent* CPlayerComponent::GetLockOnEnemy(void) const
{
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr || !pCamera->IsLockOn()) return nullptr;

	// 他のキャラクターのロックオンなら関係ない
	CCameraLockOnSystem* pLockOn = pCamera->GetSystem<CCameraLockOnSystem>();
	if (pLockOn == nullptr || pLockOn->GetPlayer() != m_pTransform) return nullptr;

	return pLockOn->GetEnemy();
}
//=========================================================
// 入力の向き ( ロックオン中は敵の方が前 )
//=========================================================
D3DXVECTOR3 CPlayerComponent::GetInputDir(const CTransformComponent* pEnemy) const
{
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pKeyboard == nullptr || pCamera == nullptr) return VECTOR3_NULL;

	// キー入力 ( 前後・左右 )
	float fFront = 0.0f;
	float fSide = 0.0f;
	if (pKeyboard->GetPress(DIK_W)) fFront += 1.0f;
	if (pKeyboard->GetPress(DIK_S)) fFront -= 1.0f;
	if (pKeyboard->GetPress(DIK_D)) fSide += 1.0f;
	if (pKeyboard->GetPress(DIK_A)) fSide -= 1.0f;

	if (fFront == 0.0f && fSide == 0.0f) return VECTOR3_NULL;

	// カメラの前を横だけにする
	D3DXVECTOR3 front = pCamera->GetPosR() - pCamera->GetPosV();
	front.y = 0.0f;

	// ロックオン中は敵の方を前にする ( 近すぎる時はカメラの前のまま )
	if (pEnemy && m_pTransform)
	{
		D3DXVECTOR3 toEnemy = pEnemy->GetWorldPos() - m_pTransform->GetWorldPos();
		toEnemy.y = 0.0f;
		if (D3DXVec3Length(&toEnemy) > Config::LOCKON_MIN) front = toEnemy;
	}

	if (D3DXVec3LengthSq(&front) <= 0.0f) front = D3DXVECTOR3(0.0f, 0.0f, 1.0f);
	D3DXVec3Normalize(&front, &front);

	// カメラの右
	const D3DXVECTOR3 right(front.z, 0.0f, -front.x);

	// 斜めでも速くならないようにする
	D3DXVECTOR3 dir = front * fFront + right * fSide;
	D3DXVec3Normalize(&dir, &dir);

	return dir;
}
//=========================================================
// 攻撃などのモーションを最後まで再生する
//=========================================================
void CPlayerComponent::PlayAction(int nMotion, int nBlendFrame)
{
	if (m_pMotion == nullptr || nMotion < 0 || nMotion >= m_pMotion->GetMotionCount()) return;

	// 最初から再生して、最後まで切り替えない
	m_pMotion->SetMotion(nMotion, nBlendFrame, true);
	m_pMotion->SetLoop(false);
	m_nActionMotion = nMotion;
	m_nActionTime = 0;
	m_isAction = true;
}
//=========================================================
// よろける
//=========================================================
void CPlayerComponent::Stagger(int nMotion, int nFrame)
{
	// 出している攻撃を止める ( 当たり判定と軌跡 )
	CWeaponHitComponent* pWeaponHit = nullptr;
	if (GetOwner()->TryGetComponent(pWeaponHit)) pWeaponHit->Stop();
	CTrailComponent::StopAll(GetOwner());

	PlayAction(nMotion);
	m_nActionTime = nFrame;
}
//=========================================================
// 攻撃などのモーション中か ( 回避中も含む )
//=========================================================
bool CPlayerComponent::IsAction(void) const
{
	return m_isAction || (m_pDodge && m_pDodge->IsDodge());
}
//=========================================================
// モーションの切り替え
//=========================================================
void CPlayerComponent::UpdateMotion(void)
{
	if (m_pMotion == nullptr) return;

	// 同じモーションなら続きを再生する
	const MOTION motion = m_pCharacter->IsMove() ? MOTION_MOVE : MOTION_NEUTRAL;
	m_pMotion->SetMotion(motion, Config::BLEND_FRAME);
}
