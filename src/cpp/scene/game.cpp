//=========================================================
//
// ゲームシーン処理 [ game.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/game.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/charactor_factory.h"
#include "Factory/effect_factory.h"
#include "Factory/mesh_factory.h"
#include "camera/camera_follow_system.h"
#include "component/dodge_component.h"
#include "component/motion_component.h"
#include "component/player_component.h"
#include "component/rigidbody_component.h"
#include "component/transform_component.h"
#include "component/weapon_hit_component.h"
#include "core/camera.h"
#include "core/debugproc.h"
#include "core/input.h"
#include "core/manager.h"
#include "scene/load_list.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace GAMEINFO
{
	constexpr const char* FieldTex = "Field/field_grid.png";			// 地面のテクスチャ
	constexpr const char* PlayerMotion = "data/MOTION/motionSamurai.txt";	// プレイヤーのモーション
	constexpr const char* EnemyMotion = "data/MOTION/motionSamurai.txt";	// 敵のモーション

	const D3DXVECTOR3 PlayerPos = D3DXVECTOR3(0.0f, 100.0f, 0.0f);		// プレイヤーの最初の位置
	const D3DXVECTOR3 EnemyPos = D3DXVECTOR3(0.0f, 0.0f, -350.0f);		// 敵の位置
	constexpr float FallHeight = -300.0f;								// これより下に落ちたら最初の位置へ戻す

	// プレイヤーのモーション番号 ( motionSamurai.txt )
	constexpr int AttackMotion = 2;		// 攻撃
	constexpr int ComboMotion = 7;		// コンボ
	constexpr int DodgeMotion = 9;		// 回避
	constexpr int ComboInterval = 12;	// コンボが同じ相手にまた当たるまでの時間

	// 刀 ( motionSamurai.txt )
	constexpr int KatanaPart = 15;									// 刀のパーツ番号
	const D3DXVECTOR3 KatanaBase = D3DXVECTOR3(0.0f, 5.0f, 0.0f);	// 刃の根元 ( 刀のモデルから見た位置 )
	const D3DXVECTOR3 KatanaTip = D3DXVECTOR3(0.0f, 34.0f, 1.0f);	// 刃の先
}

