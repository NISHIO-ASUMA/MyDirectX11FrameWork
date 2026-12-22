//=========================================================
//
// キャラクターファクトリー [ charactor_factory.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/charactor_factory.h"
#include "component/transform_component.h"
#include "component/motion_component.h"
#include "component/rigidbody_component.h"
#include "component/character_component.h"
#include "component/player_component.h"
#include "component/wave_ride_component.h"
#include "component/dodge_component.h"
#include "object/object_manager.h"

//=========================================================
// モーション付きの基本キャラクターを生成する
//=========================================================
CGameObject* CharactorFactory::SimpleCharactor(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const char* pMotionFile, CGameObject::PRIORITY priority)
{
	// 本体の生成
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(priority);
	if (pObject == nullptr) return nullptr;

	// 空間情報コンポーネントの追加
	if (pObject->AddComponent<CTransformComponent>(pos, rot) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// モーションコンポーネントの追加
	if (pObject->AddComponent<CMotionComponent>(pMotionFile) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// カプセルの剛体を持ったキャラクターを生成する
//=========================================================
CGameObject* CharactorFactory::PhysicsCharactor(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const char* pMotionFile,
	float fRadius, float fHeight, PhysicsGroup::Type group, CGameObject::PRIORITY priority)
{
	// 見た目とモーション
	CGameObject* pObject = SimpleCharactor(pos, rot, pMotionFile, priority);
	if (pObject == nullptr) return nullptr;

	// 円柱部分の半分の高さ
	const float fHalfHeight = (std::max)(fHeight * 0.5f - fRadius, 0.1f);

	// 剛体のパラメータ設定
	CRigidBodyComponent::Desc rbparam;
	rbparam.shape = ColliderShape::Capsule(fRadius, fHalfHeight, D3DXVECTOR3(0.0f, fHalfHeight + fRadius, 0.0f));	// 足元が原点になるよう上にずらす
	rbparam.motion = CRigidBodyComponent::MOTION_DYNAMIC;
	rbparam.fFriction = 1.0f;
	rbparam.isAllowSleep = false;
	rbparam.isLockRotation = true;
	rbparam.group = group;
	rbparam.mask = PhysicsGroup::MASK_ALL;

	// 剛体の追加
	if (pObject->AddComponent<CRigidBodyComponent>(rbparam) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// キャラクターコンポーネントの追加
	if (pObject->AddComponent<CCharacterComponent>() == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 回避コンポーネントの追加
	if (pObject->AddComponent<CDodgeComponent>() == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// プレイヤーコンポーネントの追加
	if (pObject->AddComponent<CPlayerComponent>() == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 地面の波に乗るコンポーネントの追加
	if (pObject->AddComponent<CWaveRideComponent>() == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
