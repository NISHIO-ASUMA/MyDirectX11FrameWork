//=========================================================
//
// タイトルシーン処理 [ title.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/title.h"

//*********************************************************
// ファクトリーインクルードファイル
//*********************************************************
#include "Factory/object_2d_factory.h"
#include "Factory/object_3d_factory.h"
#include "Factory/object_x_factory.h"
#include "Factory/charactor_factory.h"
#include "Factory/effect_factory.h"
#include "Factory/mesh_factory.h"
#include "component/mesh_cylinder_component.h"
#include "component/mesh_field_component.h"
#include "component/wave_ride_component.h"
#include "component/dodge_component.h"
#include "component/weapon_hit_component.h"
#include "component/ground_follow_component.h"

//*********************************************************
// コンポーネントのインクルードファイル
//*********************************************************
#include "component/rigidbody_component.h"
#include "core/debugproc.h"
#include "core/manager.h"
#include "core/camera.h"
#include "scene/fade.h"
#include "scene/game.h"
#include "scene/load_list.h"
#include "camera/camera_follow_system.h"
#include "physics/physics_world.h"
#include "object/object_manager.h"
#include "component/transform_component.h"
#include "component/collision_test_component.h"
#include "component/motion_component.h"
#include "component/character_component.h"
#include "component/player_component.h"
#include "core/input.h"
#include "core/instancing_renderer.h"
#include "component/model_x_component.h"
#include "manager/model_manager.h"
#include "component/collision_mouse_2d_component.h"
#include "component/ui_anim_component.h"
#include "component/model_anim_component.h"
#include "component/billboard_component.h"
#include "component/sprite_anim_component.h"
#include "component/particle_emitter_component.h"
#include "component/gpu_particle_emitter_component.h"
#include "core/blur_renderer.h"
#include "component/character_glow_component.h"
#include "component/afterimage_component.h"

//*********************************************************
// このファイル内だけで使う変数
//*********************************************************
namespace
{
	int nClickCount = 0;	// マウスの当たり判定の確認用
};

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace TITLEINFO
{
	constexpr const char* SnowModel = "MapObject/Snow.x";	// 雪ブロックのモデル
	constexpr const char* GlowTex = "Effect/effect_glow.png";			// 光の丸のテクスチャ
	constexpr const char* SpriteTex = "Effect/effect_sprite_test.png";	// 連番画像の確認用テクスチャ
	constexpr const char* FieldTex = "Field/field_grid.png";			// 地面のテクスチャ
	constexpr const char* PillarTex = "Effect/effect_pillar.png";		// 光の柱のテクスチャ
	constexpr int DodgeMotion = 9;											// 回避のモーション番号 ( motionSamurai.txt )
	constexpr int KatanaPart = 15;											// 刀のパーツ番号 ( motionSamurai.txt )
	const D3DXVECTOR3 KatanaBase = D3DXVECTOR3(0.0f, 5.0f, 0.0f);			// 刃の根元 ( 刀のモデルから見た位置 )
	const D3DXVECTOR3 KatanaTip = D3DXVECTOR3(0.0f, 34.0f, 1.0f);			// 刃の先
	constexpr int SnowRow = 10;								// 1段の縦横の数
	constexpr int SnowLayer = 5;							// 段の数
	constexpr float SnowStartHeight = 300.0f;				// 一番下の段の高さ
	const D3DXVECTOR3 SnowCenter = D3DXVECTOR3(0.0f, 0.0f, 400.0f);	// 落とす場所の中心
}

