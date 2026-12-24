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
#include "component/combo_component.h"
#include "component/dodge_component.h"
#include "component/enemy_attack_component.h"
#include "component/enemy_move_component.h"
#include "component/ground_follow_component.h"
#include "component/motion_component.h"
#include "component/parry_component.h"
#include "component/player_component.h"
#include "component/rigidbody_component.h"
#include "component/transform_component.h"
#include "component/velocity_component.h"
#include "component/weapon_hit_component.h"
#include "component/wind_component.h"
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
	constexpr const char* PlayerMotion = "data/MOTION/motionHero.txt";	// プレイヤーのモーション
	constexpr const char* EnemyMotion = "data/MOTION/motionSamurai.txt";	// 敵のモーション

	const D3DXVECTOR3 PlayerPos = D3DXVECTOR3(0.0f, 100.0f, 0.0f);		// プレイヤーの最初の位置
	const D3DXVECTOR3 EnemyPos = D3DXVECTOR3(0.0f, 0.0f, -350.0f);		// 敵の位置
	constexpr float FallHeight = -300.0f;								// これより下に落ちたら最初の位置へ戻す

	// 移動の速さ ( 足が滑らないように、モーションに合わせた値 )
	constexpr float RunSpeed = 280.0f;									// 走る速さ
	constexpr float DashSpeed = 500.0f;									// ダッシュの速さ
	constexpr float WalkSpeed = 60.0f;									// 歩く速さ

	// プレイヤーのモーション番号
	constexpr int WalkMotion = 1;		// 歩き
	constexpr int RunMotion = 2;		// 走り
	constexpr int DashMotion = 13;		// ダッシュ
	constexpr int ParryMotion = 12;		// パリィで弾く
	constexpr int AttackMotion1 = 14;	// 攻撃の1段目 ( 右下 → 左上へ斬り上げ )
	constexpr int AttackMotion2 = 15;	// 攻撃の2段目 ( 左 → 右へ横薙ぎ )
	constexpr int AttackMotion3 = 16;	// 攻撃の3段目 ( 正面へまっすぐ振り下ろす )
	constexpr int AttackMotion4 = 17;	// 攻撃の4段目 ( タメて薙ぎ払う )
	constexpr int DodgeMotion = 9;		// 回避
	constexpr int StaggerMotion = 10;	// よろける
	constexpr int StaggerFrame = 40;	// 攻撃を受けてよろける時間

	// コンボ ( 1行が1撃。時間は全部、モーションの何フレーム目か )
	const std::vector<CComboComponent::Attack> Combo =
	{
		{.nMotion = AttackMotion1, .nStart = 0, .nHitStart = 6, .nHitEnd = 14, .nHitInterval = 0, .nMoveStart = 5, .nMoveEnd = 12, .fMove = 45.0f, .nInputStart = 1, .nDodge = 14, .nCancel = 20, .nEnd = 33, .nNext = 1, .nHitStop = 2, .fPower = 1.0f },
		{.nMotion = AttackMotion2, .nStart = 0, .nHitStart = 6, .nHitEnd = 14, .nHitInterval = 0, .nMoveStart = 5, .nMoveEnd = 12, .fMove = 45.0f, .nInputStart = 1, .nDodge = 14, .nCancel = 20, .nEnd = 35, .nNext = 2, .nHitStop = 2, .fPower = 1.0f },
		{.nMotion = AttackMotion3, .nStart = 0, .nHitStart = 8, .nHitEnd = 15, .nHitInterval = 0, .nMoveStart = 5, .nMoveEnd = 13, .fMove = 55.0f, .nInputStart = 1, .nDodge = 16, .nCancel = 20, .nEnd = 37, .nNext = 3, .nHitStop = 3, .fPower = 1.2f },
		{.nMotion = AttackMotion4, .nStart = 0, .nHitStart = 17, .nHitEnd = 26, .nHitInterval = 0, .nMoveStart = 15, .nMoveEnd = 22, .fMove = 95.0f, .nInputStart = 0, .nDodge = 26, .nCancel = 0, .nEnd = 49, .nNext = -1, .nHitStop = 8, .fPower = 2.0f },
	};

	// 剣 ( motionHero.txt )
	constexpr int KatanaPart = 15;									// 剣のパーツ番号
	const D3DXVECTOR3 KatanaBase = D3DXVECTOR3(0.0f, 5.0f, 0.0f);	// 刃の根元 ( 剣のモデルから見た位置 )
	const D3DXVECTOR3 KatanaTip = D3DXVECTOR3(0.0f, 34.0f, 0.0f);	// 刃の先
}

