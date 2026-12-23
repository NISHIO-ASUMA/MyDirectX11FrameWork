//=========================================================
//
// 武器の当たり判定のコンポーネント [ weapon_hit_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/weapon_hit_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <algorithm>
#include "core/manager.h"
#include "physics/physics_world.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/motion_component.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace WEAPONHITINFO
{
	constexpr int NumSample = 5;	// 刃を何か所で調べるか
}

//=========================================================
// コンストラクタ
//=========================================================
CWeaponHitComponent::CWeaponHitComponent() : CWeaponHitComponent(Desc())
{

}
//=========================================================
// コンストラクタ ( 設定あり )
//=========================================================
CWeaponHitComponent::CWeaponHitComponent(const Desc& desc) : CComponent(),
m_desc(desc),
m_onHit(),
m_targets(),
m_pWeapon(nullptr),
m_lastBase(VECTOR3_NULL),
m_lastTip(VECTOR3_NULL),
m_nTime(0),
m_nHitInterval(0),
m_isFirst(true)
{
	// 武器が動いた後に調べる
	SetPriority(PRIORITY_POSTCOLLISION);
}
//=========================================================
// デストラクタ
//=========================================================
CWeaponHitComponent::~CWeaponHitComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CWeaponHitComponent::Init(void)
{
	FindWeapon();
	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CWeaponHitComponent::Uninit(void)
{
	m_onHit = nullptr;
	m_onCheck = nullptr;
	m_targets.clear();
	m_pWeapon = nullptr;
	m_nTime = 0;
}
//=========================================================
// 更新処理
//=========================================================
void CWeaponHitComponent::Update(void)
{
	if (!IsActive() || m_pWeapon == nullptr) return;
	m_nTime--;

	// また当たるまでの時間を進める
	if (m_nHitInterval > 0)
	{
		for (HitTarget& target : m_targets)
		{
			target.nCool--;
		}
		m_targets.erase(std::remove_if(m_targets.begin(), m_targets.end(),
			[](const HitTarget& target) { return target.nCool <= 0; }), m_targets.end());
	}

	// 今の刃の位置
	const D3DXMATRIX& mtx = m_pWeapon->GetMtx();
	D3DXVECTOR3 base, tip;
	D3DXVec3TransformCoord(&base, &m_desc.base, &mtx);
	D3DXVec3TransformCoord(&tip, &m_desc.tip, &mtx);

	const D3DXVECTOR3 lastBase = m_lastBase;
	const D3DXVECTOR3 lastTip = m_lastTip;
	m_lastBase = base;
	m_lastTip = tip;

	// 始めは前の位置が無い
	if (m_isFirst)
	{
		m_isFirst = false;
		return;
	}

	// 遅い時は当てない
	D3DXVECTOR3 move = tip - lastTip;
	if (D3DXVec3Length(&move) < m_desc.fMinSpeed) return;
	D3DXVec3Normalize(&move, &move);

	CPhysicsWorld* pWorld = CManager::GetInstance()->GetPhysicsWorld();
	if (pWorld == nullptr) return;

	// 当たった相手ごとに位置を足していく
	struct Result
	{
		CGameObject* pObject;
		D3DXVECTOR3 pos;
		int nNum;
	};
	std::vector<Result> results;

	auto Cast = [&](const D3DXVECTOR3& start, const D3DXVECTOR3& end)
		{
			const D3DXVECTOR3 diff = end - start;
			CPhysicsWorld::RAYCAST_HIT hit;
			if (!pWorld->RayCast(start, diff, D3DXVec3Length(&diff), hit, m_desc.mask, JPH::BodyID())) return;
			if (hit.pObject == nullptr || hit.pObject == GetOwner() || !CanHit(hit.pObject)) return;
			if (m_onCheck && !m_onCheck(hit.pObject)) return;

			for (Result& result : results)
			{
				if (result.pObject != hit.pObject) continue;
				result.pos += hit.pos;
				result.nNum++;
				return;
			}
			results.push_back({ hit.pObject, hit.pos, 1 });
		};

	// 刃の通った所 ( 前の位置 → 今の位置 )
	for (int nCnt = 0; nCnt < WEAPONHITINFO::NumSample; nCnt++)
	{
		const float fRate = static_cast<float>(nCnt) / (WEAPONHITINFO::NumSample - 1);
		Cast(lastBase + (lastTip - lastBase) * fRate, base + (tip - base) * fRate);
	}

	// 今の刃そのもの
	Cast(base, tip);

	// 知らせる ( 位置は平均 )
	for (const Result& result : results)
	{
		m_targets.push_back({ result.pObject, m_nHitInterval });

		// 自分と相手を少し止める
		if (m_desc.nHitStop > 0)
		{
			GetOwner()->SetHitStop(m_desc.nHitStop);
			result.pObject->SetHitStop(m_desc.nHitStop);
		}

		HIT hit;
		hit.pObject = result.pObject;
		hit.pos = result.pos / static_cast<float>(result.nNum);
		hit.dir = move;
		if (m_onHit) m_onHit(hit);
	}
}
//=========================================================
// 判定を始める
//=========================================================
void CWeaponHitComponent::Start(int nFrame, int nHitInterval)
{
	m_nTime = (std::max)(nFrame, 0);
	m_nHitInterval = (std::max)(nHitInterval, 0);
	m_targets.clear();
	m_isFirst = true;
}
//=========================================================
// 設定の変更
//=========================================================
void CWeaponHitComponent::SetDesc(const Desc& desc)
{
	m_desc = desc;
	m_isFirst = true;
	FindWeapon();
}
//=========================================================
// まだ当てていない相手か
//=========================================================
bool CWeaponHitComponent::CanHit(const CGameObject* pObject) const
{
	for (const HitTarget& target : m_targets)
	{
		if (target.pObject == pObject) return false;
	}
	return true;
}
//=========================================================
// 武器の空間情報を探す
//=========================================================
void CWeaponHitComponent::FindWeapon(void)
{
	m_pWeapon = nullptr;

	// モーションがあれば武器のパーツ
	CGameObject* pWeapon = GetOwner();
	CMotionComponent* pMotion = nullptr;
	if (m_desc.nPartIdx >= 0 && GetOwner()->TryGetComponent(pMotion)) pWeapon = pMotion->GetPart(m_desc.nPartIdx);

	if (pWeapon) pWeapon->TryGetComponent(m_pWeapon);
}
