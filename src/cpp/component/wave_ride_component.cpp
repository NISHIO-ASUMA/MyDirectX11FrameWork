//=========================================================
//
// 地面の波に乗るコンポーネント [ wave_ride_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/wave_ride_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/rigidbody_component.h"
#include "component/mesh_field_component.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace WAVERIDEINFO
{
	constexpr float FPS = 60.0f;		// 1秒のフレーム数
	constexpr float MinWave = 0.01f;	// これより小さい波は無いのと同じ
	constexpr float JumpCheck = 100.0f;	// 入れた速さよりこれだけ上向きに速くなっていたらジャンプとみなす
}

//=========================================================
// コンストラクタ
//=========================================================
CWaveRideComponent::CWaveRideComponent() : CWaveRideComponent(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CWaveRideComponent::CWaveRideComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pTransform(nullptr),
m_pRigidBody(nullptr),
m_fWave(0.0f),
m_fSink(0.0f),
m_fSaveGravity(1.0f),
m_fLastPush(0.0f),
m_isStickLast(false),
m_isGravityOff(false),
m_isRide(false),
m_isEnable(true)
{
	// 剛体が位置を受け取った後、行列を作る前に動かす
	SetPriority(PRIORITY_PRETRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CWaveRideComponent::~CWaveRideComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CWaveRideComponent::Init(void)
{
	// 空間情報が無いと位置が分からない
	if (!GetOwner()->TryGetComponent(m_pTransform)) return E_FAIL;

	GetOwner()->TryGetComponent(m_pRigidBody);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CWaveRideComponent::Uninit(void)
{
	SetGravityOff(false);
	m_pTransform = nullptr;
	m_pRigidBody = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CWaveRideComponent::Update(void)
{
	m_isRide = false;
	m_fWave = 0.0f;
	if (!m_isEnable || m_pTransform == nullptr) return;

	// 剛体は後から付いた時のために無ければ探し直す
	if (m_pRigidBody == nullptr) GetOwner()->TryGetComponent(m_pRigidBody);

	// 足元の地面
	const D3DXVECTOR3 pos = m_pTransform->GetWorldPos();
	CMeshFieldComponent* pField = CMeshFieldComponent::FindField(pos);

	float fSurface = 0.0f;	// 波を入れた高さ
	float fBase = 0.0f;		// 波を入れない高さ ( 当たり判定の高さ )
	if (pField == nullptr || !pField->GetHeightAt(pos, fSurface) || !pField->GetBaseHeightAt(pos, fBase))
	{
		m_isStickLast = false;
		SetGravityOff(false);
		SetSink(m_fSink * (1.0f - m_desc.fSinkRate));
		return;
	}

	m_fWave = fSurface - fBase;
	const bool isNearGround = (pos.y - fBase) < m_desc.fGroundRange;
	const bool isOnWave = m_fWave > WAVERIDEINFO::MinWave && pos.y > fBase - m_desc.fGroundRange;

	// 波の山
	if (m_desc.isBounce)
	{
		UpdateBounce(pos, fSurface, isOnWave);
	}
	else
	{
		UpdateStick(pos, fSurface, isOnWave);
	}

	// 波の谷 : 地面に立っている時だけ見た目を下げる
	float fTargetSink = 0.0f;
	if (m_desc.isSink && m_fWave < -WAVERIDEINFO::MinWave && isNearGround)
	{
		fTargetSink = m_fWave;
	}

	SetSink(m_fSink + (fTargetSink - m_fSink) * m_desc.fSinkRate);
}
//=========================================================
// 波に乗るか
//=========================================================
void CWaveRideComponent::SetEnable(bool isEnable)
{
	m_isEnable = isEnable;

	// やめる時は見た目と重力を戻す
	if (!m_isEnable)
	{
		SetGravityOff(false);
		SetSink(0.0f);
	}
}
//=========================================================
// 足元を波の高さに合わせる
//=========================================================
void CWaveRideComponent::UpdateStick(const D3DXVECTOR3& pos, float fSurface, bool isOnWave)
{
	// 物理で動く物だけ
	if (m_pRigidBody == nullptr || !m_pRigidBody->IsDynamic())
	{
		SetGravityOff(false);
		m_isStickLast = false;
		return;
	}

	// 次の物理の更新で波の高さに届く速さ
	float fTarget = (fSurface - pos.y) * WAVERIDEINFO::FPS;
	fTarget = (std::max)((std::min)(fTarget, m_desc.fMaxPushSpeed), -m_desc.fMaxPushSpeed);

	// 波の上で、波から離れすぎていない時だけ沿わせる
	bool isStick = isOnWave && pos.y < fSurface + m_desc.fStickRange;

	// ジャンプした時は邪魔しない
	// 沿わせていた時は「前に入れた速さ」より速くなっていたら、誰かが上へ飛ばした
	const float fNow = m_pRigidBody->GetLinearVelocity().y;
	const float fBefore = m_isStickLast ? m_fLastPush : (std::max)(fTarget, 0.0f);
	const bool isJump = fNow > fBefore + WAVERIDEINFO::JumpCheck;
	if (isJump) isStick = false;

	if (!isStick)
	{
		// 沿わせ終わった時に上向きの速さが残っていると跳ねるので消す ( ジャンプは別 )
		if (m_isStickLast && !isJump && fNow > 0.0f)
		{
			m_pRigidBody->SetVerticalVelocity(0.0f);
		}

		SetGravityOff(false);
		m_isStickLast = false;
		return;
	}

	// 重力を止めて、足元を波の高さへ動かす ( 波が下がる時は一緒に下がる )
	SetGravityOff(true);
	m_pRigidBody->SetVerticalVelocity(fTarget);
	m_fLastPush = fTarget;
	m_isStickLast = true;
	m_isRide = true;
}
//=========================================================
// 波で押し上げる ( 跳ねる )
//=========================================================
void CWaveRideComponent::UpdateBounce(const D3DXVECTOR3& pos, float fSurface, bool isOnWave)
{
	SetGravityOff(false);
	m_isStickLast = false;

	// 足元が波より下なら押し上げる ( 下がる時は重力で戻る )
	if (!isOnWave || pos.y >= fSurface) return;
	if (m_pRigidBody == nullptr || !m_pRigidBody->IsDynamic()) return;

	// 1フレームで波の高さへ届く速さ ( 今の方が速ければそのまま )
	const float fPush = (std::min)((fSurface - pos.y) * WAVERIDEINFO::FPS, m_desc.fMaxPushSpeed);
	if (fPush > m_pRigidBody->GetLinearVelocity().y) m_pRigidBody->SetVerticalVelocity(fPush);

	m_isRide = true;
}
//=========================================================
// 沿わせている間は重力を止める
//=========================================================
void CWaveRideComponent::SetGravityOff(bool isOff)
{
	if (m_isGravityOff == isOff || m_pRigidBody == nullptr) return;

	if (isOff)
	{
		// 元の倍率を覚えて止める
		m_fSaveGravity = m_pRigidBody->GetGravityFactor();
		m_pRigidBody->SetGravityFactor(0.0f);
	}
	else
	{
		m_pRigidBody->SetGravityFactor(m_fSaveGravity);
	}

	m_isGravityOff = isOff;
}
//=========================================================
// 見た目の下げ量を Transform へ入れる
//=========================================================
void CWaveRideComponent::SetSink(float fSink)
{
	if (m_pTransform == nullptr) return;

	// ほとんど 0 なら 0 にする
	if (fabsf(fSink) < WAVERIDEINFO::MinWave) fSink = 0.0f;

	// 変わった時だけ入れる ( 行列の計算を増やさない )
	const float fDiff = fSink - m_fSink;
	m_fSink = fSink;
	if (fDiff == 0.0f) return;

	// 位置のオフセットは見た目だけ動く ( 物理の位置は変えない )
	CTransformComponent::Param param = m_pTransform->GetParameter();
	param.offsetPos.y += fDiff;
	m_pTransform->SetParameter(param);
}
