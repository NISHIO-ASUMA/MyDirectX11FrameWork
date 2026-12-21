//=========================================================
//
// 地面の高さに合わせるコンポーネント [ ground_follow_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/ground_follow_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/mesh_field_component.h"

//=========================================================
// コンストラクタ
//=========================================================
CGroundFollowComponent::CGroundFollowComponent() : CGroundFollowComponent(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CGroundFollowComponent::CGroundFollowComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pTransform(nullptr),
m_tilt(VECTOR2_NULL),
m_isOnField(false),
m_isEnable(true)
{
	// 横に動かす処理の後、行列を作る前に高さを決める
	SetPriority(PRIORITY_PRETRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CGroundFollowComponent::~CGroundFollowComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CGroundFollowComponent::Init(void)
{
	// 空間情報が無いと位置が分からない
	if (!GetOwner()->TryGetComponent(m_pTransform)) return E_FAIL;

	// 作った時から地面の上に置く
	Update();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CGroundFollowComponent::Uninit(void)
{
	m_pTransform = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CGroundFollowComponent::Update(void)
{
	m_isOnField = false;
	if (!m_isEnable || m_pTransform == nullptr) return;

	// 足元の地面
	D3DXVECTOR3 pos = m_pTransform->GetWorldPos();
	CMeshFieldComponent* pField = CMeshFieldComponent::FindField(pos);
	if (pField == nullptr) return;

	float fHeight = 0.0f;
	const bool isFound = m_desc.isWave ? pField->GetHeightAt(pos, fHeight) : pField->GetBaseHeightAt(pos, fHeight);
	if (!isFound) return;

	m_isOnField = true;

	// 高さを合わせる ( 変わった時だけ入れる )
	const float fTargetY = fHeight + m_desc.fOffset;
	if (pos.y != fTargetY)
	{
		pos.y = fTargetY;
		m_pTransform->SetWorldPosition(pos, false);
	}

	// 傾き
	if (!m_desc.isAlign) return;

	D3DXVECTOR3 nor(0.0f, 1.0f, 0.0f);
	pField->GetNormalAt(pos, nor);

	// 地面の向きを自分の向きから見た向きにする ( 自分の Y の回転があっても合う )
	D3DXMATRIX mtxInv;
	D3DXMatrixInverse(&mtxInv, nullptr, &m_pTransform->GetMtxRot());
	D3DXVec3TransformNormal(&nor, &nor, &mtxInv);
	D3DXVec3Normalize(&nor, &nor);

	// 上向きを地面の向きへ倒す回転 ( Z で左右 → X で前後 )
	const D3DXVECTOR2 target(atan2f(nor.z, nor.y), asinf((std::max)((std::min)(-nor.x, 1.0f), -1.0f)));
	SetTilt(m_tilt + (target - m_tilt) * m_desc.fAlignRate);
}
//=========================================================
// 合わせるか
//=========================================================
void CGroundFollowComponent::SetEnable(bool isEnable)
{
	m_isEnable = isEnable;

	// やめる時は傾きを戻す
	if (!m_isEnable) SetTilt(VECTOR2_NULL);
}
//=========================================================
// 傾きを Transform へ入れる
//=========================================================
void CGroundFollowComponent::SetTilt(const D3DXVECTOR2& tilt)
{
	if (m_pTransform == nullptr) return;
	if (tilt.x == m_tilt.x && tilt.y == m_tilt.y) return;

	m_tilt = tilt;

	// 向きのオフセットの X・Z だけ使う ( Y は触らない )
	CTransformComponent::Param param = m_pTransform->GetParameter();
	param.offsetRot.x = m_tilt.x;
	param.offsetRot.z = m_tilt.y;
	m_pTransform->SetParameter(param);
}