//=========================================================
// コンストラクタ
//=========================================================
CGame::CGame() : CScene(CScene::MODE_GAME),
m_pPlayer(nullptr),
m_pEnemy(nullptr),
m_pause()
{

}
//=========================================================
// デストラクタ
//=========================================================
CGame::~CGame()
{

}
//=========================================================
// 読み込みリストに書く
//=========================================================
void CGame::SetupLoad(CLoadList& list)
{
	list.AddMotion(GAMEINFO::PlayerMotion);
	list.AddMotion(GAMEINFO::EnemyMotion);
	list.AddTexture(GAMEINFO::FieldTex);
	EffectFactory::SetupLoad(list);
	m_pause.SetupLoad(list);
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CGame::Init(void)
{
	CreateField();
	if (FAILED(CreatePlayer())) return E_FAIL;
	if (FAILED(CreateEnemy())) return E_FAIL;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CGame::Uninit(void)
{
	// プレイヤーと敵が消えるので、見ているカメラを先に外す
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera == nullptr) return;

	pCamera->EndLockOn();
	pCamera->RemoveSystem<CCameraFollowSystem>();
}
//=========================================================
// 更新処理
//=========================================================
void CGame::Update(void)
{
	CDebugproc::GetInstance()->Print("scene : [ GAME ]\n");
	CDebugproc::GetInstance()->Print("[KEY] WASD:移動 SPACE:ジャンプ 左CTRL:回避 Q:ロックオン I:攻撃 M:コンボ P:ポーズ\n");

	// ポーズ中はゲームの操作をしない
	if (m_pause.Update()) return;

	UpdateLockOn();
	UpdateAttack();
	UpdateFall();
}
//=========================================================
// 地面を作る
//=========================================================
void CGame::CreateField(void)
{
	// 平らな地面 ( 1マス12.5 × 160マス = 2000 × 2000 )
	MeshFactory::FieldDesc field;
	field.field.nDivX = 160;
	field.field.nDivZ = 160;
	field.field.blockSize = D3DXVECTOR2(12.5f, 12.5f);
	field.mesh.texName = GAMEINFO::FieldTex;
	field.mesh.texRepeat = D3DXVECTOR2(40.0f, 40.0f);
	MeshFactory::CreateField(VECTOR3_NULL, field);
}
//=========================================================
// プレイヤーと追従カメラを作る
//=========================================================
HRESULT CGame::CreatePlayer(void)
{
	m_pPlayer = CharactorFactory::PhysicsCharactor(GAMEINFO::PlayerPos, VECTOR3_NULL, GAMEINFO::PlayerMotion);
	if (m_pPlayer == nullptr) return E_FAIL;

	// 回避のモーションはキャラクターごとに決める
	CDodgeComponent* pDodge = nullptr;
	if (m_pPlayer->TryGetComponent(pDodge)) pDodge->SetMotion(GAMEINFO::DodgeMotion);

	// 刀の当たり判定 ( 当たったらヒットエフェクトを出す )
	CWeaponHitComponent::Desc weapon;
	weapon.nPartIdx = GAMEINFO::KatanaPart;
	weapon.base = GAMEINFO::KatanaBase;
	weapon.tip = GAMEINFO::KatanaTip;
	if (CWeaponHitComponent* pWeaponHit = m_pPlayer->AddComponent<CWeaponHitComponent>(weapon))
	{
		pWeaponHit->SetOnHit([](const CWeaponHitComponent::HIT& hit)
		{
			EffectFactory::CreateHitEffect(hit.pos, hit.dir, hit.pObject);
		});
	}

	// 後ろから追いかけるカメラ
	CTransformComponent* pTransform = nullptr;
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pCamera && m_pPlayer->TryGetComponent(pTransform))
	{
		pCamera->SetFreeMode(false);
		pCamera->CreateSystem<CCameraFollowSystem>(pTransform);
	}

	return S_OK;
}
//=========================================================
// 敵を作る
//=========================================================
HRESULT CGame::CreateEnemy(void)
{
	// プレイヤーの方を向かせる
	m_pEnemy = CharactorFactory::SimpleCharactor(GAMEINFO::EnemyPos, D3DXVECTOR3(0.0f, D3DX_PI, 0.0f), GAMEINFO::EnemyMotion);
	if (m_pEnemy == nullptr) return E_FAIL;

	// すり抜けないように、動かない当たり判定を付ける ( 半径20・高さ80 )
	CRigidBodyComponent::Desc body;
	body.shape = ColliderShape::Capsule(20.0f, 20.0f, D3DXVECTOR3(0.0f, 40.0f, 0.0f));
	body.motion = CRigidBodyComponent::MOTION_STATIC;
	body.group = PhysicsGroup::GROUP_ENEMY;
	body.mask = PhysicsGroup::MASK_ENEMY;
	m_pEnemy->AddComponent<CRigidBodyComponent>(body);

	return S_OK;
}
//=========================================================
// ロックオンの切り替え
//=========================================================
void CGame::UpdateLockOn(void)
{
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	CCamera* pCamera = CManager::GetInstance()->GetCamera();
	if (pKeyboard == nullptr || pCamera == nullptr || !pKeyboard->GetTrigger(DIK_Q)) return;

	// もうロックオンしていれば外す
	if (pCamera->IsLockOn())
	{
		pCamera->EndLockOn();
		return;
	}

	CTransformComponent* pPlayer = nullptr;
	CTransformComponent* pEnemy = nullptr;
	if (m_pPlayer && m_pEnemy && m_pPlayer->TryGetComponent(pPlayer) && m_pEnemy->TryGetComponent(pEnemy))
	{
		pCamera->StartLockOn(pPlayer, pEnemy);
	}
}
//=========================================================
// 攻撃
//=========================================================
void CGame::UpdateAttack(void)
{
	CPlayerComponent* pPlayer = nullptr;
	CMotionComponent* pMotion = nullptr;
	if (m_pPlayer == nullptr || !m_pPlayer->TryGetComponent(pPlayer) || !m_pPlayer->TryGetComponent(pMotion)) return;

	// 攻撃中・回避中は受け付けない
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard == nullptr || pPlayer->IsAction()) return;

	int nMotion = -1;
	if (pKeyboard->GetTrigger(DIK_I)) nMotion = GAMEINFO::AttackMotion;
	if (pKeyboard->GetTrigger(DIK_M)) nMotion = GAMEINFO::ComboMotion;
	if (nMotion < 0) return;

	// モーションを最後まで再生して、その間だけ軌跡と当たり判定を出す
	pPlayer->PlayAction(nMotion);
	const int nFrame = pMotion->GetTotalFrame();
	EffectFactory::StartSwordTrail(m_pPlayer, GAMEINFO::KatanaPart, GAMEINFO::KatanaBase, GAMEINFO::KatanaTip, nFrame);

	// コンボだけは同じ相手に何度も当たる
	CWeaponHitComponent* pWeaponHit = nullptr;
	if (m_pPlayer->TryGetComponent(pWeaponHit))
	{
		pWeaponHit->Start(nFrame, nMotion == GAMEINFO::ComboMotion ? GAMEINFO::ComboInterval : 0);
	}
}
//=========================================================
// 地面から落ちたら最初の場所へ戻す
//=========================================================
void CGame::UpdateFall(void)
{
	CTransformComponent* pTransform = nullptr;
	CRigidBodyComponent* pBody = nullptr;
	if (m_pPlayer == nullptr || !m_pPlayer->TryGetComponent(pTransform) || !m_pPlayer->TryGetComponent(pBody)) return;

	if (pTransform->GetPos().y > GAMEINFO::FallHeight) return;

	// 物理で動いているので、剛体の方を動かす ( 落ちる速さも消す )
	pBody->SetPosition(GAMEINFO::PlayerPos);
	pBody->SetLinearVelocity(VECTOR3_NULL);
}
//=========================================================
// 描画処理
//=========================================================
void CGame::Draw(void)
{

}
