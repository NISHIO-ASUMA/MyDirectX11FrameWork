//=========================================================
//
// 当たり判定の確認用コンポーネント [ collision_test_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/collision_test_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/input.h"
#include "core/debugproc.h"
#include "object/game_object.h"
#include "component/rigidbody_component.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace COLLISIONTESTINFO
{
	const D3DXVECTOR3 JumpVelocity = D3DXVECTOR3(0.0f, 500.0f, 0.0f);
}

//=========================================================
// コンストラクタ
//=========================================================
CCollisionTestComponent::CCollisionTestComponent(const char* pName, bool isControl) : CComponent(),
m_name(pName ? pName : "NONAME"),
m_isControl(isControl),
m_nTouch(0),
m_nEnter(0),
m_nExit(0),
m_nTriggerEnter(0),
m_nTriggerExit(0),
m_nStay(0),
m_nTriggerStay(0)
{
	SetPriority(PRIORITY_POSTCOLLISION);
}
//=========================================================
// デストラクタ
//=========================================================
CCollisionTestComponent::~CCollisionTestComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CCollisionTestComponent::Init(void)
{
	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CCollisionTestComponent::Uninit(void)
{

}
//=========================================================
// 更新処理
//=========================================================
void CCollisionTestComponent::Update(void)
{
	CRigidBodyComponent* pRigidBody = nullptr;
	GetOwner()->TryGetComponent(pRigidBody);

	// キー操作
	if (m_isControl && pRigidBody)
	{
		CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
		if (pKeyboard->GetTrigger(DIK_SPACE))
		{
			pRigidBody->SetLinearVelocity(COLLISIONTESTINFO::JumpVelocity);
		}
		if (pKeyboard->GetTrigger(DIK_RETURN))
		{
			pRigidBody->SetActive(false);
		}
	}

	// 状態の表示
	const char* pState = "NONE";
	if (pRigidBody)
	{
		if (pRigidBody->IsTrigger())									pState = "TRIGGER";
		else if (pRigidBody->GetMotion() == CRigidBodyComponent::MOTION_STATIC)	pState = "STATIC";
		else															pState = pRigidBody->IsActive() ? "ACTIVE" : "SLEEP";
	}

	CDebugproc::GetInstance()->Print("[%s] %s 接触中:%d Enter:%d Stay:%d Exit:%d TriggerEnter:%d TriggerStay:%d TriggerExit:%d\n",
		m_name.c_str(), pState, m_nTouch, m_nEnter, m_nStay, m_nExit, m_nTriggerEnter, m_nTriggerStay, m_nTriggerExit);
}
//=========================================================
// 触れ始めた
//=========================================================
void CCollisionTestComponent::OnCollisionEnter(CGameObject* /*pOther*/)
{
	m_nTouch++;
	m_nEnter++;
}
//=========================================================
// 離れた
//=========================================================
void CCollisionTestComponent::OnCollisionExit(CGameObject* /*pOther*/)
{
	m_nTouch--;
	m_nExit++;
}
//=========================================================
// トリガーに入った
//=========================================================
void CCollisionTestComponent::OnTriggerEnter(CGameObject* /*pOther*/)
{
	m_nTriggerEnter++;
}
//=========================================================
// トリガーから出た
//=========================================================
void CCollisionTestComponent::OnTriggerExit(CGameObject* /*pOther*/)
{
	m_nTriggerExit++;
}
//=========================================================
// 触れ続けている
//=========================================================
void CCollisionTestComponent::OnCollisionStay(CGameObject* /*pOther*/)
{
	m_nStay++;
}
//=========================================================
// トリガーの中にいる
//=========================================================
void CCollisionTestComponent::OnTriggerStay(CGameObject* /*pOther*/)
{
	m_nTriggerStay++;
}
