//=========================================================
//
// パリィのコンポーネント [ parry_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/parry_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include <cmath>
#include "component/character_component.h"
#include "component/motion_component.h"
#include "component/player_component.h"
#include "component/transform_component.h"
#include "object/game_object.h"
#include "utility/tween.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace PARRYINFO
{
	constexpr float FPS = 60.0f;	// 1秒のフレーム数
	constexpr int BlendFrame = 4;	// モーションを切り替える時になじませる時間
}

//=========================================================
// コンストラクタ
//=========================================================
CParryComponent::CParryComponent() : CParryComponent(Desc())
{

}
//=========================================================
// コンストラクタ
//=========================================================
CParryComponent::CParryComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pTransform(nullptr),
m_pCharacter(nullptr),
m_pPlayer(nullptr),
m_pMotion(nullptr),
m_slideDir(VECTOR3_NULL),
m_nSlideTime(-1),
m_nTime(0),
m_nEndTime(0),
m_isActive(false),
m_isSuccess(false)
{
	// キャラクターより先に滑る速さを渡す
	SetPriority(PRIORITY_NONE);

}
//=========================================================
// デストラクタ
//=========================================================
CParryComponent::~CParryComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CParryComponent::Init(void)
{
	// 使う物を探す ( 先に付けておく )
	if (!GetOwner()->TryGetComponent(m_pTransform)) return E_FAIL;
	if (!GetOwner()->TryGetComponent(m_pCharacter)) return E_FAIL;
	if (!GetOwner()->TryGetComponent(m_pPlayer)) return E_FAIL;
	if (!GetOwner()->TryGetComponent(m_pMotion)) return E_FAIL;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CParryComponent::Uninit(void)
{
	m_pTransform = nullptr;
	m_pCharacter = nullptr;
	m_pPlayer = nullptr;
	m_pMotion = nullptr;
	m_isActive = false;
}
//=========================================================
// 更新処理
//=========================================================
void CParryComponent::Update(void)
{
	UpdateSlide();

	if (!m_isActive) return;

	// 途中で攻撃を受けてよろけたら終わり
	if (m_pMotion->GetMotionType() != m_desc.nMotion)
	{
		m_isActive = false;
		return;
	}

	// 時間が来たら動けるようにする
	m_nTime++;
	if (m_nTime < m_nEndTime) return;

	m_isActive = false;
	m_pPlayer->EndAction();
}
//=========================================================
// パリィを始める
//=========================================================
bool CParryComponent::Start(void)
{
	if (m_isActive || m_pPlayer == nullptr || m_pPlayer->IsAction()) return false;

	// 刀を振る所から再生する
	m_pPlayer->PlayAction(m_desc.nMotion, PARRYINFO::BlendFrame);
	m_pMotion->SkipFrame(m_desc.nMotionStart);

	m_nTime = 0;
	m_nEndTime = m_desc.nMissFrame;
	m_isActive = true;
	m_isSuccess = false;

	return true;
}
//=========================================================
// 弾いた時に呼ぶ
//=========================================================
void CParryComponent::Success(const D3DXVECTOR3& enemyPos)
{
	if (!IsParry()) return;

	// 失敗した時より早く動けるようにする
	m_isSuccess = true;
	m_nEndTime = m_nTime + m_desc.nSuccessFrame;

	// 相手の方をすぐ向く ( モデルの正面は -Z )
	D3DXVECTOR3 dir = enemyPos - m_pTransform->GetWorldPos();
	dir.y = 0.0f;
	if (D3DXVec3Length(&dir) < 0.01f) return;

	m_pCharacter->SetAngle(atan2f(-dir.x, -dir.z), true);

	// 相手と反対の方へ滑り始める
	D3DXVec3Normalize(&dir, &dir);
	m_slideDir = -dir;
	m_nSlideTime = 0;
}
//=========================================================
// 後ろへ滑る
//=========================================================
void CParryComponent::UpdateSlide(void)
{
	if (m_nSlideTime < 0) return;

	// なめらかに動き出して、足で踏ん張るように長めに減速して止まる
	const int nFrame = (std::max)(m_desc.nSlideFrame, 1);
	const float fNow = Tween::EaseSlide(static_cast<float>(m_nSlideTime) / nFrame);
	const float fNext = Tween::EaseSlide(static_cast<float>(m_nSlideTime + 1) / nFrame);

	// このフレームで進む分を、1秒の速さに直して渡す
	m_pCharacter->MoveVelocity(m_slideDir * (m_desc.fSlideDistance * (fNext - fNow) * PARRYINFO::FPS));

	// 終わり
	if (++m_nSlideTime >= nFrame) m_nSlideTime = -1;
}
//=========================================================
// 今攻撃が来たら弾けるか
//=========================================================
bool CParryComponent::IsParry(void) const
{
	return m_isActive && !m_isSuccess && m_nTime <= m_desc.nWindow;
}