//=========================================================
// コンストラクタ
//=========================================================
CGame::CGame() : CScene(CScene::MODE_GAME),
m_pPlayer(nullptr),
m_pEnemy(nullptr),
m_pWind(nullptr),
m_nNumParry(0),
m_nNumJust(0),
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
	//if (FAILED(CreateEnemy())) return E_FAIL;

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
	CDebugproc::GetInstance()->Print("[KEY] WASD:走る 左SHIFT:ダッシュ C:歩く SPACE:ジャンプ 左CTRL:回避 Q:ロックオン 左クリック:攻撃(続けて押すと4段) F:パリィ P:ポーズ\n");
	CDebugproc::GetInstance()->Print("[PARRY] 弾いた数:%d 押してから弾くまで:%dフレーム\n", m_nNumParry, m_nParryTime);
	CDebugproc::GetInstance()->Print("[DODGE] ジャスト回避の数:%d\n", m_nNumJust);

	// ポーズ中はゲームの操作をしない
	if (m_pause.Update()) return;

	UpdateLockOn();
	UpdateAttack();
	UpdateParry();
	UpdateWind();
	UpdateFall();
}
//=========================================================
// 地面を作る
//=========================================================
void CGame::CreateField(void)
{
	// 平らな地面 ( 1マス12.5 × 160マス = 2000 × 2000 )
	MeshFactory::FieldDesc field;
	field.field.nDivX = 100;
	field.field.nDivZ = 100;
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

	// ふだんは走る。左シフトを押している間はダッシュ、C を押している間は歩く
	CPlayerComponent* pPlayer = nullptr;
	if (m_pPlayer->TryGetComponent(pPlayer))
	{
		pPlayer->SetRun(GAMEINFO::RunMotion, GAMEINFO::RunSpeed);
		pPlayer->SetDash(GAMEINFO::DashMotion, GAMEINFO::DashSpeed);
		pPlayer->SetWalk(GAMEINFO::WalkMotion, GAMEINFO::WalkSpeed);
	}

	// 回避のモーションはキャラクターごとに決める
	CDodgeComponent* pDodge = nullptr;
	if (m_pPlayer->TryGetComponent(pDodge))
	{
		pDodge->SetMotion(GAMEINFO::DodgeMotion);

		// 敵の攻撃に合わせて避けたら、ジャスト回避になる
		pDodge->SetJust(
			[this]()
			{
				CEnemyAttackComponent* pAttack = nullptr;
				return m_pEnemy && m_pEnemy->TryGetComponent(pAttack) && pAttack->IsJustTiming();
			},
			[this]() { OnJustDodge(); });
	}

	// 刀の当たり判定 ( 当たったらヒットエフェクトを出す )
	CWeaponHitComponent::Desc weapon;
	weapon.nPartIdx = GAMEINFO::KatanaPart;
	weapon.base = GAMEINFO::KatanaBase;
	weapon.tip = GAMEINFO::KatanaTip;
	if (CWeaponHitComponent* pWeaponHit = m_pPlayer->AddComponent<CWeaponHitComponent>(weapon))
	{
		pWeaponHit->SetOnHit([this](const CWeaponHitComponent::HIT& hit)
			{
				OnHitEnemy(hit.pos, hit.dir, hit.pObject);
			});
	}

	// コンボ ( 刀の当たり判定を使うので、その後に付ける )
	m_pPlayer->AddComponent<CComboComponent>(GAMEINFO::Combo);

	// パリィ
	CParryComponent::Desc parry;
	parry.nMotion = GAMEINFO::ParryMotion;
	m_pPlayer->AddComponent<CParryComponent>(parry);

	// ダッシュすると体のまわりに風が流れる
	m_pWind = EffectFactory::CreateWind(m_pPlayer);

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

	// 離れているプレイヤーへ歩いて近づく
	m_pEnemy->AddComponent<CEnemyMoveComponent>();

	// 地面が揺れたら、足元の高さを合わせる
	m_pEnemy->AddComponent<CGroundFollowComponent>();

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
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	CInputMouse* pMouse = CManager::GetInstance()->GetMouse();

	// コンボのコンポーネント
	CComboComponent* pCombo = nullptr;
	if (pKeyboard == nullptr || m_pPlayer == nullptr || !m_pPlayer->TryGetComponent(pCombo)) return;

	// 押すたびに次の攻撃へつながる
	if (pMouse->GetTriggerDown(CInputMouse::MOUSE_LEFT)) pCombo->Input();

	// 時間の調整用 ( 今が何段目の何フレーム目か )
	CDebugproc::GetInstance()->Print("[COMBO] %d段目 %dフレーム 次の予約:%s\n", pCombo->GetIndex() + 1, pCombo->GetFrame(), pCombo->IsReserve() ? "あり" : "なし");
}
//=========================================================
// ダッシュしている時の風
//=========================================================
void CGame::UpdateWind(void)
{
	CPlayerComponent* pPlayer = nullptr;
	if (m_pWind == nullptr || m_pPlayer == nullptr || !m_pPlayer->TryGetComponent(pPlayer)) return;

	// ダッシュ中だけ出す ( 攻撃・回避・よろけている時は、ダッシュにならないので出ない )
	m_pWind->SetEmit(pPlayer->IsDash());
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
// プレイヤーの攻撃が敵に当たった時
//=========================================================
void CGame::OnHitEnemy(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pTarget)
{
	// 演出の強さは、今の攻撃の設定で決める
	CComboComponent* pCombo = nullptr;
	const CComboComponent::Attack* pAttack = m_pPlayer->TryGetComponent(pCombo) ? pCombo->GetAttack() : nullptr;
	EffectFactory::CreateSlashHitEffect(pos, dir, pTarget, pAttack ? pAttack->fPower : 1.0f);

	if (pAttack == nullptr) return;

	// 自分と相手を止める
	m_pPlayer->SetHitStop(pAttack->nHitStop);
	pTarget->SetHitStop(pAttack->nHitStop);

	// 物理は止まらないので、止まっている間に踏み込みの勢いで滑らないようにする
	CVelocityComponent* pVelocity = nullptr;
	if (m_pPlayer->TryGetComponent(pVelocity)) pVelocity->SetHorizontalVelocity(VECTOR3_NULL);
}
//=========================================================
// ジャスト回避した時
//=========================================================
void CGame::OnJustDodge(void)
{
	m_nNumJust++;
	EffectFactory::CreateJustDodgeEffect(m_pPlayer, m_pEnemy);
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
