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
#include "component/character_glow_component.h"
#include "component/afterimage_component.h"
#include "component/mesh_field_component.h"
#include "component/mesh_ring_component.h"
#include "Factory/mesh_factory.h"
#include "component/trail_component.h"
#include "component/motion_component.h"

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

	// 閃光のテクスチャ
	constexpr const char* StreakTex = "Effect/effect_streak.png";	// 光の線
	constexpr const char* FlareTex = "Effect/effect_flare.png";	// 中心の光

	// 閃光の1つ ( 画面のピクセル数の大きさ・加算・一番手前 ) を作る
	CGameObject* CreateFlashPart(CTransformComponent* pParent, const D3DXVECTOR3& pos, const char* pTexName, const D3DXCOLOR& col,
		const D3DXVECTOR2& startSize, const D3DXVECTOR2& endSize, float fRot, float fSpin, int nLife)
	{
		CGameObject* pObject = Object3DFactory::CreateBillboard(pos, startSize, col, pTexName, false, CGameObject::PRIORITY_EFFECT);
		if (pObject == nullptr) return nullptr;

		CBillboardComponent* pBillboard = pObject->GetComponent<CBillboardComponent>();
		pBillboard->SetScreenSize(true);
		pBillboard->SetBlend(CRenderer::BLEND_ADD);
		pBillboard->SetDepth(CRenderer::DEPTH_DISABLE);
		pBillboard->SetDrawRange(0.0f);
		pBillboard->SetAlphaClip(0.0f);
		pBillboard->SetRotation(fRot);

		// 親に付ける ( 位置は親から見た位置になる )
		if (pParent) pObject->GetComponent<CTransformComponent>()->SetParent(pParent);

		// 寿命
		if (!AddLife(pObject, nLife)) return nullptr;

		// 細く・小さくなる ( 最初は速く、後はゆっくり )
		if (CBillboardSizeAnimComponent* pSize = pObject->AddComponent<CBillboardSizeAnimComponent>())
		{
			pSize->PlayTo(endSize, nLife, Tween::EASE_OUT_QUAD);
		}

		// 薄くなる ( 明るいまま少し残って、最後に消える )
		if (CBillboardAlphaAnimComponent* pAlpha = pObject->AddComponent<CBillboardAlphaAnimComponent>())
		{
			pAlpha->PlayTo(0.0f, nLife, Tween::EASE_IN_QUAD);
		}

		// 回る
		if (fSpin != 0.0f)
		{
			if (CBillboardRotationAnimComponent* pRot = pObject->AddComponent<CBillboardRotationAnimComponent>())
			{
				pRot->PlayBy(fSpin, nLife, Tween::EASE_OUT_QUAD);
			}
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
//=========================================================
// 攻撃の予兆の閃光を生成する
//=========================================================
CGameObject* EffectFactory::CreateWarningFlash(const D3DXVECTOR3& pos, const D3DXCOLOR& col, CTransformComponent* pFollow)
{
	FlashDesc desc;
	desc.col = col;
	desc.pFollow = pFollow;
	desc.nLife = 45;
	return CreateWarningFlash(pos, desc);
}
//=========================================================
// 攻撃の予兆の閃光を生成する
//=========================================================
CGameObject* EffectFactory::CreateWarningFlash(const D3DXVECTOR3& pos, const FlashDesc& desc)
{
	const int nLife = desc.nLife;

	// 中心の光 ( 大きく出て小さくなりながら少し回る )。線はこれの子にする
	const D3DXVECTOR2 flareSize(desc.fFlareSize, desc.fFlareSize);
	CGameObject* pRoot = CreateFlashPart(desc.pFollow, pos, FlareTex, desc.coreCol,
		flareSize * 1.2f, flareSize * 0.4f, 0.0f, D3DX_PI * 0.125f, nLife);
	if (pRoot == nullptr) return nullptr;

	CTransformComponent* pRootTransform = pRoot->GetComponent<CTransformComponent>();

	// 線の長さ ( 0 なら、端の細い所まで入れて画面の幅いっぱい )
	const float fLength = desc.fLineLength > 0.0f ? desc.fLineLength : SCREEN_WIDTH * 2.0f;
	const float fWidth = desc.fLineWidth;
	const float fCoreWidth = fWidth * 0.35f;

	// 線を1方向出す ( 色の付いた太い線 + 白っぽい細い芯 )
	auto CreateLine = [&](float fRot)
		{
			CreateFlashPart(pRootTransform, VECTOR3_NULL, StreakTex, desc.col,
				D3DXVECTOR2(fLength, fWidth), D3DXVECTOR2(fLength, fWidth * desc.fEndWidth), fRot, 0.0f, nLife);

			D3DXCOLOR coreCol = desc.coreCol;
			coreCol.a *= 0.6f;
			CreateFlashPart(pRootTransform, VECTOR3_NULL, StreakTex, coreCol,
				D3DXVECTOR2(fLength, fCoreWidth), D3DXVECTOR2(fLength, fCoreWidth * desc.fEndWidth), fRot, 0.0f, nLife);
		};

	if (desc.isHorizontal) CreateLine(desc.fAngle);
	if (desc.isVertical) CreateLine(desc.fAngle + D3DX_PI * 0.5f);

	return pRoot;
}
//=========================================================
// 画面のブラーをかける
//=========================================================
CGameObject* EffectFactory::CreateScreenBlur(int nLife, float fAlpha, float fScale, CTransformComponent* pFollow)
{
	CBlurComponent::Desc desc;
	desc.nLife = nLife;
	desc.fAlpha = fAlpha;
	desc.fScale = fScale;
	return CreateScreenBlur(VECTOR3_NULL, desc, pFollow);
}
//=========================================================
// 画面のブラーをかける ( 細かく決める )
//=========================================================
CGameObject* EffectFactory::CreateScreenBlur(const D3DXVECTOR3& pos, const CBlurComponent::Desc& desc, CTransformComponent* pFollow)
{
	// 見た目は無いので描画番号は何でもよい
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(CGameObject::PRIORITY_NONE);
	if (pObject == nullptr) return nullptr;

	// 空間情報 ( 流れの中心の位置 )
	CTransformComponent* pTransform = pObject->AddComponent<CTransformComponent>(pos);
	if (pTransform == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 付いていく相手がいれば、その位置を中心にする
	CBlurComponent::Desc blurDesc = desc;
	if (pFollow)
	{
		pTransform->SetParent(pFollow);
		blurDesc.isUseWorldPos = true;
	}

	// ブラー
	if (pObject->AddComponent<CBlurComponent>(blurDesc) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// キャラクターを決めた時間だけ光らせる
//=========================================================
CCharacterGlowComponent* EffectFactory::StartCharacterGlow(CGameObject* pTarget, int nFrame, const D3DXCOLOR& col, int nFadeIn, int nFadeOut)
{
	if (pTarget == nullptr) return nullptr;

	// 無ければ付ける ( あれば今のを使う )
	CCharacterGlowComponent* pGlow = pTarget->AddComponent<CCharacterGlowComponent>();
	if (pGlow == nullptr) return nullptr;

	pGlow->Start(nFrame, col, nFadeIn, nFadeOut);
	return pGlow;
}
//=========================================================
// キャラクターの残像を決めた時間だけ出す
//=========================================================
CAfterImageComponent* EffectFactory::StartAfterImage(CGameObject* pTarget, int nFrame, const D3DXCOLOR& col, int nInterval, int nLife)
{
	if (pTarget == nullptr) return nullptr;

	// 無ければ付ける ( あれば今のを使う )
	CAfterImageComponent* pAfterImage = pTarget->AddComponent<CAfterImageComponent>();
	if (pAfterImage == nullptr) return nullptr;

	pAfterImage->Start(nFrame, col, nInterval, nLife);
	return pAfterImage;
}
//=========================================================
// 地面を波打たせる
//=========================================================
bool EffectFactory::CreateGroundWave(const D3DXVECTOR3& pos, float fHeight, int nLife)
{
	Mesh::WaveParam wave;
	wave.fHeight = fHeight;
	wave.nLife = nLife;

	return CreateGroundWave(pos, wave);
}
//=========================================================
// 地面を波打たせる
//=========================================================
bool EffectFactory::CreateGroundWave(const D3DXVECTOR3& pos, const Mesh::WaveParam& wave, CGameObject* pField)
{
	// 地面を決める ( 無ければ位置の下を探す )
	CMeshFieldComponent* pMeshField = nullptr;
	if (pField)
	{
		pField->TryGetComponent(pMeshField);
	}
	else
	{
		pMeshField = CMeshFieldComponent::FindField(pos);
	}

	if (pMeshField == nullptr) return false;

	pMeshField->AddWave(pos, wave);
	return true;
}
//=========================================================
// 地面を広がる衝撃波を出す
//=========================================================
CGameObject* EffectFactory::CreateShockwave(const D3DXVECTOR3& pos, const D3DXCOLOR& col, float fRadius, int nLife, bool isFollowGround)
{
	ShockwaveDesc desc;
	desc.wave.col = col;
	desc.wave.fEndRadius = fRadius;
	desc.wave.nLife = nLife;
	desc.isFollowGround = isFollowGround;

	return CreateShockwave(pos, desc);
}
//=========================================================
// 地面を広がる衝撃波を出す
//=========================================================
CGameObject* EffectFactory::CreateShockwave(const D3DXVECTOR3& pos, const ShockwaveDesc& desc)
{
	// 両面見える加算のリング
	MeshFactory::RingDesc ring;
	ring.ring.nDivRound = desc.nDivRound;
	ring.ring.fOuterRadius = desc.wave.fStartRadius;
	ring.ring.fInnerRadius = (std::max)(desc.wave.fStartRadius - desc.wave.fStartWidth, 0.0f);
	ring.mesh.texName = desc.pTexName ? desc.pTexName : "";
	ring.mesh.face = Mesh::FACE_BOTH;
	ring.mesh.blend = desc.blend;
	ring.mesh.depth = CRenderer::DEPTH_NOWRITE;
	ring.mesh.isGlow = desc.isGlow;
	ring.mesh.fIntensity = desc.fIntensity;
	ring.priority = CGameObject::PRIORITY_EFFECT;

	CGameObject* pObject = MeshFactory::CreateRing(pos, ring);
	if (pObject == nullptr) return nullptr;

	// 地面に沿わせる
	CMeshRingComponent* pRing = nullptr;
	if (desc.isFollowGround && pObject->TryGetComponent(pRing))
	{
		pRing->SetFollowGround(true, desc.fGroundOffset);
	}

	// 広げる
	if (pObject->AddComponent<CShockwaveComponent>(desc.wave) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// 剣の軌跡を出す
//=========================================================
CTrailComponent* EffectFactory::StartSwordTrail(CGameObject* pTarget, int nPartIdx, const D3DXVECTOR3& base, const D3DXVECTOR3& tip, int nFrame, const D3DXCOLOR& col)
{
	TrailDesc desc;
	desc.trail.headCol = col;
	desc.trail.tailCol = D3DXCOLOR(col.r, col.g, col.b, 0.0f);

	return StartSwordTrail(pTarget, nPartIdx, base, tip, nFrame, desc);
}
//=========================================================
// 剣の軌跡を出す
//=========================================================
CTrailComponent* EffectFactory::StartSwordTrail(CGameObject* pTarget, int nPartIdx, const D3DXVECTOR3& base, const D3DXVECTOR3& tip, int nFrame, const TrailDesc& desc)
{
	if (pTarget == nullptr) return nullptr;

	// 追いかける相手 ( モーションがあれば武器のパーツ )
	CGameObject* pFollow = pTarget;
	CMotionComponent* pMotion = nullptr;
	if (nPartIdx >= 0 && pTarget->TryGetComponent(pMotion))
	{
		pFollow = pMotion->GetPart(nPartIdx);
	}

	CTransformComponent* pFollowTransform = nullptr;
	if (pFollow == nullptr || !pFollow->TryGetComponent(pFollowTransform)) return nullptr;

	// 頂点はワールドの位置なので原点に置く
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(CGameObject::PRIORITY_EFFECT);
	if (pObject == nullptr) return nullptr;

	if (pObject->AddComponent<CTransformComponent>(VECTOR3_NULL) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 両面見える加算の帯
	Mesh::Desc mesh;
	mesh.texName = desc.pTexName ? desc.pTexName : "";
	mesh.face = Mesh::FACE_BOTH;
	mesh.blend = desc.blend;
	mesh.depth = CRenderer::DEPTH_NOWRITE;
	mesh.isGlow = true;
	mesh.isVertexColor = true;
	mesh.fIntensity = desc.fIntensity;

	CTrailComponent* pTrail = pObject->AddComponent<CTrailComponent>(desc.trail, mesh);
	if (pTrail == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	// 追いかけて記録を始める
	pTrail->SetTarget(pFollowTransform, base, tip);
	pTrail->SetDeathOnEnd(desc.isDeathOnEnd);
	pTrail->Start(nFrame);

	return pTrail;
}
//=========================================================
// 地面へのたたきつけ
//=========================================================
void EffectFactory::CreateGroundSlam(const D3DXVECTOR3& pos, float fPower)
{
	SlamDesc desc;

	// 波 ( 大きくゆっくり )
	desc.wave.fHeight = 25.0f * fPower;
	desc.wave.fSpeed = 6.0f;
	desc.wave.fWaveLength = 90.0f;
	desc.wave.nNumWave = 3;
	desc.wave.nLife = 100;

	// 衝撃波 ( 波より少し速く広がる )
	desc.shockwave.wave.col = D3DXCOLOR(1.0f, 0.75f, 0.45f, 1.0f);
	desc.shockwave.wave.fStartRadius = 20.0f;
	desc.shockwave.wave.fEndRadius = 300.0f * fPower;
	desc.shockwave.wave.fStartWidth = 60.0f;
	desc.shockwave.wave.fEndWidth = 8.0f;
	desc.shockwave.wave.nLife = 40;

	// ブラー ( 短く強め )
	desc.blur.fAlpha = (std::min)(0.6f * fPower, 0.9f);
	desc.blur.fScale = 1.02f;
	desc.blur.nLife = 30;
	desc.blur.nFadeIn = 2;
	desc.blur.nFadeOut = 20;

	// 土ぼこり
	desc.nDust = static_cast<int>(150 * fPower);

	CreateGroundSlam(pos, desc);
}
//=========================================================
// 地面へのたたきつけ
//=========================================================
void EffectFactory::CreateGroundSlam(const D3DXVECTOR3& pos, const SlamDesc& desc)
{
	// 高さは地面に合わせる ( 地面が無ければそのまま )
	D3DXVECTOR3 groundPos = pos;
	if (CMeshFieldComponent* pField = CMeshFieldComponent::FindField(pos))
	{
		pField->GetBaseHeightAt(pos, groundPos.y);
	}

	// 地面を波打たせる
	if (desc.isWave) CreateGroundWave(groundPos, desc.wave);

	// 地面を広がる衝撃波
	if (desc.isShockwave) CreateShockwave(groundPos, desc.shockwave);

	// たたきつけた所を中心に画面を流す
	if (desc.isBlur)
	{
		CBlurComponent::Desc blur = desc.blur;
		blur.isUseWorldPos = true;
		CreateScreenBlur(groundPos, blur);
	}

	// 土ぼこり ( 少し上から )
	if (desc.nDust > 0)
	{
		CreateParticleBurst(groundPos + D3DXVECTOR3(0.0f, 5.0f, 0.0f), desc.nDust, desc.dustCol, desc.fDustSpeed);
	}
}
