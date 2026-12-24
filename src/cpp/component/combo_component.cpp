//=========================================================
//
// コンボのコンポーネント [ combo_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/combo_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include "Factory/effect_factory.h"
#include "component/character_component.h"
#include "component/motion_component.h"
#include "component/player_component.h"
#include "component/transform_component.h"
#include "component/weapon_hit_component.h"
#include "object/game_object.h"
#include "utility/tween.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace COMBOINFO
{
	constexpr float FPS = 60.0f;	// 1秒のフレーム数
}

//=========================================================
// コンストラクタ
//=========================================================
CComboComponent::CComboComponent(const std::vector<Attack>& attacks) : CComponent(),
m_attacks(attacks),
m_pPlayer(nullptr),
m_pCharacter(nullptr),
m_pTransform(nullptr),
m_pMotion(nullptr),
m_pWeaponHit(nullptr),
m_stepDir(VECTOR3_NULL),
m_fStep(0.0f),
m_nIdx(-1),
m_isHit(false),
m_isStep(false),
m_isReserve(false)
{
	// モーションより先に切り替える
	SetPriority(PRIORITY_NONE);
}
//=========================================================
// デストラクタ
//=========================================================
CComboComponent::~CComboComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CComboComponent::Init(void)
{
	// 使う物を探す ( 先に付けておく )
	if (!GetOwner()->TryGetComponent(m_pPlayer) || !GetOwner()->TryGetComponent(m_pCharacter) ||
		!GetOwner()->TryGetComponent(m_pTransform) || !GetOwner()->TryGetComponent(m_pMotion))
	{
		OutputDebugStringA("[CComboComponent] CPlayerComponent・CCharacterComponent・CMotionComponent を先に付けてください\n");
		return E_FAIL;
	}

	GetOwner()->TryGetComponent(m_pWeaponHit);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CComboComponent::Uninit(void)
{
	Reset();
	m_pPlayer = nullptr;
	m_pCharacter = nullptr;
	m_pTransform = nullptr;
	m_pMotion = nullptr;
	m_pWeaponHit = nullptr;
}
//=========================================================
// 更新処理
//=========================================================
void CComboComponent::Update(void)
{
	if (!IsActive()) return;

	const Attack& attack = m_attacks[m_nIdx];

	// 途中でよろけた時や、モーションが最後まで終わった時はコンボも終わり
	if (!m_pPlayer->IsAction() || m_pMotion->GetMotionType() != attack.nMotion)
	{
		Reset();
		return;
	}

	const int nFrame = m_pMotion->GetFrame();

	// 振りかぶりから斬る所まで、前へ踏み込む
	UpdateStep(attack, nFrame);

	// 斬り終わったら、回避で止められるようにする
	m_pPlayer->SetDodgeCancel(nFrame >= attack.nDodge);

	// 振り始めたら、当たり判定と軌跡を出す
	if (!m_isHit && nFrame >= attack.nHitStart)
	{
		StartHit(attack);
	}

	// 予約があれば、移れるようになったらすぐ次の攻撃へ
	if (m_isReserve && nFrame >= attack.nCancel)
	{
		StartAttack(attack.nNext);
		return;
	}

	// 次を押さなかったら、動けるようにして終わり ( 動くまでは、構えに戻る動きを続ける )
	if (nFrame >= attack.nEnd)
	{
		Reset();
		m_pPlayer->EndAction(true);
	}
}
//=========================================================
// 攻撃ボタンが押された時
//=========================================================
bool CComboComponent::Input(void)
{
	if (m_pPlayer == nullptr || m_pMotion == nullptr || m_attacks.empty()) return false;

	// 攻撃していなければ1撃目 ( 回避中・パリィ中・よろけている時は出せない )
	if (!IsActive())
	{
		if (m_pPlayer->IsAction()) return false;

		StartAttack(0);
		return IsActive();
	}

	// 攻撃中なら次の攻撃を予約する ( 早すぎる時と、最後の攻撃の時は覚えない )
	const Attack& attack = m_attacks[m_nIdx];
	if (attack.nNext < 0 || m_pMotion->GetFrame() < attack.nInputStart) return false;

	m_isReserve = true;
	return true;
}
//=========================================================
// 今の攻撃のフレーム
//=========================================================
int CComboComponent::GetFrame(void) const
{
	return IsActive() && m_pMotion ? m_pMotion->GetFrame() : 0;
}
//=========================================================
// 攻撃を出す
//=========================================================
void CComboComponent::StartAttack(int nIdx)
{
	// 前の攻撃の状態を消す
	Reset();

	// 設定の番号やモーション番号の書き間違いは出さない
	if (nIdx < 0 || nIdx >= static_cast<int>(m_attacks.size())) return;

	const Attack& attack = m_attacks[nIdx];
	if (attack.nMotion < 0 || attack.nMotion >= m_pMotion->GetMotionCount()) return;

	m_pPlayer->PlayAction(attack.nMotion, Config::BLEND_FRAME);
	if (attack.nStart > 0) m_pMotion->SkipFrame(attack.nStart);
	TurnToInput();

	m_nIdx = nIdx;
}
//=========================================================
// 入力の方を向く
//=========================================================
void CComboComponent::TurnToInput(void)
{
	// ロックオン中は CPlayerComponent が敵の方を向かせている
	if (m_pPlayer->GetLockOnEnemy()) return;

	// 押している方へ向く ( 押していなければ今の向きのまま。モデルの正面は -Z )
	const D3DXVECTOR3 dir = m_pPlayer->GetMoveInput();
	if (D3DXVec3LengthSq(&dir) > 0.0f) m_pCharacter->SetAngle(atan2f(-dir.x, -dir.z));
}
//=========================================================
// 踏み込みを始める
//=========================================================
void CComboComponent::StartStep(const Attack& attack)
{
	m_isStep = true;

	// ふつうは向いている方へ、決めた距離だけ進む
	const float fAngle = m_pCharacter->GetTargetAngle();
	m_stepDir = D3DXVECTOR3(-sinf(fAngle), 0.0f, -cosf(fAngle));
	m_fStep = attack.fMove;

	const CTransformComponent* pEnemy = m_pPlayer->GetLockOnEnemy();
	if (pEnemy == nullptr) return;

	// ロックオン中は敵の方へ進んで、敵の手前で止まる ( もう近ければ動かない )
	D3DXVECTOR3 toEnemy = pEnemy->GetWorldPos() - m_pTransform->GetWorldPos();
	toEnemy.y = 0.0f;
	const float fDistance = D3DXVec3Length(&toEnemy);
	m_fStep = std::clamp(fDistance - Config::STOP_RANGE, 0.0f, attack.fMove);
	if (m_fStep > 0.0f) m_stepDir = toEnemy / fDistance;
}
//=========================================================
// 踏み込む
//=========================================================
void CComboComponent::UpdateStep(const Attack& attack, int nFrame)
{
	if (attack.fMove <= 0.0f || nFrame < attack.nMoveStart || nFrame >= attack.nMoveEnd) return;

	// 敵が動いていてもいいように、向きと距離は踏み込む時に決める
	if (!m_isStep) StartStep(attack);

	// 始めは速く、斬る時にはゆっくりになる
	const float fLength = static_cast<float>(attack.nMoveEnd - attack.nMoveStart);
	const float fNow = Tween::Ease(Tween::EASE_OUT_QUAD, (nFrame - attack.nMoveStart) / fLength);
	const float fNext = Tween::Ease(Tween::EASE_OUT_QUAD, (nFrame + 1 - attack.nMoveStart) / fLength);

	// このフレームで進む分を、1秒の速さに直して渡す
	m_pCharacter->MoveVelocity(m_stepDir * (m_fStep * (fNext - fNow) * COMBOINFO::FPS));
}
//=========================================================
// 当たり判定と軌跡を出す
//=========================================================
void CComboComponent::StartHit(const Attack& attack)
{
	m_isHit = true;
	if (m_pWeaponHit == nullptr) return;

	// 振っている間だけ出す
	const int nFrame = (std::max)(attack.nHitEnd - attack.nHitStart, 1);
	m_pWeaponHit->Start(nFrame, attack.nHitInterval);

	// 軌跡は当たり判定と同じ刃の位置を使う
	const CWeaponHitComponent::Desc& weapon = m_pWeaponHit->GetDesc();
	EffectFactory::StartSlashTrail(GetOwner(), weapon.nPartIdx, weapon.base, weapon.tip, nFrame, attack.fPower);
}
//=========================================================
// 攻撃していない状態に戻す
//=========================================================
void CComboComponent::Reset(void)
{
	m_nIdx = -1;
	m_isHit = false;
	m_isStep = false;
	m_isReserve = false;
}
