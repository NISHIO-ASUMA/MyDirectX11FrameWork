//=========================================================
//
// メッシュのファクトリー [ mesh_factory.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/mesh_factory.h"
#include "component/transform_component.h"
#include "component/rigidbody_component.h"
#include "component/mesh_field_component.h"
#include "component/mesh_cylinder_component.h"
#include "component/mesh_ring_component.h"
#include "object/object_manager.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// メッシュの三角形そのままの当たり判定を付ける
	bool AddMeshCollider(CGameObject* pObject, CMeshComponent* pMesh, float fFriction)
	{
		if (pObject == nullptr || pMesh == nullptr) return false;

		// 剛体の設定
		CRigidBodyComponent::Desc desc;
		desc.shape = pMesh->CreateColliderShape();
		desc.motion = CRigidBodyComponent::MOTION_STATIC;
		desc.fFriction = fFriction;
		desc.group = PhysicsGroup::GROUP_GROUND;
		desc.mask = PhysicsGroup::MASK_ALL;

		return pObject->AddComponent<CRigidBodyComponent>(desc) != nullptr;
	}

	// 空間情報だけ持ったオブジェクトを作る
	CGameObject* CreateBaseObject(const D3DXVECTOR3& pos, const D3DXVECTOR3& rot, CGameObject::PRIORITY priority)
	{
		CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(priority);
		if (pObject == nullptr) return nullptr;

		if (pObject->AddComponent<CTransformComponent>(pos, rot) == nullptr)
		{
			pObject->SetDeath();
			return nullptr;
		}

		return pObject;
	}
}

//=========================================================
// フィールドを生成する
//=========================================================
CGameObject* MeshFactory::CreateField(const D3DXVECTOR3& pos, int nDivX, int nDivZ, const D3DXVECTOR2& blockSize, const char* pTexName, bool isCollision)
{
	FieldDesc desc;
	desc.field.nDivX = nDivX;
	desc.field.nDivZ = nDivZ;
	desc.field.blockSize = blockSize;
	desc.mesh.texName = pTexName ? pTexName : "";
	desc.mesh.texRepeat = D3DXVECTOR2(static_cast<float>(Mesh::ClampDiv(nDivX)), static_cast<float>(Mesh::ClampDiv(nDivZ)));
	desc.isCollision = isCollision;

	return CreateField(pos, desc);
}
//=========================================================
// フィールドを生成する
//=========================================================
CGameObject* MeshFactory::CreateField(const D3DXVECTOR3& pos, const FieldDesc& desc)
{
	// オブジェクトの生成
	CGameObject* pObject = CreateBaseObject(pos, desc.rot, desc.priority);
	if (pObject == nullptr) return nullptr;

	// フィールド
	CMeshFieldComponent* pField = pObject->AddComponent<CMeshFieldComponent>(desc.field, desc.mesh);
	if (pField == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 起伏 ( ノイズ → 丘・くぼみ の順 )
	pField->AddNoise(desc.noise);
	for (const Mesh::HillParam& hill : desc.hills)
	{
		pField->AddHill(hill);
	}

	// 当たり判定
	if (desc.isCollision && !AddMeshCollider(pObject, pField, desc.fFriction))
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// シリンダーを生成する
//=========================================================
CGameObject* MeshFactory::CreateCylinder(const D3DXVECTOR3& pos, float fRadius, float fHeight, int nDivRound, const char* pTexName, Mesh::FACE face, bool isCollision)
{
	CylinderDesc desc;
	desc.cylinder.fRadius = fRadius;
	desc.cylinder.fHeight = fHeight;
	desc.cylinder.nDivRound = nDivRound;
	desc.mesh.texName = pTexName ? pTexName : "";
	desc.mesh.face = face;
	desc.isCollision = isCollision;

	return CreateCylinder(pos, desc);
}
//=========================================================
// シリンダーを生成する
//=========================================================
CGameObject* MeshFactory::CreateCylinder(const D3DXVECTOR3& pos, const CylinderDesc& desc)
{
	// オブジェクトの生成
	CGameObject* pObject = CreateBaseObject(pos, desc.rot, desc.priority);
	if (pObject == nullptr) return nullptr;

	// シリンダー
	CMeshCylinderComponent* pCylinder = pObject->AddComponent<CMeshCylinderComponent>(desc.cylinder, desc.mesh);
	if (pCylinder == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 当たり判定
	if (desc.isCollision && !AddMeshCollider(pObject, pCylinder, desc.fFriction))
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// リングを生成する
//=========================================================
CGameObject* MeshFactory::CreateRing(const D3DXVECTOR3& pos, float fInnerRadius, float fOuterRadius, const D3DXCOLOR& col, int nDivRound, const char* pTexName)
{
	RingDesc desc;
	desc.ring.fInnerRadius = fInnerRadius;
	desc.ring.fOuterRadius = fOuterRadius;
	desc.ring.nDivRound = nDivRound;
	desc.mesh.col = col;
	desc.mesh.texName = pTexName ? pTexName : "";
	desc.mesh.face = Mesh::FACE_BOTH;

	return CreateRing(pos, desc);
}
//=========================================================
// リングを生成する
//=========================================================
CGameObject* MeshFactory::CreateRing(const D3DXVECTOR3& pos, const RingDesc& desc)
{
	// オブジェクトの生成
	CGameObject* pObject = CreateBaseObject(pos, desc.rot, desc.priority);
	if (pObject == nullptr) return nullptr;

	// リング
	if (pObject->AddComponent<CMeshRingComponent>(desc.ring, desc.mesh) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
