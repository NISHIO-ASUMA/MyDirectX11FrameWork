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
#include "object/object_manager.h"

//=========================================================
// 3Dポリゴンのオブジェクトを生成する
//=========================================================
CGameObject* Object3DFactory::CreatePolygon(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR2& size, const D3DXCOLOR& col, const char* pTexName, CGameObject::PRIORITY priority)
{
	// オブジェクトの生成
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(priority);
	if (pObject == nullptr) return nullptr;

	// 空間情報
	if (pObject->AddComponent<CTransformComponent>(pos, rot) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 3Dポリゴン
	if (pObject->AddComponent<CPolygon3DComponent>(size, col, pTexName) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
