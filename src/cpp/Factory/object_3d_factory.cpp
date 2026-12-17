//=========================================================
//
// 3Dオブジェクトのファクトリー [ object_3d_factory.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/object_3d_factory.h"
#include "component/transform_component.h"
#include "component/polygon_3d_component.h"
#include "component/billboard_component.h"
#include "object/object_manager.h"

//=========================================================
// 3Dポリゴンのオブジェクトを生成する
//=========================================================
CGameObject* Object3DFactory::CreatePolygon(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR2& size, const D3DXCOLOR& col, const char* pTexName, CGameObject::PRIORITY priority)
{
	// オブジェクトの生成
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(priority);
	if (pObject == nullptr) return nullptr;

	// 空間情報コンポーネントの追加
	if (pObject->AddComponent<CTransformComponent>(pos, rot) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 3Dポリゴンコンポーネントの追加
	if (pObject->AddComponent<CPolygon3DComponent>(size, col, pTexName) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// 当たり判定付きの3Dポリゴンを生成する
//=========================================================
CGameObject* Object3DFactory::CreatePhysicsPolygon(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR2& size,
	const D3DXCOLOR& col, const char* pTexName, CGameObject::PRIORITY priority)
{
	// シンプル関数から必要情報を生成
	CGameObject* pObject = CreatePolygon(pos, rot, size, col, pTexName, priority);
	if (pObject == nullptr) return nullptr;

	// 剛体のパラメータ
	CRigidBodyComponent::Desc floorDesc;
	floorDesc.fFriction = 1.0f;
	floorDesc.group = PhysicsGroup::GROUP_GROUND;
	floorDesc.mask = PhysicsGroup::MASK_ALL;
	floorDesc.shape = ColliderShape::Box(D3DXVECTOR3(size.x * 0.5f, 0.5f, size.y * 0.5f));
	floorDesc.motion = CRigidBodyComponent::MOTION_STATIC;

	// 剛体の生成
	if (pObject->AddComponent<CRigidBodyComponent>(floorDesc) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// ビルボードのオブジェクトを生成する
//=========================================================
CGameObject* Object3DFactory::CreateBillboard(const D3DXVECTOR3& pos, const D3DXVECTOR2& size, const D3DXCOLOR& col, const char* pTexName, bool isLockY, CGameObject::PRIORITY priority)
{
	// オブジェクトの生成
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(priority);
	if (pObject == nullptr) return nullptr;

	// 空間情報
	if (pObject->AddComponent<CTransformComponent>(pos) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// ビルボード
	if (pObject->AddComponent<CBillboardComponent>(size, col, pTexName, isLockY) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// 当たり判定だけのオブジェクトを生成する
//=========================================================
CGameObject* Object3DFactory::CreateCollider(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const CRigidBodyComponent::Desc& desc)
{
	// オブジェクトの生成
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject();
	if (pObject == nullptr) return nullptr;

	// 空間情報
	if (pObject->AddComponent<CTransformComponent>(pos, rot) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 剛体
	if (pObject->AddComponent<CRigidBodyComponent>(desc) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
