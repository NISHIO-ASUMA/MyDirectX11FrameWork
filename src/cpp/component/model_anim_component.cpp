//=========================================================
//
// モデルのアニメーションコンポーネント [ model_anim_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/model_anim_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/rigidbody_component.h"
#include "component/model_x_component.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// 空間情報と剛体を探す
	HRESULT FindTransform(CGameObject* pOwner, CTransformComponent*& pTransform, CRigidBodyComponent*& pRigidBody, const char* pName)
	{
		pOwner->TryGetComponent(pRigidBody);
		if (pOwner->TryGetComponent(pTransform)) return S_OK;

		OutputDebugStringA(pName);
		OutputDebugStringA(" : CTransformComponent を先に付けてください\n");
		return E_FAIL;
	}

	// 空間情報を動かしてよいか ( DYNAMIC の剛体は物理が動かすのでだめ )
	bool CanMoveTransform(const CTransformComponent* pTransform, const CRigidBodyComponent* pRigidBody, const char* pName)
	{
		if (pTransform == nullptr) return false;

		if (pRigidBody && pRigidBody->IsDynamic())
		{
			OutputDebugStringA(pName);
			OutputDebugStringA(" : DYNAMIC の剛体が付いているので再生しません ( KINEMATIC にしてください )\n");
			return false;
		}
		return true;
	}
}

//=========================================================
// 位置 : コンストラクタ
//=========================================================
CModelPositionAnimComponent::CModelPositionAnimComponent() : CAnimComponent(),
m_pTransform(nullptr),
m_pRigidBody(nullptr)
{

}
//=========================================================
// 位置 : デストラクタ
//=========================================================
CModelPositionAnimComponent::~CModelPositionAnimComponent()
{

}
//=========================================================
// 位置 : 初期化処理
//=========================================================
HRESULT CModelPositionAnimComponent::Init(void)
{
	return FindTransform(GetOwner(), m_pTransform, m_pRigidBody, "[CModelPositionAnimComponent]");
}
//=========================================================
// 位置 : 今の値
//=========================================================
D3DXVECTOR3 CModelPositionAnimComponent::GetCurrent(void) const
{
	return m_pTransform ? m_pTransform->GetPos() : VECTOR3_NULL;
}
//=========================================================
// 位置 : 書き込む
//=========================================================
void CModelPositionAnimComponent::Apply(const D3DXVECTOR3& value)
{
	// 続けて動くので1フレーム前の位置は残す
	if (m_pTransform) m_pTransform->SetPosition(value, false);
}
//=========================================================
// 位置 : 再生してよいか
//=========================================================
bool CModelPositionAnimComponent::CanPlay(void) const
{
	return CanMoveTransform(m_pTransform, m_pRigidBody, "[CModelPositionAnimComponent]");
}

//=========================================================
// 向き : コンストラクタ
//=========================================================
CModelRotationAnimComponent::CModelRotationAnimComponent() : CAnimComponent(),
m_pTransform(nullptr),
m_pRigidBody(nullptr),
m_isShortest(true)
{

}
//=========================================================
// 向き : デストラクタ
//=========================================================
CModelRotationAnimComponent::~CModelRotationAnimComponent()
{

}
//=========================================================
// 向き : 初期化処理
//=========================================================
HRESULT CModelRotationAnimComponent::Init(void)
{
	return FindTransform(GetOwner(), m_pTransform, m_pRigidBody, "[CModelRotationAnimComponent]");
}
//=========================================================
// 向き : 今の値
//=========================================================
D3DXVECTOR3 CModelRotationAnimComponent::GetCurrent(void) const
{
	return m_pTransform ? AnimHelper::QuaternionToEuler(m_pTransform->GetParameter().quaternion) : VECTOR3_NULL;
}
//=========================================================
// 向き : 書き込む
//=========================================================
void CModelRotationAnimComponent::Apply(const D3DXVECTOR3& value)
{
	if (m_pTransform) m_pTransform->QuaternionYawPitchRoll(value);
}
//=========================================================
// 向き : 再生してよいか
//=========================================================
bool CModelRotationAnimComponent::CanPlay(void) const
{
	return CanMoveTransform(m_pTransform, m_pRigidBody, "[CModelRotationAnimComponent]");
}
//=========================================================
// 向き : 近い方へ回るように目標を直す
//=========================================================
D3DXVECTOR3 CModelRotationAnimComponent::AdjustTo(const D3DXVECTOR3& from, const D3DXVECTOR3& to) const
{
	if (!m_isShortest) return to;

	return D3DXVECTOR3(
		from.x + AnimHelper::NormalAngle(to.x - from.x),
		from.y + AnimHelper::NormalAngle(to.y - from.y),
		from.z + AnimHelper::NormalAngle(to.z - from.z));
}

//=========================================================
// 拡大率 : コンストラクタ
//=========================================================
CModelScaleAnimComponent::CModelScaleAnimComponent() : CAnimComponent(),
m_pTransform(nullptr),
m_pRigidBody(nullptr)
{

}
//=========================================================
// 拡大率 : デストラクタ
//=========================================================
CModelScaleAnimComponent::~CModelScaleAnimComponent()
{

}
//=========================================================
// 拡大率 : 初期化処理
//=========================================================
HRESULT CModelScaleAnimComponent::Init(void)
{
	return FindTransform(GetOwner(), m_pTransform, m_pRigidBody, "[CModelScaleAnimComponent]");
}
//=========================================================
// 拡大率 : 今の値
//=========================================================
D3DXVECTOR3 CModelScaleAnimComponent::GetCurrent(void) const
{
	return m_pTransform ? m_pTransform->GetParameter().scale : INITSCALE;
}
//=========================================================
// 拡大率 : 書き込む
//=========================================================
void CModelScaleAnimComponent::Apply(const D3DXVECTOR3& value)
{
	if (m_pTransform) m_pTransform->SetScaling(value);
}
//=========================================================
// 拡大率 : 再生してよいか
//=========================================================
bool CModelScaleAnimComponent::CanPlay(void) const
{
	return CanMoveTransform(m_pTransform, m_pRigidBody, "[CModelScaleAnimComponent]");
}

//=========================================================
// 色 : コンストラクタ
//=========================================================
CModelColorAnimComponent::CModelColorAnimComponent() : CAnimComponent(),
m_pModel(nullptr)
{

}
//=========================================================
// 色 : デストラクタ
//=========================================================
CModelColorAnimComponent::~CModelColorAnimComponent()
{

}
//=========================================================
// 色 : 初期化処理
//=========================================================
HRESULT CModelColorAnimComponent::Init(void)
{
	if (GetOwner()->TryGetComponent(m_pModel)) return S_OK;

	OutputDebugStringA("[CModelColorAnimComponent] : CModelXComponent を先に付けてください\n");
	return E_FAIL;
}
//=========================================================
// 色 : 今の値
//=========================================================
D3DXCOLOR CModelColorAnimComponent::GetCurrent(void) const
{
	return m_pModel ? m_pModel->GetColor() : COLOR_WHITE;
}
//=========================================================
// 色 : 書き込む
//=========================================================
void CModelColorAnimComponent::Apply(const D3DXCOLOR& value)
{
	if (m_pModel) m_pModel->SetColor(value);
}
