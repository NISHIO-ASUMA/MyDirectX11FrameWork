//=========================================================
//
// エフェクトのファクトリー [ effect_factory.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/effect_factory.h"
#include "Factory/object_3d_factory.h"
#include "Factory/object_x_factory.h"

#include "component/billboard_component.h"
#include "component/billboard_anim_component.h"
#include "component/model_anim_component.h"
#include "component/sprite_anim_component.h"
#include "component/life_component.h"
#include "component/particle_emitter_component.h"
#include "component/gpu_particle_emitter_component.h"
#include "component/transform_component.h"
#include "object/object_manager.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	// 0か
	bool IsZero(const D3DXVECTOR3& v) { return v.x == 0.0f && v.y == 0.0f && v.z == 0.0f; }

	// 同じ値か
	bool IsSame(const D3DXVECTOR3& a, const D3DXVECTOR3& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

	// 寿命を付ける
	bool AddLife(CGameObject* pObject, int nLife)
	{
		if (pObject->AddComponent<CLifeComponent>(nLife) != nullptr) return true;

		pObject->SetDeath();
		return false;
	}

	// 寿命の間ずっと同じ速さで動かす
	void AddMove(CGameObject* pObject, const D3DXVECTOR3& move, int nLife)
	{
		if (IsZero(move)) return;

		if (CModelPositionAnimComponent* pMove = pObject->AddComponent<CModelPositionAnimComponent>())
		{
			pMove->PlayBy(move * static_cast<float>(nLife), nLife);
		}
	}

	// エミッターのオブジェクトを作る
	template<class T>
	CGameObject* CreateEmitterObject(const D3DXVECTOR3& pos, const Particle::Desc& desc, const D3DXVECTOR3& rot)
	{
		// オブジェクトの生成
		CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(CGameObject::PRIORITY_EFFECT);
		if (pObject == nullptr) return nullptr;

		// 空間情報
		if (pObject->AddComponent<CTransformComponent>(pos, rot) == nullptr)
		{
			pObject->SetDeath();
			return nullptr;
		}

		// エミッター
		if (pObject->AddComponent<T>(desc) == nullptr)
		{
			pObject->SetDeath();
			return nullptr;
		}

		return pObject;
	}
}

