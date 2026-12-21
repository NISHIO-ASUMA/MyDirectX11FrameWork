//=========================================================
//
// カメラシステムの元クラス [ camera_system_base.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "camera/camera_system_base.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>

//=========================================================
// コンストラクタ
//=========================================================
CCameraSystemBase::CCameraSystemBase() :
	m_isEnable(true),
	m_isRemove(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CCameraSystemBase::~CCameraSystemBase()
{

}
//=========================================================
// 注視点・角度・距離から視点を出す
//=========================================================
D3DXVECTOR3 CCameraSystemBase::CalcPosV(const D3DXVECTOR3& posR, const D3DXVECTOR3& rot, float fDistance)
{
	return D3DXVECTOR3(
		posR.x - sinf(rot.x) * sinf(rot.y) * fDistance,
		posR.y - cosf(rot.x) * fDistance,
		posR.z - sinf(rot.x) * cosf(rot.y) * fDistance);
}
//=========================================================
// 視点・角度・距離から注視点を出す
//=========================================================
D3DXVECTOR3 CCameraSystemBase::CalcPosR(const D3DXVECTOR3& posV, const D3DXVECTOR3& rot, float fDistance)
{
	return D3DXVECTOR3(
		posV.x + sinf(rot.x) * sinf(rot.y) * fDistance,
		posV.y + cosf(rot.x) * fDistance,
		posV.z + sinf(rot.x) * cosf(rot.y) * fDistance);
}
//=========================================================
// 角度を正規化
//=========================================================
float CCameraSystemBase::NormalAngle(float fAngle)
{
	while (fAngle > D3DX_PI) fAngle -= D3DX_PI * 2.0f;
	while (fAngle < -D3DX_PI) fAngle += D3DX_PI * 2.0f;
	return fAngle;
}
