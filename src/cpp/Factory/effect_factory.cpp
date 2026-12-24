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
#include "Factory/mesh_factory.h"

#include "component/billboard_component.h"
#include "component/billboard_anim_component.h"
#include "component/model_anim_component.h"
#include "component/sprite_anim_component.h"
#include "component/life_component.h"
#include "component/particle_emitter_component.h"
#include "component/gpu_particle_emitter_component.h"
#include "component/transform_component.h"
#include "component/character_glow_component.h"
#include "component/afterimage_component.h"
#include "component/mesh_field_component.h"
#include "component/mesh_ring_component.h"
#include "component/trail_component.h"
#include "component/motion_component.h"
#include "core/manager.h"
#include "core/camera.h"
#include "object/object_manager.h"
#include "scene/load_list.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	constexpr float HeavyPower = 1.5f;		// 斬撃の強さがこれ以上なら、重い攻撃の演出にする
	constexpr float HeavyCrossAngle = 1.2f;	// 重い攻撃の、2本目の線の傾き
	constexpr int HeavyShakeLife = 24;		// 重い攻撃で揺れる時間

	// ワールドの向きを、画面の上の角度にする
	float CalcScreenAngle(const D3DXVECTOR3& dir)
	{
		CCamera* pCamera = CManager::GetInstance()->GetCamera();
		if (pCamera == nullptr) return 0.0f;

		D3DXVECTOR3 front = pCamera->GetPosR() - pCamera->GetPosV();
		const D3DXVECTOR3 worldUp(0.0f, 1.0f, 0.0f);
		D3DXVECTOR3 right, up;
		D3DXVec3Normalize(&front, &front);
		D3DXVec3Cross(&right, &worldUp, &front);
		D3DXVec3Normalize(&right, &right);
		D3DXVec3Cross(&up, &front, &right);
		return atan2f(D3DXVec3Dot(&dir, &up), D3DXVec3Dot(&dir, &right));
	}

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
	// 時間を遅くしている間も普通の速さで動くように、エフェクトの描画番号にする
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(CGameObject::PRIORITY_EFFECT);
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
	pTrail->SetStopObject(pTarget);
	pTrail->SetDeathOnEnd(desc.isDeathOnEnd);
	pTrail->Start(nFrame);

	return pTrail;
}
//=========================================================
// 大きい斬撃の軌跡を出す
//=========================================================
void EffectFactory::StartSlashTrail(CGameObject* pTarget, int nPartIdx, const D3DXVECTOR3& base, const D3DXVECTOR3& tip, int nFrame, float fPower)
{
	// 強いほど、刃の外へ長く伸ばす
	SlashDesc desc;
	desc.fTipScale = 1.0f + (desc.fTipScale - 1.0f) * fPower;
	desc.band.fIntensity *= 0.7f + 0.3f * fPower;
	desc.core.fIntensity *= 0.7f + 0.3f * fPower;

	StartSlashTrail(pTarget, nPartIdx, base, tip, nFrame, desc);
}
//=========================================================
// 大きい斬撃の軌跡を出す
//=========================================================
void EffectFactory::StartSlashTrail(CGameObject* pTarget, int nPartIdx, const D3DXVECTOR3& base, const D3DXVECTOR3& tip, int nFrame, const SlashDesc& desc)
{
	// 刃の先を外へ伸ばして、そこから内側へ帯と芯の幅を取る
	const D3DXVECTOR3 bigTip = base + (tip - base) * desc.fTipScale;
	const D3DXVECTOR3 bandBase = bigTip + (base - bigTip) * desc.fBandWidth;
	const D3DXVECTOR3 coreBase = bigTip + (base - bigTip) * desc.fCoreWidth;

	StartSwordTrail(pTarget, nPartIdx, bandBase, bigTip, nFrame, desc.band);
	StartSwordTrail(pTarget, nPartIdx, coreBase, bigTip, nFrame, desc.core);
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

	// カメラの揺れ
	desc.shake.fPower = 10.0f * fPower;
	desc.shake.nLife = 40;
	desc.shake.fRange = 1000.0f;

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

	// カメラを揺らす
	if (desc.isShake)
	{
		CCameraShakeSystem::Desc shake = desc.shake;
		shake.pos = groundPos;
		CreateCameraShake(shake);
	}
}
//=========================================================
// カメラを揺らす
//=========================================================
bool EffectFactory::CreateCameraShake(float fPower, int nLife)
{
	CCameraShakeSystem::Desc desc;
	desc.fPower = fPower;
	desc.nLife = nLife;

	return CreateCameraShake(desc);
}
//=========================================================
// カメラを揺らす
//=========================================================
bool EffectFactory::CreateCameraShake(const CCameraShakeSystem::Desc& desc)
{
	CCamera* pCamera = CManager::GetInstance()->GetCamera();

	// 自由カメラ中は揺らさない
	if (pCamera == nullptr || pCamera->IsFreeMode()) return false;

	return pCamera->CreateSystem<CCameraShakeSystem>(desc) != nullptr;
}
//=========================================================
// 攻撃が当たった時のエフェクトを出す
//=========================================================
void EffectFactory::CreateHitEffect(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pTarget, float fPower)
{
	HitDesc desc;
	desc.fLineLength *= fPower;
	desc.fLineWidth *= fPower;
	desc.fFlareSize *= fPower;
	desc.nSpark = static_cast<int>(desc.nSpark * fPower);
	desc.nScatter = static_cast<int>(desc.nScatter * fPower);
	desc.fShake *= fPower;

	CreateHitEffect(pos, dir, pTarget, desc);
}
//=========================================================
// 攻撃が当たった時のエフェクトを出す
//=========================================================
void EffectFactory::CreateHitEffect(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pTarget, const HitDesc& desc)
{
	// 刃の動いた向きを画面の上の角度にする
	const float fAngle = CalcScreenAngle(dir);

	// 斬った線と中心の光
	FlashDesc flash;
	flash.col = desc.col;
	flash.nLife = desc.nLife;
	flash.fLineLength = desc.fLineLength;
	flash.fLineWidth = desc.fLineWidth;
	flash.fFlareSize = desc.fFlareSize;
	flash.fAngle = fAngle;
	flash.isVertical = false;
	CreateWarningFlash(pos, flash);

	// 刃の動いた方へ飛ぶ火花
	if (desc.nSpark > 0)
	{
		Particle::Desc spark;
		spark.nMaxParticle = desc.nSpark;
		spark.nBurst = desc.nSpark;
		spark.fRate = 0.0f;
		spark.isDeathOnEnd = true;
		spark.dir = dir;
		spark.fSpread = desc.fSparkSpread;
		spark.fSpeedMin = desc.fSparkSpeed * 0.2f;
		spark.fSpeedMax = desc.fSparkSpeed;
		spark.gravity = D3DXVECTOR3(0.0f, -0.15f, 0.0f);
		spark.fDrag = 0.05f;
		spark.nLifeMin = 12;
		spark.nLifeMax = 28;
		spark.fSizeMin = 3.0f * desc.fSparkSize;
		spark.fSizeMax = 7.0f * desc.fSparkSize;
		spark.startCol = D3DXCOLOR(1.0f, 0.95f, 0.8f, 1.0f);
		spark.endCol = D3DXCOLOR(desc.col.r, desc.col.g, desc.col.b, 0.0f);
		spark.pTexName = "Effect/effect_glow.png";
		CreateParticleEmitter(pos, spark);
	}

	// まわりへ散って、ゆっくり落ちる軽い火花
	if (desc.nScatter > 0)
	{
		Particle::Desc scatter;
		scatter.nMaxParticle = desc.nScatter;
		scatter.nBurst = desc.nScatter;
		scatter.fRate = 0.0f;
		scatter.isDeathOnEnd = true;
		scatter.fSpread = D3DX_PI;
		scatter.fSpeedMin = desc.fScatterSpeed * 0.3f;
		scatter.fSpeedMax = desc.fScatterSpeed;
		scatter.gravity = D3DXVECTOR3(0.0f, -0.06f, 0.0f);
		scatter.fDrag = 0.04f;
		scatter.nLifeMin = 25;
		scatter.nLifeMax = 50;
		scatter.fSizeMin = 2.0f * desc.fSparkSize;
		scatter.fSizeMax = 4.5f * desc.fSparkSize;
		scatter.startCol = D3DXCOLOR(1.0f, 0.85f, 0.5f, 1.0f);
		scatter.endCol = D3DXCOLOR(desc.col.r, desc.col.g * 0.5f, desc.col.b * 0.5f, 0.0f);
		scatter.ease = Tween::EASE_IN_QUAD;
		scatter.pTexName = "Effect/effect_glow.png";
		CreateParticleEmitter(pos, scatter);
	}

	// 相手を一瞬光らせる ( ヒットストップ中も光って見えるように、すぐ一番強くする )
	if (pTarget && desc.nGlowFrame > 0) StartCharacterGlow(pTarget, desc.nGlowFrame, desc.glowCol, 0, desc.nGlowFrame);

	// 小さく揺らす
	if (desc.fShake > 0.0f) CreateCameraShake(desc.fShake, 10);
}
//=========================================================
// 大きい斬撃が当たった時のエフェクトを出す
//=========================================================
void EffectFactory::CreateSlashHitEffect(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pTarget, float fPower)
{
	SlashHitDesc desc;
	desc.hit.fLineLength *= fPower;
	desc.hit.fLineWidth *= fPower;
	desc.hit.fFlareSize *= fPower;
	desc.hit.nSpark = static_cast<int>(desc.hit.nSpark * fPower);
	desc.hit.nScatter = static_cast<int>(desc.hit.nScatter * fPower);
	desc.shake.fPower *= fPower;

	// 重い攻撃は、線を十字にして、長めに揺らす
	desc.isHeavy = fPower >= HeavyPower;
	if (desc.isHeavy)
	{
		desc.fCrossAngle = HeavyCrossAngle;
		desc.shake.nLife = HeavyShakeLife;
	}

	CreateSlashHitEffect(pos, dir, pTarget, desc);
}
//=========================================================
// 大きい斬撃が当たった時のエフェクトを出す
//=========================================================
void EffectFactory::CreateSlashHitEffect(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pTarget, const SlashHitDesc& desc)
{
	// 斬った線・火花・相手の光
	CreateHitEffect(pos, dir, pTarget, desc.hit);

	// 白くて細い線を重ねて、鋭く見せる ( 色の線より早く消す )
	FlashDesc white;
	white.col = D3DXCOLOR(1.0f, 0.95f, 0.85f, 1.0f);
	white.nLife = (std::max)(desc.hit.nLife * 2 / 3, 1);
	white.fLineWidth = desc.hit.fLineWidth * desc.fWhiteWidth;
	white.fFlareSize = 1.0f;	// 中心の光は見せない
	white.fAngle = CalcScreenAngle(dir);
	white.isVertical = false;
	if (desc.fWhiteLength > 0.0f)
	{
		white.fLineLength = desc.hit.fLineLength * desc.fWhiteLength;
		CreateWarningFlash(pos, white);
	}

	// 2本目の線
	if (desc.fCrossAngle != 0.0f)
	{
		white.fLineLength = desc.hit.fLineLength;
		white.fAngle += desc.fCrossAngle;
		CreateWarningFlash(pos, white);
	}

	CreateCameraShake(desc.shake);

	if (!desc.isHeavy) return;

	// 画面を流して、スピードラインを出す
	CreateScreenBlur(pos, desc.blur);
	CreateScreenEffect(pos, desc.screen);

	// 当たった所の真下から、地面を揺らして衝撃波を広げる
	D3DXVECTOR3 groundPos = pos;
	CMeshFieldComponent* pField = CMeshFieldComponent::FindField(pos);
	if (pField && pField->GetBaseHeightAt(pos, groundPos.y))
	{
		CreateGroundWave(groundPos, desc.wave);
		CreateShockwave(groundPos, desc.shockwave);
	}
}
//=========================================================
// 画面の色を変えて、スピードラインを出す
//=========================================================
CGameObject* EffectFactory::CreateScreenEffect(const D3DXVECTOR3& pos, const CScreenEffectComponent::Desc& desc)
{
	CGameObject* pObject = CObjectManager::GetInstance()->CreateObject(CGameObject::PRIORITY_EFFECT);
	if (pObject == nullptr) return nullptr;

	if (pObject->AddComponent<CTransformComponent>(pos) == nullptr || pObject->AddComponent<CScreenEffectComponent>(desc) == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	return pObject;
}
//=========================================================
// 体から光の粒を出す
//=========================================================
CGameObject* EffectFactory::CreateBodySpark(CGameObject* pTarget, int nFrame, const D3DXCOLOR& col)
{
	if (pTarget == nullptr || nFrame <= 0) return nullptr;

	Particle::Desc spark;
	spark.nMaxParticle = 500;
	spark.nBurst = 60;		// 弾いた瞬間にまとめて出す
	spark.fRate = 6.0f;		// その後も出し続ける
	spark.nDuration = nFrame;
	spark.isDeathOnEnd = true;

	// 体を包む箱の中から、いろいろな方へ出てゆっくり昇る
	spark.shape = Particle::SHAPE_BOX;
	spark.shapeSize = D3DXVECTOR3(14.0f, 36.0f, 14.0f);
	spark.fSpread = D3DX_PI;
	spark.fSpeedMin = 0.4f;
	spark.fSpeedMax = 2.2f;
	spark.gravity = D3DXVECTOR3(0.0f, 0.03f, 0.0f);
	spark.fDrag = 0.05f;
	spark.nLifeMin = 25;
	spark.nLifeMax = 55;

	// 始めは白っぽく光って、決めた色になりながら小さくなって消える
	spark.fSizeMin = 3.0f;
	spark.fSizeMax = 7.0f;
	spark.startCol = D3DXCOLOR(1.0f, 0.95f, 0.7f, 1.0f);
	spark.endCol = D3DXCOLOR(col.r, col.g, col.b, 0.0f);
	spark.pTexName = "Effect/effect_glow.png";

	// 相手の子にして、体の真ん中に付ける
	CTransformComponent* pParent = nullptr;
	CTransformComponent* pTransform = nullptr;
	CGameObject* pSpark = CreateParticleEmitter(D3DXVECTOR3(0.0f, 40.0f, 0.0f), spark);
	if (pSpark && pTarget->TryGetComponent(pParent) && pSpark->TryGetComponent(pTransform)) pTransform->SetParent(pParent);

	return pSpark;
}
//=========================================================
// 滑る足元に土ぼこりを出す
//=========================================================
CGameObject* EffectFactory::CreateSlideDust(CGameObject* pTarget, int nFrame)
{
	if (pTarget == nullptr || nFrame <= 0) return nullptr;

	Particle::Desc dust;
	dust.nMaxParticle = 400;
	dust.fRate = 5.0f;
	dust.nDuration = nFrame;
	dust.isDeathOnEnd = true;
	dust.shape = Particle::SHAPE_BOX;
	dust.shapeSize = D3DXVECTOR3(16.0f, 1.0f, 16.0f);
	dust.fSpread = 1.0f;
	dust.fSpeedMin = 0.3f;
	dust.fSpeedMax = 1.2f;
	dust.fDrag = 0.05f;
	dust.nLifeMin = 35;
	dust.nLifeMax = 65;
	dust.fSizeMin = 8.0f;
	dust.fSizeMax = 16.0f;
	dust.fEndScale = 2.2f;
	dust.startCol = D3DXCOLOR(0.5f, 0.45f, 0.4f, 0.35f);
	dust.endCol = D3DXCOLOR(0.5f, 0.45f, 0.4f, 0.0f);
	dust.pTexName = "Effect/effect_glow.png";

	// 相手の子にして足元に付ける ( 出た粒はその場に残る )
	CTransformComponent* pParent = nullptr;
	CTransformComponent* pTransform = nullptr;
	CGameObject* pDust = CreateParticleEmitter(D3DXVECTOR3(0.0f, 3.0f, 0.0f), dust);
	if (pDust && pTarget->TryGetComponent(pParent) && pDust->TryGetComponent(pTransform)) pTransform->SetParent(pParent);

	return pDust;
}
//=========================================================
// 風をまとわせる
//=========================================================
CWindComponent* EffectFactory::CreateWind(CGameObject* pTarget, const D3DXCOLOR& col)
{
	WindDesc desc;
	desc.wind.col = col;

	return CreateWind(pTarget, desc);
}
//=========================================================
// 風をまとわせる ( 細かく設定する )
//=========================================================
CWindComponent* EffectFactory::CreateWind(CGameObject* pTarget, const WindDesc& desc)
{
	CTransformComponent* pTargetTransform = nullptr;
	if (pTarget == nullptr || !pTarget->TryGetComponent(pTargetTransform)) return nullptr;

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

	CWindComponent* pWind = pObject->AddComponent<CWindComponent>(desc.wind, mesh);
	if (pWind == nullptr)
	{
		pObject->SetDeath();
		return nullptr;
	}

	pWind->SetTarget(pTargetTransform);

	return pWind;
}
//=========================================================
// パリィで弾いた時のエフェクトを出す
//=========================================================
void EffectFactory::CreateParryEffect(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pPlayer, CGameObject* pEnemy,
	const ParryDesc& desc)
{
	// 弾いた所の光と火花
	CreateHitEffect(pos, dir, pEnemy, desc.hit);

	// カメラの振動 ( 時間を遅くしている間も普通の速さで揺れる )
	if (desc.isShake) CreateCameraShake(desc.shake);

	// 弾いた所の真下から、地面を揺らして衝撃波を広げる
	D3DXVECTOR3 groundPos = pos;
	CMeshFieldComponent* pField = CMeshFieldComponent::FindField(pos);
	if (pField && pField->GetBaseHeightAt(pos, groundPos.y))
	{
		if (desc.isWave) CreateGroundWave(groundPos, desc.wave);
		if (desc.isShockwave) CreateShockwave(groundPos, desc.shockwave);
	}

	// 弾いた所を中心に、一瞬だけ画面を流す
	if (desc.blur.nLife > 0) CreateScreenBlur(pos, desc.blur);

	// 画面の色とスピードライン
	if (desc.isScreen) CreateScreenEffect(pos, desc.screen);

	// 時間を遅くする
	if (desc.nSlowFrame > 0) CManager::GetInstance()->StartSlow(desc.nSlowFrame, desc.fSlowRate);

	if (pPlayer == nullptr) return;

	// 体を光らせる ( 始めが一番強く、だんだん消える )
	if (desc.nGlowFrame > 0) StartCharacterGlow(pPlayer, desc.nGlowFrame, desc.glowCol, 1, desc.nGlowFrame / 2);

	// 残像 ( 後ろへ滑る間に写すので、滑った跡に並ぶ )
	if (desc.nImageFrame > 0) StartAfterImage(pPlayer, desc.nImageFrame, desc.imageCol, desc.nImageInterval, desc.nImageLife);

	// 体から出る光の粒
	CreateBodySpark(pPlayer, desc.nBodyFrame, desc.bodyCol);

	// 滑る足元の土ぼこり ( 弾いた方と、弾かれた方 )
	CreateSlideDust(pPlayer, desc.nDustFrame);
	CreateSlideDust(pEnemy, desc.nDustFrame);
}
//=========================================================
// ジャスト回避のエフェクト
//=========================================================
void EffectFactory::CreateJustDodgeEffect(CGameObject* pPlayer, CGameObject* pEnemy, const JustDodgeDesc& desc)
{
	CTransformComponent* pTransform = nullptr;
	if (pPlayer == nullptr || !pPlayer->TryGetComponent(pTransform)) return;

	const D3DXVECTOR3 pos = pTransform->GetWorldPos() + desc.flashOffset;

	// 画面の幅いっぱいに走る、青白い横の光
	FlashDesc flash;
	flash.col = desc.flashCol;
	flash.coreCol = D3DXCOLOR(0.85f, 0.92f, 1.0f, 1.0f);
	flash.nLife = desc.nFlashLife;
	flash.fLineWidth = desc.fFlashWidth;
	flash.fFlareSize = desc.fFlareSize;
	flash.isVertical = false;
	CreateWarningFlash(pos, flash);

	// 画面を灰色っぽく暗くして、だんだん戻す
	CreateScreenEffect(pos, desc.screen);

	// 体から出た光の粒が、避けた跡に残る
	if (desc.nBodyFrame > 0) CreateBodySpark(pPlayer, desc.nBodyFrame, desc.bodyCol);

	// 世界の速さが戻った後も、敵だけ少し遅くする
	if (pEnemy && desc.nEnemySlow > 0) pEnemy->SetSlow(desc.nEnemySlow, desc.fEnemyRate);
}
//=========================================================
// エフェクトで使うテクスチャを読み込みリストに書く
//=========================================================
void EffectFactory::SetupLoad(CLoadList& list)
{
	list.AddTexture(StreakTex);
	list.AddTexture(FlareTex);
	list.AddTexture("Effect/effect_glow.png");

	// 軌跡・衝撃波・風は、設定の最初の値に入っている物を使う
	list.AddTexture(TrailDesc().pTexName);
	list.AddTexture(ShockwaveDesc().pTexName);
	list.AddTexture(WindDesc().pTexName);
}
