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

//=========================================================
// コンストラクタ
//=========================================================
CPlayerComponent::CPlayerComponent() : CComponent(),
m_pCharacter(nullptr),
m_pMotion(nullptr),
m_nActionMotion(-1),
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

	GetOwner()->TryGetComponent(m_pMotion);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CPlayerComponent::Uninit(void)
{
	m_pCharacter = nullptr;
	m_pMotion = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CPlayerComponent::Update(void)
{
	if (m_pCharacter == nullptr) return;

	// 攻撃などのモーション中は動かない ( 終わるか別のモーションになったら戻る )
	if (m_isAction)
	{
		m_pCharacter->Move(VECTOR3_NULL);

		const bool isEnd = m_pMotion == nullptr || m_pMotion->IsFinish() || m_pMotion->GetMotionType() != m_nActionMotion;
		if (!isEnd) return;

		m_isAction = false;
	}

	// 移動
	m_pCharacter->Move(GetInputDir());

	// ジャンプ
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard && pKeyboard->GetTrigger(DIK_SPACE))
	{
		m_pCharacter->Jump();
	}

	UpdateMotion();
}
//=========================================================
// カメラから見た入力の向き
//=========================================================
D3DXVECTOR3 CPlayerComponent::GetInputDir(void) const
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
	m_isAction = true;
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
