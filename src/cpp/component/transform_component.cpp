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

#include <algorithm>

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
m_param{},
m_pParent(nullptr),
m_children{},
m_nVersion(0),
m_nParentVersion(0),
m_isDirty(true)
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
	// 消えた後に親や子から触られないようにする
	DetachAll();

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
	DetachAll();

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
	// 移動後の行列を計算 ( 変わった時だけ )
	RefreshMatrix();
}
//=========================================================
// 更新後処理
//=========================================================
void CTransformComponent::PostUpdate(void)
{
	// 当たり判定などで位置が補正された後の、最終的な行列を計算 ( 変わった時だけ )
	RefreshMatrix();
}
//=========================================================
// 時間を遅くしている間の、途中の見た目
//=========================================================
void CTransformComponent::UpdateSlow(float /*fRate*/)
{
	// 剛体やモーションが変えた分だけ計算し直す
	RefreshMatrix();
}
//=========================================================
// 位置の設定
//=========================================================
void CTransformComponent::SetPosition(const D3DXVECTOR3& pos, bool ResetVelocity)
{
	m_param.pos = pos;
	MarkDirty();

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
	MarkDirty();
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
	MarkDirty();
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

	// 親がいれば親の行列を掛ける
	if (m_pParent)
	{
		m_param.mtxWorld = m_param.mtxWorld * m_pParent->GetMtx();
	}

	// 計算済みにして、子に変わったことが伝わるように回数を進める
	m_isDirty = false;
	m_nVersion++;
	m_nParentVersion = m_pParent ? m_pParent->m_nVersion : 0;
}
//=========================================================
// 行列の計算 ( 自分か親が変わった時だけ )
//=========================================================
void CTransformComponent::RefreshMatrix(void)
{
	// 親が前に使った時から計算し直していれば、自分も計算し直す
	const bool isParentChanged = m_pParent && m_pParent->m_nVersion != m_nParentVersion;
	if (!m_isDirty && !isParentChanged) return;

	UpdateMatrix();
}
//=========================================================
// 親の設定
//=========================================================
bool CTransformComponent::SetParent(CTransformComponent* pParent, bool isKeepWorld)
{
	if (pParent == m_pParent) return true;

	// 自分や自分の子孫を親にすると循環する
	if (pParent == this || (pParent && pParent->IsAncestor(this))) return false;

	// 付け替える前のワールドの位置・向き
	const D3DXVECTOR3 worldPos = GetWorldPos();
	const D3DXQUATERNION worldQuat = GetWorldQuaternion();

	// 今の親から外す
	if (m_pParent)
	{
		auto& siblings = m_pParent->m_children;
		siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
	}

	// 新しい親に付ける
	m_pParent = pParent;
	if (m_pParent) m_pParent->m_children.push_back(this);
	MarkDirty();

	// ワールドを保つなら親から見た値に直す
	if (isKeepWorld)
	{
		SetWorldPosition(worldPos);
		SetWorldQuaternion(worldQuat);
	}

	UpdateMatrix();
	return true;
}
//=========================================================
// ワールドの位置 ( オフセットは含まない )
//=========================================================
D3DXVECTOR3 CTransformComponent::GetWorldPos(void) const
{
	if (m_pParent == nullptr) return m_param.pos;

	D3DXVECTOR3 worldPos;
	D3DXVec3TransformCoord(&worldPos, &m_param.pos, &m_pParent->GetMtx());
	return worldPos;
}
//=========================================================
// ワールドの向き
//=========================================================
D3DXQUATERNION CTransformComponent::GetWorldQuaternion(void) const
{
	if (m_pParent == nullptr) return m_param.quaternion;

	// 自分の向き → 親の向き の順に回す
	const D3DXQUATERNION parentQuat = m_pParent->GetWorldQuaternion();
	D3DXQUATERNION worldQuat;
	D3DXQuaternionMultiply(&worldQuat, &m_param.quaternion, &parentQuat);
	return worldQuat;
}
//=========================================================
// ワールドの位置で設定
//=========================================================
void CTransformComponent::SetWorldPosition(const D3DXVECTOR3& pos, bool ResetVelocity)
{
	if (m_pParent == nullptr)
	{
		SetPosition(pos, ResetVelocity);
		return;
	}

	// 親の行列の逆で親から見た位置に直す
	D3DXMATRIX mtxInv;
	D3DXMatrixInverse(&mtxInv, nullptr, &m_pParent->GetMtx());

	D3DXVECTOR3 localPos;
	D3DXVec3TransformCoord(&localPos, &pos, &mtxInv);
	SetPosition(localPos, ResetVelocity);
}
//=========================================================
// ワールドの向きで設定
//=========================================================
void CTransformComponent::SetWorldQuaternion(const D3DXQUATERNION& quat)
{
	if (m_pParent == nullptr)
	{
		SetQuaternion(quat);
		return;
	}

	// 親の向きを打ち消す
	const D3DXQUATERNION parentQuat = m_pParent->GetWorldQuaternion();
	const D3DXQUATERNION parentInv(-parentQuat.x, -parentQuat.y, -parentQuat.z, parentQuat.w);

	D3DXQUATERNION localQuat;
	D3DXQuaternionMultiply(&localQuat, &quat, &parentInv);
	SetQuaternion(localQuat);
}
//=========================================================
// 自分の親以上にいるか
//=========================================================
bool CTransformComponent::IsAncestor(const CTransformComponent* pTransform) const
{
	for (const CTransformComponent* pParent = m_pParent; pParent != nullptr; pParent = pParent->m_pParent)
	{
		if (pParent == pTransform) return true;
	}
	return false;
}
//=========================================================
// 親子関係を全部切る
//=========================================================
void CTransformComponent::DetachAll(void)
{
	// 親から外す
	if (m_pParent)
	{
		auto& siblings = m_pParent->m_children;
		siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
		m_pParent = nullptr;
		MarkDirty();
	}

	// 子は親無しにする
	for (CTransformComponent* pChild : m_children)
	{
		if (pChild)
		{
			pChild->m_pParent = nullptr;
			pChild->MarkDirty();
		}
	}
	m_children.clear();
}