//=========================================================
// コンストラクタ
//=========================================================
CTitle::CTitle() : CScene(CScene::MODE_TITLE),
m_pCharactor(nullptr),
m_pFountain(nullptr),
m_pSmoke(nullptr),
m_pGPUSnow(nullptr),
m_pField(nullptr),
m_pFollowBox(nullptr),
m_fFollowAngle(0.0f),
m_pEnemy(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CTitle::~CTitle()
{

}
//=========================================================
// 読み込みリストに書く
//=========================================================
void CTitle::SetupLoad(CLoadList& list)
{
	// モーション ( パーツのモデルとテクスチャも一緒に読まれる )
	list.AddMotion("data/MOTION/motionSamurai.txt");

	// モデル
	list.AddModel(TITLEINFO::SnowModel);

	// テクスチャ
	list.AddTexture(TITLEINFO::FieldTex);
	list.AddTexture(TITLEINFO::PillarTex);
	list.AddTexture(TITLEINFO::GlowTex);
	list.AddTexture(TITLEINFO::SpriteTex);
	list.AddTexture("yoshida.jpg");

	// エフェクトで使うテクスチャ ( 初めて出した時に止まらないように )
	EffectFactory::SetupLoad(list);
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CTitle::Init(void)
{
	// 3Dポリゴンの床の生成
	//Object3DFactory::CreatePhysicsPolygon(VECTOR3_NULL, VECTOR3_NULL, D3DXVECTOR2(3000.0f, 3000.0f), COLOR_BLACK, nullptr);

	// メッシュの確認
	CreateMeshSample();

	// プレイヤー生成
	m_pCharactor = CharactorFactory::PhysicsCharactor(D3DXVECTOR3(0.0f, 100.0f, 0.0f), VECTOR3_NULL, "data/MOTION/motionSamurai.txt");

	// 回避のモーションはキャラクターごとに決める
	CDodgeComponent* pDodge = nullptr;
	if (m_pCharactor && m_pCharactor->TryGetComponent(pDodge)) pDodge->SetMotion(TITLEINFO::DodgeMotion);

	// 刀の当たり判定 ( 当たったらヒットエフェクトを出す )
	if (m_pCharactor)
	{
		CWeaponHitComponent::Desc weapon;
		weapon.nPartIdx = TITLEINFO::KatanaPart;
		weapon.base = TITLEINFO::KatanaBase;
		weapon.tip = TITLEINFO::KatanaTip;
		if (CWeaponHitComponent* pWeaponHit = m_pCharactor->AddComponent<CWeaponHitComponent>(weapon))
		{
			pWeaponHit->SetOnHit([](const CWeaponHitComponent::HIT& hit)
			{
				EffectFactory::CreateHitEffect(hit.pos, hit.dir, hit.pObject);
			});
		}
	}

	// キャラクターを後ろから追いかけるカメラ
	CTransformComponent* pCharaTransform = nullptr;
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera && m_pCharactor && m_pCharactor->TryGetComponent(pCharaTransform))
	{
		pCamera->CreateSystem<CCameraFollowSystem>(pCharaTransform);
	}

	// ロックオン確認用の敵
	m_pEnemy = CharactorFactory::SimpleCharactor(D3DXVECTOR3(0.0f, 0.0f, -350.0f), D3DXVECTOR3(0.0f, D3DX_PI, 0.0f), "data/MOTION/motionSamurai.txt");
	if (m_pEnemy)
	{
		// すり抜けないように動かない当たり判定を付ける ( 半径20・高さ80 )
		CRigidBodyComponent::Desc body;
		body.shape = ColliderShape::Capsule(20.0f, 20.0f, D3DXVECTOR3(0.0f, 40.0f, 0.0f));
		body.motion = CRigidBodyComponent::MOTION_STATIC;
		body.group = PhysicsGroup::GROUP_ENEMY;
		body.mask = PhysicsGroup::MASK_ENEMY;
		m_pEnemy->AddComponent<CRigidBodyComponent>(body);
	}

	// ビルボードの確認
	CreateBillboardSample();

	// パーティクルの確認
	CreateParticleSample();

	// GPUパーティクルの確認
	//CreateGPUParticleSample();

	//CreateAnimSample();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CTitle::Uninit(void)
{
	// キャラクターが消えるので追いかけるカメラを外す
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera)
	{
		pCamera->EndLockOn();
		pCamera->RemoveSystem<CCameraFollowSystem>();
	}
}
//=========================================================
// 更新処理
//=========================================================
void CTitle::Update(void)
{
	CDebugproc::GetInstance()->Print("scene : [ TITLE ]\n");

	// インスタンシングの確認 ( 前のフレームの結果 )
	CInstancingRenderer* pInstancing = CInstancingRenderer::GetInstance();
	CDebugproc::GetInstance()->Print("[INSTANCING] 描いた数:%d 描画命令:%d\n", pInstancing->GetNumInstance(), pInstancing->GetNumDrawCall());

	// マウスの当たり判定の確認
	CDebugproc::GetInstance()->Print("[MOUSE] ボタンを押した回数:%d\n", nClickCount);

	// エフェクトの確認
	UpdateEffectSample();

	// パーティクルの確認
	UpdateParticleSample();

	// GPUパーティクルの確認
	UpdateGPUParticleSample();

	// 攻撃の予兆の閃光の確認
	UpdateFlashSample();

	// 画面のブラーの確認
	//UpdateBlurSample();

	// キャラクターが光る確認
	//UpdateGlowSample();

	// 残像の確認
	//UpdateAfterImageSample();

	// 地面の起伏の確認
	UpdateFieldSample();

	// 地面の波の確認
	UpdateWaveSample();

	// 地面に沿わせる確認
	UpdateGroundFollowSample();

	// 剣の軌跡の確認
	UpdateTrailSample();

	// 回避の確認
	CDodgeComponent* pDodge = nullptr;
	if (m_pCharactor && m_pCharactor->TryGetComponent(pDodge))
	{
		CDebugproc::GetInstance()->Print("[DODGE] 左CTRL:回避 回避中:%d 無敵:%d\n", pDodge->IsDodge(), pDodge->IsInvincible());
	}

	// 画面切り替えの確認 ( F8 : ゲームへ進む )
	CDebugproc::GetInstance()->Print("[FADE] F8:ゲームへ\n");
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard && pKeyboard->GetTrigger(DIK_F8))
	{
		CManager::GetInstance()->GetFade()->SetFade(std::make_unique<CGame>());
	}

	// たたきつけの確認
	UpdateSlamSample();

	// カメラの確認
	UpdateCameraSample();

	// プレイヤーの確認 
	CCharacterComponent* pCharacter = nullptr;
	if (m_pCharactor == nullptr || !m_pCharactor->TryGetComponent(pCharacter)) return;

	CMotionComponent* pMotion = nullptr;
	m_pCharactor->TryGetComponent(pMotion);

	CDebugproc::GetInstance()->Print("[PLAYER] 地面:%d 移動:%d 角度:%.2f モーション:%d\n",
		pCharacter->IsGround(), pCharacter->IsMove(), pCharacter->GetAngle(), pMotion ? pMotion->GetMotionType() : -1);
}
//=========================================================
// アニメーションの確認用オブジェクトを作る
//=========================================================
void CTitle::CreateAnimSample(void)
{
	// マウスのボタン : 右から滑り込む。乗ると色と大きさが変わり、クリックで揺れる
	nClickCount = 0;
	CGameObject* pButton = Object2DFactory::CreatePolygon(D3DXVECTOR3(1100.0f, 620.0f, 0.0f), D3DXVECTOR2(240.0f, 80.0f), COLOR_WHITE, "yoshida.jpg");
	if (pButton)
	{
		// 画面の外で少し待ってから滑り込む
		if (CUIPositionAnimComponent* pMove = pButton->AddComponent<CUIPositionAnimComponent>())
		{
			Tween::Setting setting;
			setting.nFrame = 40;
			setting.nDelay = 20;
			setting.ease = Tween::EASE_OUT_BACK;
			pMove->PlayFromTo(D3DXVECTOR2(1500.0f, 620.0f), D3DXVECTOR2(1100.0f, 620.0f), setting);
		}

		CUIRotationAnimComponent* pShake = pButton->AddComponent<CUIRotationAnimComponent>();

		if (CCollisionMouse2DComponent* pMouseHit = pButton->AddComponent<CCollisionMouse2DComponent>())
		{
			pMouseHit->SetHoverColor(COLOR_RED, 10);
			pMouseHit->SetHoverScale(D3DXVECTOR2(1.15f, 1.15f), 10);

			// クリックで傾けて、ばねのように戻す
			pMouseHit->SetOnClick([pShake]()
				{
					nClickCount++;
					if (pShake) pShake->PlayFromTo(0.25f, 0.0f, 40, Tween::EASE_OUT_ELASTIC);
				});
		}
	}

	// 点滅する文字の帯 : 透明度を行ったり来たり
	CGameObject* pBlink = Object2DFactory::CreatePolygon(D3DXVECTOR3(640.0f, 80.0f, 0.0f), D3DXVECTOR2(420.0f, 60.0f), D3DXCOLOR(1.0f, 1.0f, 0.0f, 1.0f));
	if (pBlink)
	{
		if (CUIAlphaAnimComponent* pAlpha = pBlink->AddComponent<CUIAlphaAnimComponent>())
		{
			Tween::Setting setting;
			setting.nFrame = 45;
			setting.ease = Tween::EASE_INOUT_SINE;
			setting.loop = Tween::LOOP_PINGPONG;
			pAlpha->PlayTo(0.2f, setting);
		}
	}

	// ふわふわ浮きながら回るモデル
	CGameObject* pFloat = ObjectXFactory::CreateNormalModel(D3DXVECTOR3(-200.0f, 60.0f, 200.0f), VECTOR3_NULL, INITSCALE, "MapObject/Door.x");
	if (pFloat)
	{
		if (CModelPositionAnimComponent* pMove = pFloat->AddComponent<CModelPositionAnimComponent>())
		{
			Tween::Setting setting;
			setting.nFrame = 60;
			setting.ease = Tween::EASE_INOUT_SINE;
			setting.loop = Tween::LOOP_PINGPONG;
			pMove->PlayBy(D3DXVECTOR3(0.0f, 30.0f, 0.0f), setting);
		}

		if (CModelRotationAnimComponent* pSpin = pFloat->AddComponent<CModelRotationAnimComponent>())
		{
			// 1周を最初からくり返すので途切れずに回り続ける
			Tween::Setting setting;
			setting.nFrame = 180;
			setting.loop = Tween::LOOP_RESTART;
			pSpin->PlayBy(D3DXVECTOR3(0.0f, D3DX_PI * 2.0f, 0.0f), setting);
		}
	}

	// どくどく脈打つモデル
	CGameObject* pPulse = ObjectXFactory::CreateNormalModel(D3DXVECTOR3(200.0f, 40.0f, 200.0f), VECTOR3_NULL, D3DXVECTOR3(4.0f, 4.0f, 4.0f), "MapObject/Snow.x");
	if (pPulse)
	{
		if (CModelScaleAnimComponent* pScale = pPulse->AddComponent<CModelScaleAnimComponent>())
		{
			Tween::Setting setting;
			setting.nFrame = 30;
			setting.ease = Tween::EASE_OUT_QUAD;
			setting.loop = Tween::LOOP_PINGPONG;
			pScale->PlayTo(D3DXVECTOR3(6.0f, 6.0f, 6.0f), setting);
		}

		if (CModelColorAnimComponent* pColor = pPulse->AddComponent<CModelColorAnimComponent>())
		{
			Tween::Setting setting;
			setting.nFrame = 90;
			setting.ease = Tween::EASE_INOUT_SINE;
			setting.loop = Tween::LOOP_PINGPONG;
			pColor->PlayTo(D3DXCOLOR(1.0f, 0.3f, 0.3f, 1.0f), setting);
		}
	}
}
//=========================================================
// メッシュの確認用オブジェクトを作る
//=========================================================
void CTitle::CreateMeshSample(void)
{
	// 平らな地面 ( 160 x 160 マス・1マス12.5 = 2000 x 2000 )
	MeshFactory::FieldDesc field;
	field.field.nDivX = 160;
	field.field.nDivZ = 160;
	field.field.blockSize = D3DXVECTOR2(12.5f, 12.5f);
	field.mesh.texName = TITLEINFO::FieldTex;
	field.mesh.texRepeat = D3DXVECTOR2(40.0f, 40.0f);

	// 起伏
	field.noise.fAmplitude = 0.0f;
	field.noise.fScale = 0.01f;
	field.noise.nSeed = 1;
	//field.hills.push_back({ D3DXVECTOR2(120.0f, -120.0f), 120.0f, 60.0f });		// 丘
	//field.hills.push_back({ D3DXVECTOR2(-120.0f, -100.0f), 80.0f, -30.0f });	// くぼみ
	m_pField = MeshFactory::CreateField(VECTOR3_NULL, field);

	// 地面の高さを取る ( 無ければ 0 )
	CMeshFieldComponent* pField = nullptr;
	if (m_pField) m_pField->TryGetComponent(pField);
	auto GetGroundY = [pField](float fX, float fZ)
		{
			float fHeight = 0.0f;
			if (pField) pField->GetHeightAt(D3DXVECTOR3(fX, 0.0f, fZ), fHeight);
			return fHeight;
		};

	// 背景の壁
	MeshFactory::CylinderDesc wall;
	wall.cylinder.fRadius = 1450.0f;
	wall.cylinder.fHeight = 250.0f;
	wall.cylinder.nDivRound = 64;
	wall.mesh.texName = TITLEINFO::FieldTex;
	wall.mesh.texRepeat = D3DXVECTOR2(132.0f, 4.0f);
	wall.mesh.face = Mesh::FACE_INSIDE;
	wall.mesh.col = D3DXCOLOR(0.6f, 0.7f, 1.0f, 1.0f);
	MeshFactory::CreateCylinder(D3DXVECTOR3(0.0f, -50.0f, 0.0f), wall);

	// 地面の輪
	MeshFactory::CreateRing(D3DXVECTOR3(150.0f, GetGroundY(150.0f, 150.0f) + 1.0f, 150.0f), 30.0f, 60.0f, D3DXCOLOR(0.3f, 0.9f, 1.0f, 0.8f), 32);

	// 光の柱 ( 光るシェーダーで模様を上へ流し、上下の端をぼかす )
	MeshFactory::CylinderDesc pillar;
	pillar.cylinder.fRadius = 30.0f;
	pillar.cylinder.fHeight = 150.0f;
	pillar.cylinder.nDivRound = 32;
	pillar.mesh.texName = TITLEINFO::PillarTex;
	pillar.mesh.texRepeat = D3DXVECTOR2(2.0f, 1.0f);
	pillar.mesh.face = Mesh::FACE_BOTH;
	pillar.mesh.blend = CRenderer::BLEND_ADD;
	pillar.mesh.depth = CRenderer::DEPTH_NOWRITE;
	pillar.mesh.col = D3DXCOLOR(0.4f, 0.8f, 1.0f, 0.9f);
	pillar.mesh.isGlow = true;
	pillar.mesh.uvScroll = D3DXVECTOR2(0.002f, 0.012f);
	pillar.mesh.edgeFade = D3DXVECTOR4(0.0f, 0.0f, 0.5f, 0.15f);
	pillar.mesh.fIntensity = 1.5f;
	pillar.priority = CGameObject::PRIORITY_EFFECT;
	MeshFactory::CreateCylinder(D3DXVECTOR3(-150.0f, GetGroundY(-150.0f, 150.0f), 150.0f), pillar);
}
//=========================================================
// 地面の起伏の確認 ( L : 足元に丘を盛る / ; : 起伏を消す )
//=========================================================
void CTitle::UpdateFieldSample(void)
{
	CMeshFieldComponent* pField = nullptr;
	if (m_pField == nullptr || !m_pField->TryGetComponent(pField)) return;

	// キャラクターの足元
	CTransformComponent* pTransform = nullptr;
	if (m_pCharactor == nullptr || !m_pCharactor->TryGetComponent(pTransform)) return;
	const D3DXVECTOR3 pos = pTransform->GetWorldPos();

	// 足元の地面の高さと向き
	float fHeight = 0.0f;
	D3DXVECTOR3 nor(0.0f, 1.0f, 0.0f);
	const bool isOnField = pField->GetHeightAt(pos, fHeight);
	pField->GetNormalAt(pos, nor);
	CDebugproc::GetInstance()->Print("[FIELD] 地面の上:%d 足元の高さ:%.1f 足の高さ:%.1f 向き:(%.2f, %.2f, %.2f) L:丘を盛る ;:平らに\n",
		isOnField, fHeight, pos.y, nor.x, nor.y, nor.z);

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// 足元に丘を盛る ( 地面は原点にあるので位置はそのまま使う )
	if (pKeyboard->GetTrigger(DIK_L))
	{
		pField->AddHill({ D3DXVECTOR2(pos.x, pos.z), 80.0f, 20.0f });
		pField->RebuildCollider();
	}

	// 起伏を消す
	if (pKeyboard->GetTrigger(DIK_SEMICOLON))
	{
		pField->ClearHeight();
		pField->RebuildCollider();
	}
}
//=========================================================
// 地面の波の確認 ( O : ボスのたたきつけ / P : 足元に小さい波 )
//=========================================================
void CTitle::UpdateWaveSample(void)
{
	CMeshFieldComponent* pField = nullptr;
	if (m_pField == nullptr || !m_pField->TryGetComponent(pField)) return;

	// キャラクターの足元と波に乗っているか
	CTransformComponent* pTransform = nullptr;
	CWaveRideComponent* pRide = nullptr;
	if (m_pCharactor == nullptr || !m_pCharactor->TryGetComponent(pTransform)) return;
	m_pCharactor->TryGetComponent(pRide);
	const D3DXVECTOR3 pos = pTransform->GetWorldPos();

	CDebugproc::GetInstance()->Print("[WAVE] 波の数:%d 足元の波:%.1f 乗っている:%d O:たたきつけ P:足元に波\n",
		pField->GetNumWave(), pRide ? pRide->GetWave() : 0.0f, pRide ? pRide->IsRide() : 0);

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// ボスのたたきつけ ( 奥から大きくゆっくり )
	if (pKeyboard->GetTrigger(DIK_O))
	{
		Mesh::WaveParam wave;
		wave.fHeight = 3.0f;
		wave.fSpeed = 6.0f;
		wave.fWaveLength = 60.0f;
		wave.nNumWave = 4;
		wave.nLife = 60;
		EffectFactory::CreateGroundWave(D3DXVECTOR3(0.0f, 0.0f, -150.0f), wave);
	}

	// 足元に小さい波
	if (pKeyboard->GetTrigger(DIK_P))
	{
		EffectFactory::CreateGroundWave(pos, 5.0f, 60);
	}
}
//=========================================================
// カメラの確認 ( F6 : 自由カメラの切り替え / F7 : 揺れ / Q : ロックオン )
//=========================================================
void CTitle::UpdateCameraSample(void)
{
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr) return;

	CDebugproc::GetInstance()->Print("[CAMERA] 自由カメラ:%d ロックオン:%d システム:%d F6:切り替え F7:揺れ Q:ロックオン\n",
		pCamera->IsFreeMode(), pCamera->IsLockOn(), pCamera->GetNumSystem());

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard && pKeyboard->GetTrigger(DIK_F6))
	{
		pCamera->SetFreeMode(!pCamera->IsFreeMode());
	}

	// 揺れだけ
	if (pKeyboard && pKeyboard->GetTrigger(DIK_F7))
	{
		EffectFactory::CreateCameraShake(6.0f, 30);
	}

	// ロックオンの切り替え
	if (pKeyboard && pKeyboard->GetTrigger(DIK_Q))
	{
		CTransformComponent* pPlayer = nullptr;
		CTransformComponent* pEnemy = nullptr;
		if (pCamera->IsLockOn())
		{
			pCamera->EndLockOn();
		}
		else if (m_pCharactor && m_pEnemy && m_pCharactor->TryGetComponent(pPlayer) && m_pEnemy->TryGetComponent(pEnemy))
		{
			pCamera->StartLockOn(pPlayer, pEnemy);
		}
	}
}
//=========================================================
// たたきつけの確認 ( T : 奥でボスのたたきつけ / R : キャラクターの前で弱いたたきつけ )
//=========================================================
void CTitle::UpdateSlamSample(void)
{
	CDebugproc::GetInstance()->Print("[SLAM] T:奥で強く R:前で弱く\n");

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// 奥でボスのたたきつけ
	if (pKeyboard->GetTrigger(DIK_T))
	{
		EffectFactory::CreateGroundSlam(D3DXVECTOR3(0.0f, 0.0f, -150.0f), 1.0f);
	}

	// キャラクターの前で弱いたたきつけ
	CTransformComponent* pTransform = nullptr;
	if (pKeyboard->GetTrigger(DIK_R) && m_pCharactor && m_pCharactor->TryGetComponent(pTransform))
	{
		// モデルの正面は -Z
		const D3DXVECTOR3 front = -pTransform->GetForward();
		EffectFactory::CreateGroundSlam(pTransform->GetWorldPos() + front * 60.0f, 0.5f);
	}
}
//=========================================================
// 剣の軌跡の確認 ( I : 攻撃 [2] / M : コンボ [7] )
//=========================================================
void CTitle::UpdateTrailSample(void)
{
	CDebugproc::GetInstance()->Print("[TRAIL] I:攻撃 M:コンボ\n");

	CPlayerComponent* pPlayer = nullptr;
	CMotionComponent* pMotion = nullptr;
	if (m_pCharactor == nullptr || !m_pCharactor->TryGetComponent(pPlayer) || !m_pCharactor->TryGetComponent(pMotion)) return;

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr || pPlayer->IsAction()) return;

	// 押したモーションを最後まで再生して、その間だけ軌跡を出す
	int nMotion = -1;
	if (pKeyboard->GetTrigger(DIK_I)) nMotion = 2;
	if (pKeyboard->GetTrigger(DIK_M)) nMotion = 7;
	if (nMotion < 0) return;

	pPlayer->PlayAction(nMotion);
	EffectFactory::StartSwordTrail(m_pCharactor, TITLEINFO::KatanaPart, TITLEINFO::KatanaBase, TITLEINFO::KatanaTip, pMotion->GetTotalFrame());

	// 当たり判定 ( コンボは同じ相手に何度も当たる )
	CWeaponHitComponent* pWeaponHit = nullptr;
	if (m_pCharactor->TryGetComponent(pWeaponHit)) pWeaponHit->Start(pMotion->GetTotalFrame(), nMotion == 7 ? 12 : 0);
}
//=========================================================
// 地面に沿わせる確認 ( 箱が丘の周りを回る / U : 地形に沿う衝撃波 / Y : 平らな衝撃波 )
//=========================================================
void CTitle::UpdateGroundFollowSample(void)
{
	// 丘の周りを回る箱 ( 横だけ動かすと高さと傾きは地面に合う )
	CTransformComponent* pBox = nullptr;
	if (m_pFollowBox && m_pFollowBox->TryGetComponent(pBox))
	{
		m_fFollowAngle += 0.01f;
		const D3DXVECTOR3 now = pBox->GetPos();
		pBox->SetPosition(D3DXVECTOR3(120.0f + sinf(m_fFollowAngle) * 130.0f, now.y, -120.0f + cosf(m_fFollowAngle) * 130.0f), false);
	}

	// キャラクターの足元
	CTransformComponent* pTransform = nullptr;
	if (m_pCharactor == nullptr || !m_pCharactor->TryGetComponent(pTransform)) return;
	const D3DXVECTOR3 pos = pTransform->GetWorldPos();

	CDebugproc::GetInstance()->Print("[FOLLOW] U:地形に沿う衝撃波 Y:平らな衝撃波\n");

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// 地形に沿う衝撃波
	if (pKeyboard->GetTrigger(DIK_U))
	{
		EffectFactory::CreateShockwave(pos, D3DXCOLOR(1.0f, 0.8f, 0.5f, 1.0f), 250.0f, 45);
	}

	// 平らな衝撃波 ( くらべる用 )
	if (pKeyboard->GetTrigger(DIK_Y))
	{
		EffectFactory::CreateShockwave(pos + D3DXVECTOR3(0.0f, 2.0f, 0.0f), D3DXCOLOR(0.5f, 0.8f, 1.0f, 1.0f), 250.0f, 45, false);
	}
}
//=========================================================
// ビルボードの確認用オブジェクトを作る
//=========================================================
void CTitle::CreateBillboardSample(void)
{
	// テクスチャ付き : どこから見てもこちらを向く
	Object3DFactory::CreateBillboard(D3DXVECTOR3(-120.0f, 300.0f, 0.0f), D3DXVECTOR2(60.0f, 60.0f), COLOR_WHITE, "yoshida.jpg", true);
}
//=========================================================
// エフェクトの確認 ( 1 : ポリゴン / 2 : 連番画像 / 3 : モデル )
//=========================================================
void CTitle::UpdateEffectSample(void)
{
	CDebugproc::GetInstance()->Print("[EFFECT] 1:ポリゴン 2:連番画像 3:モデル\n");

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// ポリゴン : 光が弾けて、火花が飛び散りながら小さくなる
	if (pKeyboard->GetTrigger(DIK_1))
	{
		const D3DXVECTOR3 pos(-150.0f, 80.0f, 0.0f);
		EffectFactory::CreatePolygonEffect(pos, D3DXVECTOR2(120.0f, 120.0f), D3DXCOLOR(1.0f, 0.9f, 0.6f, 1.0f), 20, TITLEINFO::GlowTex);

		constexpr int nNumSpark = 12;
		for (int nCnt = 0; nCnt < nNumSpark; nCnt++)
		{
			const float fAngle = D3DX_PI * 2.0f * nCnt / nNumSpark;

			EffectFactory::PolygonDesc desc;
			desc.size = D3DXVECTOR2(25.0f, 25.0f);
			desc.col = D3DXCOLOR(1.0f, 0.5f, 0.1f, 1.0f);
			desc.pTexName = TITLEINFO::GlowTex;
			desc.nLife = 40;
			desc.move = D3DXVECTOR3(cosf(fAngle) * 2.0f, 1.5f, sinf(fAngle) * 2.0f);
			EffectFactory::CreatePolygonEffect(pos, desc);
		}
	}

	// 連番画像 : 1回再生して消える
	if (pKeyboard->GetTrigger(DIK_2))
	{
		EffectFactory::CreateSpriteEffect(D3DXVECTOR3(150.0f, 100.0f, 0.0f), D3DXVECTOR2(120.0f, 120.0f), TITLEINFO::SpriteTex, 4, 4, 3);
	}

	// モデル : 回りながら大きくなって薄くなる
	if (pKeyboard->GetTrigger(DIK_3))
	{
		EffectFactory::ModelDesc desc;
		desc.pModelName = TITLEINFO::SnowModel;
		desc.col = D3DXCOLOR(0.6f, 0.8f, 1.0f, 1.0f);
		desc.nLife = 60;
		desc.endScale = D3DXVECTOR3(6.0f, 6.0f, 6.0f);
		desc.spin = D3DXVECTOR3(0.0f, D3DX_PI, 0.0f);
		EffectFactory::CreateModelEffect(D3DXVECTOR3(0.0f, 20.0f, 150.0f), desc);
	}
}
//=========================================================
// パーティクルの確認用エミッターを作る
//=========================================================
void CTitle::CreateParticleSample(void)
{
	// 噴水 : 上へ吹き上がって重力で落ちる
	{
		Particle::Desc desc;
		desc.nMaxParticle = 600;
		desc.fRate = 4.0f;
		desc.fSpread = 0.25f;
		desc.fSpeedMin = 5.0f;
		desc.fSpeedMax = 7.0f;
		desc.gravity = D3DXVECTOR3(0.0f, -0.15f, 0.0f);
		desc.nLifeMin = 60;
		desc.nLifeMax = 80;
		desc.fSizeMin = 8.0f;
		desc.fSizeMax = 14.0f;
		desc.fEndScale = 0.3f;
		desc.startCol = D3DXCOLOR(0.5f, 0.8f, 1.0f, 1.0f);
		desc.endCol = D3DXCOLOR(0.2f, 0.4f, 1.0f, 0.0f);
		desc.pTexName = TITLEINFO::GlowTex;
		m_pFountain = EffectFactory::CreateParticleEmitter(D3DXVECTOR3(-250.0f, 0.0f, 250.0f), desc);
	}

	// 煙 : ゆっくり上って広がる ( 半透明・奥から描く・寿命に合わせて連番画像が進む )
	{
		Particle::Desc desc;
		desc.nMaxParticle = 200;
		desc.fRate = 0.5f;
		desc.shape = Particle::SHAPE_SPHERE;
		desc.shapeSize = D3DXVECTOR3(20.0f, 0.0f, 0.0f);
		desc.fSpread = 0.4f;
		desc.fSpeedMin = 0.5f;
		desc.fSpeedMax = 1.0f;
		desc.fDrag = 0.01f;
		desc.nLifeMin = 80;
		desc.nLifeMax = 120;
		desc.fSizeMin = 30.0f;
		desc.fSizeMax = 50.0f;
		desc.fEndScale = 2.0f;
		desc.startCol = D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.9f);
		desc.endCol = D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.0f);
		desc.fSpinMin = -0.02f;
		desc.fSpinMax = 0.02f;
		desc.pTexName = TITLEINFO::SpriteTex;
		desc.nDivX = 4;
		desc.nDivY = 4;
		desc.blend = CRenderer::BLEND_ALPHA;
		desc.isSort = true;
		m_pSmoke = EffectFactory::CreateParticleEmitter(D3DXVECTOR3(250.0f, 0.0f, 250.0f), desc);
	}
}
//=========================================================
// パーティクルの確認 ( 4 : はじける / 5 : 噴水を出す・止める / 6 : モデルの破片 )
//=========================================================
void CTitle::UpdateParticleSample(void)
{
	// 噴水は GPU、煙は並べ替えを使うので CPU で計算している
	CGPUParticleEmitterComponent* pFountain = m_pFountain ? m_pFountain->GetComponent<CGPUParticleEmitterComponent>() : nullptr;
	CParticleEmitterComponent* pSmoke = m_pSmoke ? m_pSmoke->GetComponent<CParticleEmitterComponent>() : nullptr;

	CDebugproc::GetInstance()->Print("[PARTICLE] 4:はじける 5:噴水を出す・止める 6:モデルの破片 噴水(GPU)を出しているか:%d 煙(CPU)の粒:%d\n",
		pFountain ? pFountain->IsEmitting() : 0, pSmoke ? pSmoke->GetNumParticle() : 0);

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// 300個がはじけて、全部消えたらオブジェクトも消える
	if (pKeyboard->GetTrigger(DIK_4))
	{
		EffectFactory::CreateParticleBurst(D3DXVECTOR3(0.0f, 150.0f, 250.0f), 300, D3DXCOLOR(1.0f, 0.6f, 0.2f, 1.0f), 5.0f, TITLEINFO::GlowTex);
	}

	// モデルの破片 : 上へ飛び散って、回りながら落ちて最後に小さくなる
	if (pKeyboard->GetTrigger(DIK_6))
	{
		EffectFactory::CreateModelParticleBurst(D3DXVECTOR3(0.0f, 50.0f, 250.0f), TITLEINFO::SnowModel, 30, 6.0f, 1.5f);
	}

	// 噴水を出す・止める
	if (pKeyboard->GetTrigger(DIK_5) && pFountain)
	{
		if (pFountain->IsEmitting())
		{
			pFountain->Stop();
		}
		else
		{
			pFountain->Play();
		}
	}
}
//=========================================================
// GPUパーティクルの確認用エミッターを作る
//=========================================================
void CTitle::CreateGPUParticleSample(void)
{
	// 雪 : 広い箱の中から10万個近くがゆっくり降る
	Particle::Desc desc;
	desc.nMaxParticle = 100000;
	desc.fRate = 250.0f;
	desc.shape = Particle::SHAPE_BOX;
	desc.shapeSize = D3DXVECTOR3(1500.0f, 0.0f, 1500.0f);
	desc.dir = D3DXVECTOR3(0.0f, -1.0f, 0.0f);
	desc.fSpread = 0.3f;
	desc.fSpeedMin = 1.0f;
	desc.fSpeedMax = 2.0f;
	desc.nLifeMin = 360;
	desc.nLifeMax = 700;
	desc.fSizeMin = 5.0f;
	desc.fSizeMax = 20.0f;
	desc.fEndScale = 1.0f;
	desc.startCol = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);
	desc.endCol = D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.9f);
	desc.ease = Tween::EASE_IN_CUBIC;
	desc.pTexName = TITLEINFO::GlowTex;
	m_pGPUSnow = EffectFactory::CreateParticleEmitter(D3DXVECTOR3(0.0f, 700.0f, 0.0f), desc);
}
//=========================================================
// GPUパーティクルの確認 ( 7 : 5万個はじける / 8 : 雪を出す・止める )
//=========================================================
void CTitle::UpdateGPUParticleSample(void)
{
	CGPUParticleEmitterComponent* pSnow = m_pGPUSnow ? m_pGPUSnow->GetComponent<CGPUParticleEmitterComponent>() : nullptr;

	CDebugproc::GetInstance()->Print("[GPU PARTICLE] 7:5万個はじける 8:雪を出す・止める 雪の最大:%d 雪を出しているか:%d\n",
		pSnow ? pSnow->GetMaxParticle() : 0, pSnow ? pSnow->IsEmitting() : 0);

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// 5万個がはじけて、全部消えたらオブジェクトも消える
	if (pKeyboard->GetTrigger(DIK_7))
	{
		EffectFactory::CreateParticleBurst(D3DXVECTOR3(0.0f, 300.0f, 400.0f), 50000, D3DXCOLOR(1.0f, 0.5f, 0.8f, 1.0f), 8.0f, TITLEINFO::GlowTex);
	}

	// 雪を出す・止める
	if (pKeyboard->GetTrigger(DIK_8) && pSnow)
	{
		if (pSnow->IsEmitting())
		{
			pSnow->Stop();
		}
		else
		{
			pSnow->Play();
		}
	}
}
//=========================================================
// 攻撃の予兆の閃光の確認 ( 9 : キャラクターの頭の上に出す )
//=========================================================
void CTitle::UpdateFlashSample(void)
{
	CDebugproc::GetInstance()->Print("[FLASH] 9:キャラクターの頭の上で閃光\n");

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr || !pKeyboard->GetTrigger(DIK_9)) return;

	// キャラクターに付いていく
	CTransformComponent* pTransform = m_pCharactor ? m_pCharactor->GetComponent<CTransformComponent>() : nullptr;
	if (pTransform == nullptr) return;

	// エフェクト生成
	EffectFactory::CreateWarningFlash(D3DXVECTOR3(0.0f, 80.0f, 0.0f), D3DXCOLOR(1.0f, 0.0f, 0.1f, 1.0f), pTransform);
}
//=========================================================
// 画面のブラーの確認 ( 0 : ずっとかける・やめる / B : 真ん中から60フレーム / N : キャラクターから60フレーム )
//=========================================================
void CTitle::UpdateBlurSample(void)
{
	CBlurRenderer* pBlur = CBlurRenderer::GetInstance();
	CDebugproc::GetInstance()->Print("[BLUR] 0:ずっとかける切り替え B:真ん中から60F N:キャラクターから60F かけているか:%d\n", pBlur->IsActive() ? 1 : 0);

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// ずっとかける・やめる
	if (pKeyboard->GetTrigger(DIK_0))
	{
		CBlurRenderer::Param param;
		if (pBlur->GetParam().fAlpha <= 0.0f)
		{
			// 画面の真ん中から外へ流れる残像
			param.fAlpha = 0.95f;
			param.fScale = 1.02f;
		}
		pBlur->SetParam(param);
	}

	// 決めた時間だけかける
	if (pKeyboard->GetTrigger(DIK_B)) StartBlurTest(60, false);
	if (pKeyboard->GetTrigger(DIK_N)) StartBlurTest(60, true);
}
//=========================================================
// 決めた時間だけブラーをかける ( 確認用 )
//=========================================================
void CTitle::StartBlurTest(int nFrame, bool isFollow)
{
	// キャラクターを中心にする時は、キャラクターに付いていく
	CTransformComponent* pFollow = nullptr;
	if (isFollow && m_pCharactor) pFollow = m_pCharactor->GetComponent<CTransformComponent>();

	EffectFactory::CreateScreenBlur(nFrame, 0.66f, 1.01f, pFollow);
}
//=========================================================
// キャラクターが光る確認 ( G : ずっと光らせる・やめる / H : 60フレームだけ光らせる )
//=========================================================
void CTitle::UpdateGlowSample(void)
{
	if (m_pCharactor == nullptr) return;

	CDebugproc::GetInstance()->Print("[GLOW] G:ずっと光らせる切り替え H:60Fだけ光らせる 光るモデルの数:%d\n", CGhostRenderer::GetInstance()->GetNumGhost());

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// ずっと光らせる・やめる ( 無ければ付ける )
	if (pKeyboard->GetTrigger(DIK_G))
	{
		CCharacterGlowComponent* pGlow = m_pCharactor->AddComponent<CCharacterGlowComponent>();
		if (pGlow) pGlow->SetGlow(!pGlow->IsGlow());
	}

	// 決めた時間だけ光らせる
	if (pKeyboard->GetTrigger(DIK_H)) StartGlowTest(120, D3DXCOLOR(1.0f, 0.35f, 0.7f, 1.0f));
}
//=========================================================
// 決めた時間だけキャラクターを光らせる ( 確認用 )
//=========================================================
void CTitle::StartGlowTest(int nFrame, const D3DXCOLOR& col)
{
	EffectFactory::StartCharacterGlow(m_pCharactor, nFrame, col);
}
//=========================================================
// 残像の確認 ( J : 60フレーム残像を出す / K : 光る + 残像 + ブラーをまとめて )
//=========================================================
void CTitle::UpdateAfterImageSample(void)
{
	if (m_pCharactor == nullptr) return;

	CAfterImageComponent* pAfterImage = m_pCharactor->GetComponent<CAfterImageComponent>();
	CDebugproc::GetInstance()->Print("[AFTERIMAGE] J:60F残像(歩いて確認) K:光る+残像+ブラー 残っている姿:%d\n", pAfterImage ? pAfterImage->GetNumImage() : 0);

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr) return;

	// 残像だけ
	if (pKeyboard->GetTrigger(DIK_J)) StartAfterImageTest(60, D3DXCOLOR(1.0f, 0.35f, 0.7f, 0.8f));

	// パリィの時のような組み合わせ ( キャラクターが光って、残像が出て、キャラクターを中心に画面が流れる )
	if (pKeyboard->GetTrigger(DIK_K))
	{
		const D3DXCOLOR col(1.0f, 0.35f, 0.7f, 1.0f);
		StartGlowTest(40, col);
		StartAfterImageTest(100, D3DXCOLOR(col.r, col.g, col.b, 0.8f));
		StartBlurTest(120, true);
	}
}
//=========================================================
// 決めた時間だけ残像を出す ( 確認用 )
//=========================================================
void CTitle::StartAfterImageTest(int nFrame, const D3DXCOLOR& col)
{
	EffectFactory::StartAfterImage(m_pCharactor, nFrame, col);
}
//=========================================================
// 描画処理
//=========================================================
void CTitle::Draw(void)
{

}
