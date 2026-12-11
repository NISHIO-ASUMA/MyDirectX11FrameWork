//=========================================================
//
// Xファイルモデルのファクトリー [ object_x_factory.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/object_x_factory.h"
#include "component/transform_component.h"
#include "component/model_x_component.h"
#include "object/object_manager.h"

//=========================================================
// Xファイルモデルのオブジェクトを生成する
//=========================================================
CGameObject* ObjectXFactory::CreateNormalModel(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, const D3DXVECTOR3& scale, const char* pModelName, const D3DXCOLOR& col, CGameObject::PRIORITY priority)
{
	// オブジェクトの生成
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(priority);
	if (pObject == nullptr) return nullptr;

	// 空間情報
	if (pObject->AddComponent<CTransformComponent>(pos, rot, scale) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// モデル
	if (pObject->AddComponent<CModelXComponent>(pModelName, col) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
