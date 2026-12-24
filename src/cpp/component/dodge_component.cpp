//=========================================================
//
// 回避のコンポーネント [ dodge_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/dodge_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "object/game_object.h"
#include "component/character_component.h"
#include "component/motion_component.h"
#include "core/manager.h"
#include "Factory/effect_factory.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace DODGEINFO
{
	constexpr float FPS = 60.0f;			// 1秒のフレーム数
	constexpr float DirMin = 0.01f;			// これより短い向きは入力なし
	constexpr int AfterImageInterval = 3;	// 残像を写す間隔
	constexpr int AfterImageLife = 12;		// 残像が消えるまでの時間
}

//=========================================================
// コンストラクタ
//=========================================================
CDodgeComponent::CDodgeComponent() : CDodgeComponent(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CDodgeComponent::CDodgeComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_pCharacter(nullptr),
m_pMotion(nullptr),
m_dir(VECTOR3_NULL),
m_isJust(false),
m_nTime(-1),
m_nCool(0)
{
	// キャラクターより先に速さを渡す
	SetPriority(PRIORITY_NONE);
}
//=========================================================
// デストラクタ
//=========================================================
CDodgeComponent::~CDodgeComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CDodgeComponent::Init(void)
{
	// 動かす先が必要
	if (!GetOwner()->TryGetComponent(m_pCharacter))
	{
		OutputDebugStringA("[CDodgeComponent] CCharacterComponent を先に付けてください\n");
		return E_FAIL;
	}

	GetOwner()->TryGetComponent(m_pMotion);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CDodgeComponent::Uninit(void)
{
	m_pCharacter = nullptr;
	m_pMotion = nullptr;
	m_onCheckJust = nullptr;
	m_onJust = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CDodgeComponent::Update(void)
{
	if (m_pCharacter == nullptr) return;

	if (!IsDodge())
	{
		if (m_nCool > 0) m_nCool--;
		return;
	}

	// 世界の時間を遅くする ( ジャスト回避の時は長く )
	if (m_isJust)
	{
		if (m_nTime == m_desc.nJustSlowStart) CManager::GetInstance()->StartSlow(m_desc.nJustSlowFrame, m_desc.fJustSlowRate, m_desc.nJustSlowFade);
	}
	else if (m_desc.nSlowFrame > 0 && m_nTime == m_desc.nSlowStart)
	{
		CManager::GetInstance()->StartSlow(m_desc.nSlowFrame, m_desc.fSlowRate, m_desc.nSlowFade);
	}

	// 今のフレームで進む分を速さにする ( 動き終わったら止まる )
	float fSpeed = 0.0f;
	if (m_nTime < m_desc.nMoveFrame)
	{
		const float fNow = Tween::Ease(m_desc.ease, static_cast<float>(m_nTime) / m_desc.nMoveFrame);
		const float fNext = Tween::Ease(m_desc.ease, static_cast<float>(m_nTime + 1) / m_desc.nMoveFrame);
		fSpeed = m_desc.fDistance * (fNext - fNow) * DODGEINFO::FPS;
	}
	m_pCharacter->MoveVelocity(m_dir * fSpeed);

	// 終わり
	if (++m_nTime >= (std::max)(m_desc.nEndFrame, m_desc.nMoveFrame))
	{
		m_nTime = -1;
		m_nCool = m_desc.nCoolFrame;
	}
}
//=========================================================
// 回避を始める
//=========================================================
bool CDodgeComponent::Start(const D3DXVECTOR3& dir)
{
	if (m_pCharacter == nullptr || IsDodge() || m_nCool > 0 || !m_pCharacter->IsGround()) return false;

	// 横の向きだけ使う ( 入力が無ければ今向いている方。モデルの正面は -Z )
	m_dir = D3DXVECTOR3(dir.x, 0.0f, dir.z);
	if (D3DXVec3Length(&m_dir) < DODGEINFO::DirMin)
	{
		const float fAngle = m_pCharacter->GetAngle();
		m_dir = D3DXVECTOR3(-sinf(fAngle), 0.0f, -cosf(fAngle));
	}
	D3DXVec3Normalize(&m_dir, &m_dir);

	// 前転なので、すぐ進む方を向く
	m_pCharacter->SetAngle(atan2f(-m_dir.x, -m_dir.z), true);
	m_nTime = 0;

	// 敵の攻撃に合わせて避けたら、ジャスト回避
	m_isJust = m_onCheckJust && m_onCheckJust();
	if (m_isJust && m_onJust) m_onJust();

	// モーション
	if (m_pMotion && m_desc.nMotion >= 0 && m_desc.nMotion < m_pMotion->GetMotionCount())
	{
		m_pMotion->SetMotion(m_desc.nMotion, m_desc.nBlendFrame, true);
		m_pMotion->SetLoop(false);
	}

	// 残像
	if (m_desc.isAfterImage)
	{
		EffectFactory::StartAfterImage(GetOwner(), m_desc.nMoveFrame, m_desc.afterImageCol, DODGEINFO::AfterImageInterval, DODGEINFO::AfterImageLife);
	}

	return true;
}
//=========================================================
// 無敵か
//=========================================================
bool CDodgeComponent::IsInvincible(void) const
{
	// ジャスト回避の間はずっと当たらない
	if (IsJust()) return true;

	return IsDodge() && m_nTime >= m_desc.nInvincibleStart && m_nTime < m_desc.nInvincibleStart + m_desc.nInvincibleFrame;
}
