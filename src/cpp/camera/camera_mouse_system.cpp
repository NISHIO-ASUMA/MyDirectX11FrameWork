//=========================================================
//
// マウスでカメラを動かすシステム [ camera_mouse_system.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "camera/camera_mouse_system.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/input.h"

//=========================================================
// コンストラクタ
//=========================================================
CCameraMouseSystem::CCameraMouseSystem() : CCameraMouseSystem(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CCameraMouseSystem::CCameraMouseSystem(const Desc& desc) : CCameraSystemBase(),
m_desc(desc)
{

}
//=========================================================
// デストラクタ
//=========================================================
CCameraMouseSystem::~CCameraMouseSystem()
{

}
//=========================================================
// 更新処理
//=========================================================
void CCameraMouseSystem::Update(D3DXVECTOR3& posV, D3DXVECTOR3& posR, D3DXVECTOR3& rot, float& fDistance)
{
	CInputMouse* pMouse = CManager::GetInstance()->GetMouse();
	if (pMouse == nullptr) return;

	// ホイールで距離を変える ( 注視点はそのままで視点を動かす )
	const int nWheel = pMouse->GetWheel();
	if (nWheel != 0)
	{
		fDistance -= m_desc.fWheelSpeed * (static_cast<float>(nWheel) / static_cast<float>(WHEEL_DELTA));
		fDistance = (std::max)((std::min)(fDistance, m_desc.fMaxDistance), m_desc.fMinDistance);
		posV = CalcPosV(posR, rot, fDistance);
	}

	// 左のALT を押している時だけ回す
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr || !pKeyboard->GetPress(DIK_LALT)) return;

	const bool isLeft = pMouse->GetPress(CInputMouse::MOUSE_LEFT);
	const bool isRight = pMouse->GetPress(CInputMouse::MOUSE_RIGHT);
	if (!isLeft && !isRight) return;

	// マウスの移動量から回転
	const D3DXVECTOR2 move = pMouse->GetMouseVelocity();
	rot.y = NormalAngle(rot.y + move.x * m_desc.fRotSpeed);
	rot.x = (std::max)((std::min)(rot.x + move.y * m_desc.fRotSpeed, m_desc.fMaxViewUp), m_desc.fMaxViewDown);

	// 左は注視点の周りを回る、右はその場で向きを変える
	if (isLeft)
	{
		posV = CalcPosV(posR, rot, fDistance);
	}
	else
	{
		posR = CalcPosR(posV, rot, fDistance);
	}
}
