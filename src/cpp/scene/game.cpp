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
#include "component/enemy_attack_component.h"
#include "component/motion_component.h"
#include "component/parry_component.h"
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
	constexpr int StaggerMotion = 10;	// よろける
	constexpr int StaggerFrame = 40;	// 攻撃を受けてよろける時間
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
m_nNumParry(0),
m_nParryTime(0),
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
	CDebugproc::GetInstance()->Print("[KEY] WASD:移動 SPACE:ジャンプ 左CTRL:回避 Q:ロックオン I:攻撃 M:コンボ F:パリィ P:ポーズ\n");
	CDebugproc::GetInstance()->Print("[PARRY] 弾いた数:%d 押してから弾くまで:%dフレーム\n", m_nNumParry, m_nParryTime);

	// ポーズ中はゲームの操作をしない
	if (m_pause.Update()) return;

	UpdateLockOn();
	UpdateAttack();
	UpdateParry();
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

	// パリィ
	m_pPlayer->AddComponent<CParryComponent>();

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

	// すり抜けないように当たり判定を付ける ( 半径20・高さ80。位置はプログラムで動かす )
	CRigidBodyComponent::Desc body;
	body.shape = ColliderShape::Capsule(20.0f, 20.0f, D3DXVECTOR3(0.0f, 40.0f, 0.0f));
	body.motion = CRigidBodyComponent::MOTION_KINEMATIC;
	body.group = PhysicsGroup::GROUP_ENEMY;
	body.mask = PhysicsGroup::MASK_ENEMY;
	m_pEnemy->AddComponent<CRigidBodyComponent>(body);

	// 刀の当たり判定 ( プレイヤーだけに当たる )
	CWeaponHitComponent::Desc weapon;
	weapon.nPartIdx = GAMEINFO::KatanaPart;
	weapon.base = GAMEINFO::KatanaBase;
	weapon.tip = GAMEINFO::KatanaTip;
	weapon.mask = PhysicsGroup::GROUP_PLAYER;
	if (CWeaponHitComponent* pWeaponHit = m_pEnemy->AddComponent<CWeaponHitComponent>(weapon))
	{
		// 回避の無敵中は当たらない
		pWeaponHit->SetOnCheck([](CGameObject* pObject)
		{
			CDodgeComponent* pDodge = nullptr;
			return !(pObject->TryGetComponent(pDodge) && pDodge->IsInvincible());
		});
		pWeaponHit->SetOnHit([this](const CWeaponHitComponent::HIT& hit)
		{
			OnHitPlayer(hit.pos, hit.dir);
		});
	}

	// 近くに来たプレイヤーを攻撃する
	CTransformComponent* pPlayer = nullptr;
	CEnemyAttackComponent* pAttack = m_pEnemy->AddComponent<CEnemyAttackComponent>();
	if (pAttack && m_pPlayer && m_pPlayer->TryGetComponent(pPlayer)) pAttack->SetTarget(pPlayer);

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
// パリィ
//=========================================================
void CGame::UpdateParry(void)
{
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	CParryComponent* pParry = nullptr;
	if (pKeyboard == nullptr || m_pPlayer == nullptr || !m_pPlayer->TryGetComponent(pParry)) return;

	if (pKeyboard->GetTrigger(DIK_F)) pParry->Start();
}
//=========================================================
// 敵の攻撃がプレイヤーに届いた時
//=========================================================
void CGame::OnHitPlayer(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir)
{
	CParryComponent* pParry = nullptr;
	CTransformComponent* pEnemy = nullptr;
	CTransformComponent* pPlayerTransform = nullptr;
	CEnemyAttackComponent* pAttack = nullptr;
	const bool isParry = m_pPlayer->TryGetComponent(pParry) && pParry->IsParry() && m_pPlayer->TryGetComponent(pPlayerTransform) &&
		m_pEnemy->TryGetComponent(pEnemy) && m_pEnemy->TryGetComponent(pAttack);

	// 当たった : プレイヤーがよろける
	if (!isParry)
	{
		EffectFactory::CreateHitEffect(pos, dir, m_pPlayer);

		CPlayerComponent* pPlayer = nullptr;
		if (m_pPlayer->TryGetComponent(pPlayer)) pPlayer->Stagger(GAMEINFO::StaggerMotion, GAMEINFO::StaggerFrame);
		return;
	}

	// 弾いた : 敵がよろけて、お互いに後ろへ滑る
	m_nNumParry++;
	m_nParryTime = pParry->GetTime();
	pParry->Success(pEnemy->GetWorldPos());
	pAttack->Stagger(pPlayerTransform->GetWorldPos());

	// 火花・ブラー・体の光・残像
	EffectFactory::CreateParryEffect(pos, dir, m_pPlayer, m_pEnemy);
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
