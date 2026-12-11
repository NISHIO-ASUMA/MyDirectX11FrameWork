//=========================================================
//
// トランスフォームコンポーネント [ transform_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/transform_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CTransformComponent::CTransformComponent() : CTransformComponent(VECTOR3_NULL, D3DXQUATERNION(), INITSCALE)
{

}
//=========================================================
// コンストラクタ
//=========================================================
CTransformComponent::CTransformComponent(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR3& scale)
	: CTransformComponent(pos, D3DXQUATERNION(), scale)
{
	// 角度からクォータニオンを作る
	QuaternionYawPitchRoll(rot);
}
//=========================================================
// コンストラクタ
//=========================================================
CTransformComponent::CTransformComponent(const D3DXVECTOR3& pos, const D3DXQUATERNION& quat, const D3DXVECTOR3& scale) : CComponent(),
m_param{}
{
	m_param.pos = pos;
	m_param.oldPos = pos;
	m_param.scale = scale;
	SetQuaternion(quat);
	SetPriority(PRIORITY_TRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CTransformComponent::~CTransformComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CTransformComponent::Init(void)
{
	// 最初の行列を作っておく
	UpdateMatrix();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CTransformComponent::Uninit(void)
{

}
//=========================================================
// 更新前処理
//=========================================================
void CTransformComponent::PreUpdate(void)
{
	// 1フレーム前の位置を保存
	m_param.oldPos = m_param.pos;
}
//=========================================================
// 更新処理
//=========================================================
void CTransformComponent::Update(void)
{
	// 移動後の行列を計算
	UpdateMatrix();
}
//=========================================================
// 更新後処理
//=========================================================
void CTransformComponent::PostUpdate(void)
{
	// 当たり判定などで位置が補正された後の、最終的な行列を計算
	UpdateMatrix();
}
//=========================================================
// 位置の設定
//=========================================================
void CTransformComponent::SetPosition(const D3DXVECTOR3& pos, bool ResetVelocity)
{
	m_param.pos = pos;

	// ワープ扱いにする場合は1フレーム前の位置も合わせる
	if (ResetVelocity)
	{
		m_param.oldPos = pos;
	}
}
//=========================================================
// 向きの設定
//=========================================================
void CTransformComponent::SetQuaternion(const D3DXQUATERNION& quat)
{
	// 計算誤差で長さがずれないように正規化しておく
	D3DXQuaternionNormalize(&m_param.quaternion, &quat);

	// 回転行列も更新
	D3DXMatrixRotationQuaternion(&m_param.mtxRotation, &m_param.quaternion);
}
//=========================================================
// 向きの設定
//=========================================================
void CTransformComponent::QuaternionYawPitchRoll(const D3DXVECTOR3& rot)
{
	D3DXQUATERNION quat;
	D3DXQuaternionRotationYawPitchRoll(&quat, rot.y, rot.x, rot.z);
	SetQuaternion(quat);
}
//=========================================================
// 拡大率の設定
//=========================================================
void CTransformComponent::SetScaling(const D3DXVECTOR3& scale)
{
	m_param.scale = scale;
}
//=========================================================
// 右方向の取得
//=========================================================
D3DXVECTOR3 CTransformComponent::GetRight(void) const
{
	const D3DXMATRIX& mtx = m_param.mtxRotation;
	return D3DXVECTOR3(mtx.m[0][0], mtx.m[0][1], mtx.m[0][2]);
}
//=========================================================
// 上方向の取得
//=========================================================
D3DXVECTOR3 CTransformComponent::GetUp(void) const
{
	const D3DXMATRIX& mtx = m_param.mtxRotation;
	return D3DXVECTOR3(mtx.m[1][0], mtx.m[1][1], mtx.m[1][2]);
}
//=========================================================
// 前方向の取得
//=========================================================
D3DXVECTOR3 CTransformComponent::GetForward(void) const
{
	const D3DXMATRIX& mtx = m_param.mtxRotation;
	return D3DXVECTOR3(mtx.m[2][0], mtx.m[2][1], mtx.m[2][2]);
}
//=========================================================
// 行列の計算
//=========================================================
void CTransformComponent::UpdateMatrix(void)
{
	D3DXMATRIX mtxScale, mtxOffsetRot, mtxOffsetTrans, mtxTrans;

	// 拡大縮小
	D3DXMatrixScaling(&mtxScale, m_param.scale.x, m_param.scale.y, m_param.scale.z);

	// オフセット
	D3DXMatrixRotationYawPitchRoll(&mtxOffsetRot, m_param.offsetRot.y, m_param.offsetRot.x, m_param.offsetRot.z);
	D3DXMatrixTranslation(&mtxOffsetTrans, m_param.offsetPos.x, m_param.offsetPos.y, m_param.offsetPos.z);

	// 回転行列 
	D3DXMatrixRotationQuaternion(&m_param.mtxRotation, &m_param.quaternion);

	// 移動
	D3DXMatrixTranslation(&mtxTrans, m_param.pos.x, m_param.pos.y, m_param.pos.z);

	// 拡大縮小 → オフセット回転 → オフセット移動 → 回転 → 移動
	m_param.mtxWorld = mtxScale * mtxOffsetRot * mtxOffsetTrans * m_param.mtxRotation * mtxTrans;
}
