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

//*********************************************************
// コンポーネントのインクルードファイル
//*********************************************************
#include "component/rigidbody_component.h"
#include "core/debugproc.h"
#include "core/manager.h"
#include "physics/physics_world.h"
#include "object/object_manager.h"
#include "component/transform_component.h"
#include "component/collision_test_component.h"
#include "component/motion_component.h"
#include "core/input.h"

//=========================================================
// コンストラクタ
//=========================================================
CTitle::CTitle() : CScene(CScene::MODE_TITLE),
m_pCharactor(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CTitle::~CTitle()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CTitle::Init(void)
{
	// 3Dポリゴンの床の生成
	Object3DFactory::CreatePhysicsPolygon(VECTOR3_NULL, VECTOR3_NULL, D3DXVECTOR2(300.0f, 300.0f), COLOR_WHITE, "Select4P.jpg");

	// 落ちてくるドアを生成
	ObjectXFactory::CreatePhysicsModel(D3DXVECTOR3(0.0f, 400.0f, 0.0f), D3DXVECTOR3(0.4f, 0.0f, 0.6f), INITSCALE, "MapObject/Door.x");

	// キャラクター生成
	m_pCharactor = CharactorFactory::PhysicsCharactor(D3DXVECTOR3(0.0f, 100.0f, 0.0f), VECTOR3_NULL, "data/MOTION/PlayerMotion.txt");

	// 当たり判定の確認
	if (m_pCharactor) m_pCharactor->AddComponent<CCollisionTestComponent>("Player", true);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CTitle::Uninit(void)
{
	m_pCharactor = nullptr;

}
//=========================================================
// 更新処理
//=========================================================
void CTitle::Update(void)
{
	CDebugproc::GetInstance()->Print("scene : [ TITLE ]\n");

	// モーションの確認 ( 1～9キーで切り替え )
	CMotionComponent* pMotion = nullptr;
	if (m_pCharactor == nullptr || !m_pCharactor->TryGetComponent(pMotion)) return;

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	for (int nCnt = 0; nCnt < 9; nCnt++)
	{
		if (pKeyboard->GetTrigger(DIK_1 + nCnt))
		{
			pMotion->SetMotion(nCnt, 10);
		}
	}

	CDebugproc::GetInstance()->Print("[MOTION] 種類:%d / %d キー:%d フレーム:%d / %d 終了:%d ブレンド中:%d\n",
		pMotion->GetMotionType(), pMotion->GetMotionCount(), pMotion->GetKey(),
		pMotion->GetFrame(), pMotion->GetTotalFrame(), pMotion->IsFinish(), pMotion->IsBlend());
}
//=========================================================
// 描画処理
//=========================================================
void CTitle::Draw(void)
{

}