//=========================================================
// ポリゴンエフェクトを生成する
//=========================================================
CGameObject* EffectFactory::CreatePolygonEffect(const D3DXVECTOR3& pos, const D3DXVECTOR2& size, const D3DXCOLOR& col, int nLife, const char* pTexName)
{
	PolygonDesc desc;
	desc.size = size;
	desc.col = col;
	desc.nLife = nLife;
	desc.pTexName = pTexName;
	return CreatePolygonEffect(pos, desc);
}
//=========================================================
// ポリゴンエフェクトを生成する
//=========================================================
CGameObject* EffectFactory::CreatePolygonEffect(const D3DXVECTOR3& pos, const PolygonDesc& desc)
{
	// 見た目
	CGameObject* pObject = Object3DFactory::CreateBillboard(pos, desc.size, desc.col, desc.pTexName, desc.isLockY, CGameObject::PRIORITY_EFFECT);
	if (pObject == nullptr) return nullptr;

	pObject->GetComponent<CBillboardComponent>()->SetBlend(desc.blend);

	// 寿命
	if (!AddLife(pObject, desc.nLife)) return nullptr;

	// 大きさ
	if (desc.fEndScale != 1.0f)
	{
		if (CBillboardSizeAnimComponent* pSize = pObject->AddComponent<CBillboardSizeAnimComponent>())
		{
			pSize->PlayTo(desc.size * desc.fEndScale, desc.nLife, desc.ease);
		}
	}

	// 透明度
	if (desc.fEndAlpha != desc.col.a)
	{
		if (CBillboardAlphaAnimComponent* pAlpha = pObject->AddComponent<CBillboardAlphaAnimComponent>())
		{
			pAlpha->PlayTo(desc.fEndAlpha, desc.nLife, desc.ease);
		}
	}

	// 回転
	if (desc.fSpin != 0.0f)
	{
		if (CBillboardRotationAnimComponent* pSpin = pObject->AddComponent<CBillboardRotationAnimComponent>())
		{
			pSpin->PlayBy(desc.fSpin, desc.nLife);
		}
	}

	// 移動
	AddMove(pObject, desc.move, desc.nLife);

	return pObject;
}
//=========================================================
// 連番画像エフェクトを生成する
//=========================================================
CGameObject* EffectFactory::CreateSpriteEffect(const D3DXVECTOR3& pos, const D3DXVECTOR2& size, const char* pTexName, int nDivX, int nDivY, int nInterval)
{
	SpriteDesc desc;
	desc.size = size;
	desc.pTexName = pTexName;
	desc.nDivX = nDivX;
	desc.nDivY = nDivY;
	desc.nInterval = nInterval;
	return CreateSpriteEffect(pos, desc);
}
//=========================================================
// 連番画像エフェクトを生成する
//=========================================================
CGameObject* EffectFactory::CreateSpriteEffect(const D3DXVECTOR3& pos, const SpriteDesc& desc)
{
	// 見た目
	CGameObject* pObject = Object3DFactory::CreateBillboard(pos, desc.size, desc.col, desc.pTexName, desc.isLockY, CGameObject::PRIORITY_EFFECT);
	if (pObject == nullptr) return nullptr;

	pObject->GetComponent<CBillboardComponent>()->SetBlend(desc.blend);

	// コマ送り ( 寿命が無ければ1回で消える )
	const bool isUseLife = desc.nLife > 0;
	const CSpriteAnimComponent::END end = isUseLife ? CSpriteAnimComponent::END_LOOP : CSpriteAnimComponent::END_DEATH;
	if (pObject->AddComponent<CSpriteAnimComponent>(desc.nDivX, desc.nDivY, desc.nInterval, end, desc.nNumFrame) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 寿命
	if (isUseLife && !AddLife(pObject, desc.nLife)) return nullptr;

	return pObject;
}
//=========================================================
// モデルエフェクトを生成する
//=========================================================
CGameObject* EffectFactory::CreateModelEffect(const D3DXVECTOR3& pos, const char* pModelName, int nLife, float fEndScale, const D3DXCOLOR& col)
{
	ModelDesc desc;
	desc.pModelName = pModelName;
	desc.nLife = nLife;
	desc.endScale = D3DXVECTOR3(fEndScale, fEndScale, fEndScale);
	desc.col = col;
	return CreateModelEffect(pos, desc);
}
//=========================================================
// モデルエフェクトを生成する
//=========================================================
CGameObject* EffectFactory::CreateModelEffect(const D3DXVECTOR3& pos, const ModelDesc& desc)
{
	// 見た目
	CGameObject* pObject = ObjectXFactory::CreateNormalModel(pos, desc.rot, desc.startScale, desc.pModelName, desc.col, CGameObject::PRIORITY_EFFECT);
	if (pObject == nullptr) return nullptr;

	// 寿命
	if (!AddLife(pObject, desc.nLife)) return nullptr;

	// 拡大率
	if (!IsSame(desc.startScale, desc.endScale))
	{
		if (CModelScaleAnimComponent* pScale = pObject->AddComponent<CModelScaleAnimComponent>())
		{
			pScale->PlayTo(desc.endScale, desc.nLife, desc.ease);
		}
	}

	// 透明度 ( 色はそのまま )
	if (desc.fEndAlpha != desc.col.a)
	{
		if (CModelColorAnimComponent* pColor = pObject->AddComponent<CModelColorAnimComponent>())
		{
			D3DXCOLOR endCol = desc.col;
			endCol.a = desc.fEndAlpha;
			pColor->PlayTo(endCol, desc.nLife, desc.ease);
		}
	}

	// 回転
	if (!IsZero(desc.spin))
	{
		if (CModelRotationAnimComponent* pSpin = pObject->AddComponent<CModelRotationAnimComponent>())
		{
			pSpin->PlayBy(desc.spin, desc.nLife);
		}
	}

	// 移動
	AddMove(pObject, desc.move, desc.nLife);

	return pObject;
}
//=========================================================
// パーティクルのエミッターを生成する ( 基本は GPU )
//=========================================================
CGameObject* EffectFactory::CreateParticleEmitter(const D3DXVECTOR3& pos, const Particle::Desc& desc, const D3DXVECTOR3& rot)
{
	// モデル・並べ替えは GPU では出せないので CPU で出す
	if (!Particle::CanUseGPU(desc))
	{
		OutputDebugStringA("[EffectFactory] モデル・並べ替えを使うので CPU のパーティクルで出します\n");
		return CreateCPUParticleEmitter(pos, desc, rot);
	}

	return CreateEmitterObject<CGPUParticleEmitterComponent>(pos, desc, rot);
}
//=========================================================
// CPU で計算するパーティクルのエミッターを生成する
//=========================================================
CGameObject* EffectFactory::CreateCPUParticleEmitter(const D3DXVECTOR3& pos, const Particle::Desc& desc, const D3DXVECTOR3& rot)
{
	return CreateEmitterObject<CParticleEmitterComponent>(pos, desc, rot);
}
//=========================================================
// 粒が全方向へはじけるパーティクルを生成する
//=========================================================
CGameObject* EffectFactory::CreateParticleBurst(const D3DXVECTOR3& pos, int nNum, const D3DXCOLOR& col, float fSpeed, const char* pTexName)
{
	Particle::Desc desc;
	desc.nMaxParticle = nNum;
	desc.nBurst = nNum;
	desc.fRate = 0.0f;
	desc.isDeathOnEnd = true;
	desc.fSpread = D3DX_PI;
	desc.fSpeedMin = fSpeed * 0.3f;
	desc.fSpeedMax = fSpeed;
	desc.gravity = D3DXVECTOR3(0.0f, -0.08f, 0.0f);
	desc.fDrag = 0.03f;
	desc.nLifeMin = 30;
	desc.nLifeMax = 50;
	desc.fSizeMin = 6.0f;
	desc.fSizeMax = 12.0f;
	desc.startCol = col;
	desc.endCol = D3DXCOLOR(col.r, col.g, col.b, 0.0f);
	desc.pTexName = pTexName;
	return CreateParticleEmitter(pos, desc);
}
//=========================================================
// モデルの破片が飛び散るパーティクルを生成する
//=========================================================
CGameObject* EffectFactory::CreateModelParticleBurst(const D3DXVECTOR3& pos, const char* pModelName, int nNum, float fSpeed, float fScale, const D3DXCOLOR& col)
{
	Particle::Desc desc;
	desc.pModelName = pModelName;
	desc.nMaxParticle = nNum;
	desc.nBurst = nNum;
	desc.fRate = 0.0f;
	desc.isDeathOnEnd = true;
	desc.fSpread = D3DX_PI * 0.6f;
	desc.fSpeedMin = fSpeed * 0.4f;
	desc.fSpeedMax = fSpeed;
	desc.gravity = D3DXVECTOR3(0.0f, -0.2f, 0.0f);
	desc.nLifeMin = 50;
	desc.nLifeMax = 70;
	desc.fSizeMin = fScale * 0.5f;
	desc.fSizeMax = fScale;
	desc.fEndScale = 0.0f;
	desc.ease = Tween::EASE_IN_CUBIC;
	desc.fSpinMin = 0.05f;
	desc.fSpinMax = 0.2f;
	desc.startCol = col;
	desc.endCol = col;
	return CreateCPUParticleEmitter(pos, desc);
}
