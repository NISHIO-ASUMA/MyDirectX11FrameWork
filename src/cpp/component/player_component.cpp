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
#include <algorithm>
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
m_isAction(false),
m_isKeepMotion(false),
m_isDodgeCancel(false),
m_isDodgeReserve(false),
m_isDodgePress(false),
m_nRunMotion(MOTION_MOVE),
m_nDashMotion(MOTION_MOVE),
m_nWalkMotion(-1),
m_fRunSpeed(0.0f),
m_fWalkSpeed(0.0f),
m_fDashSpeed(0.0f),
m_fSpeed(0.0f),
m_isWalk(false),
m_isDash(false)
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

	// 押した瞬間を見逃さないように、毎回調べる
	const bool isDodgeKey = CheckDodgeKey();

	// 移動する時に決め直す ( 攻撃や回避の間はダッシュではない )
	m_isDash = false;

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

		// 回避を押したら覚えておいて、止められるようになったらすぐ回避する
		if (isDodgeKey) m_isDodgeReserve = true;
		if (m_isDodgeCancel && m_isDodgeReserve && StartDodge(pEnemy))
		{
			StopWeapon();
			m_isAction = false;
			return;
		}

		const bool isEnd = m_pMotion == nullptr || m_pMotion->IsFinish() || m_pMotion->GetMotionType() != m_nActionMotion;
		const bool isTimeUp = m_nActionTime > 0 && --m_nActionTime == 0;
		if (!isEnd && !isTimeUp) return;

		m_isAction = false;
	}

	// 回避
	if (isDodgeKey && StartDodge(pEnemy)) return;

	// 移動
	const D3DXVECTOR3 dir = GetInputDir(pEnemy);
	UpdateSpeed(D3DXVec3LengthSq(&dir) > 0.0f);
	m_pCharacter->Move(dir);

	// ジャンプ
	const CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard && pKeyboard->GetTrigger(DIK_SPACE))
	{
		m_pCharacter->Jump();
	}

	UpdateMotion();
}
//=========================================================
// 回避キーを今押したか
//=========================================================
bool CPlayerComponent::CheckDodgeKey(void)
{
	// ヒットストップ中は更新が止まるので、GetTrigger だとその間に押した分を見逃す。前の更新の時と比べて調べる
	const CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	const CInputMouse* pMouse = CManager::GetInstance()->GetMouse();
	const bool isPress = pKeyboard && pMouse->GetTriggerDown(CInputMouse::MOUSE_RIGHT);
	const bool isTrigger = isPress && !m_isDodgePress;
	m_isDodgePress = isPress;

	return isTrigger;
}
//=========================================================
// 回避を始める
//=========================================================
bool CPlayerComponent::StartDodge(const CTransformComponent* pEnemy)
{
	if (m_pDodge == nullptr) return false;

	// 入力が無い時、ロックオン中なら敵から離れる
	D3DXVECTOR3 dir = GetInputDir(pEnemy);
	if (pEnemy && m_pTransform && D3DXVec3LengthSq(&dir) <= 0.0f)
	{
		dir = m_pTransform->GetWorldPos() - pEnemy->GetWorldPos();
	}

	return m_pDodge->Start(dir);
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
// ふだんの移動の設定
//=========================================================
void CPlayerComponent::SetRun(int nMotion, float fSpeed)
{
	m_nRunMotion = nMotion;
	m_fRunSpeed = fSpeed;
}
//=========================================================
// 左シフトを押している間のダッシュの設定
//=========================================================
void CPlayerComponent::SetDash(int nMotion, float fSpeed)
{
	m_nDashMotion = nMotion;
	m_fDashSpeed = fSpeed;
}
//=========================================================
// C を押している間の歩きの設定
//=========================================================
void CPlayerComponent::SetWalk(int nMotion, float fSpeed)
{
	m_nWalkMotion = nMotion;
	m_fWalkSpeed = fSpeed;
}
//=========================================================
// 走る・ダッシュ・歩くの切り替え
//=========================================================
void CPlayerComponent::UpdateSpeed(bool isMove)
{
	// 左シフトを押している間はダッシュ、C を押している間は歩く ( 両方ならダッシュ )
	const CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	m_isDash = isMove && m_fDashSpeed > 0.0f && pKeyboard && pKeyboard->GetPress(DIK_LSHIFT);
	m_isWalk = !m_isDash && m_nWalkMotion >= 0 && pKeyboard && pKeyboard->GetPress(DIK_C);

	// SetRun を使っていなければ、キャラクターの元の速さのまま
	if (m_fRunSpeed <= 0.0f) return;

	// 止まったら 0 に戻して、動き出しと切り替えをなめらかにする
	if (!isMove)
	{
		m_fSpeed = 0.0f;
		return;
	}

	float fTarget = m_fRunSpeed;
	if (m_isDash) fTarget = m_fDashSpeed;
	else if (m_isWalk) fTarget = m_fWalkSpeed;

	m_fSpeed += (fTarget - m_fSpeed) * Config::SPEED_RATE;
	m_pCharacter->SetMoveSpeed(m_fSpeed);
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
	m_isKeepMotion = false;
	m_isDodgeCancel = false;
	m_isDodgeReserve = false;
}
//=========================================================
// よろける
//=========================================================
void CPlayerComponent::Stagger(int nMotion, int nFrame)
{
	// 出している攻撃を止める
	StopWeapon();

	PlayAction(nMotion);
	m_nActionTime = nFrame;
}
//=========================================================
// 出している当たり判定と軌跡を止める
//=========================================================
void CPlayerComponent::StopWeapon(void)
{
	CWeaponHitComponent* pWeaponHit = nullptr;
	if (GetOwner()->TryGetComponent(pWeaponHit)) pWeaponHit->Stop();
	CTrailComponent::StopAll(GetOwner());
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

	// 攻撃の後に何もしていなければ、構えに戻る動きを最後まで続ける ( 動いたらすぐ走りに変える )
	if (m_isKeepMotion)
	{
		m_isKeepMotion = !m_pCharacter->IsMove() && !m_pMotion->IsFinish() && m_pMotion->GetMotionType() == m_nActionMotion;
		if (m_isKeepMotion) return;
	}

	// 同じモーションなら続きを再生する
	int nMotion = MOTION_NEUTRAL;
	if (m_pCharacter->IsMove())
	{
		nMotion = m_nRunMotion;
		if (m_isDash) nMotion = m_nDashMotion;
		else if (m_isWalk) nMotion = m_nWalkMotion;
	}
	m_pMotion->SetMotion(nMotion, Config::BLEND_FRAME);

	// 走りとダッシュは、移動の速さに合わせて再生する ( 動き出しと切り替えで、足が滑って見えないように )
	if (m_fRunSpeed > 0.0f && m_pCharacter->IsMove() && !m_isWalk)
	{
		const float fMotionSpeed = m_isDash ? m_fDashSpeed : m_fRunSpeed;
		m_pMotion->SetPlaySpeed(std::clamp(m_fSpeed / fMotionSpeed, Config::PLAY_MIN, Config::PLAY_MAX));
	}
}
