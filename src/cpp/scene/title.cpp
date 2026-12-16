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
#include "component/character_component.h"
#include "component/player_component.h"
#include "core/input.h"
#include "core/instancing_renderer.h"
#include "component/model_x_component.h"
#include "manager/model_manager.h"
#include <cstdlib>
#include "component/collision_mouse_2d_component.h"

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
	constexpr int SnowRow = 10;								// 1段の縦横の数
	constexpr int SnowLayer = 5;							// 段の数
	constexpr float SnowStartHeight = 300.0f;				// 一番下の段の高さ
	const D3DXVECTOR3 SnowCenter = D3DXVECTOR3(0.0f, 0.0f, 400.0f);	// 落とす場所の中心
}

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
	Object3DFactory::CreatePhysicsPolygon(VECTOR3_NULL, VECTOR3_NULL, D3DXVECTOR2(3000.0f, 3000.0f), COLOR_WHITE, "Select4P.jpg");

	// プレイヤー生成
	m_pCharactor = CharactorFactory::PhysicsCharactor(D3DXVECTOR3(0.0f, 100.0f, 0.0f), VECTOR3_NULL, "data/MOTION/PlayerMotion.txt");

	// マウスの当たり判定の確認
	nClickCount = 0;
	CGameObject* pButton = Object2DFactory::CreatePolygon(D3DXVECTOR3(1100.0f, 620.0f, 0.0f), D3DXVECTOR2(240.0f, 80.0f), COLOR_WHITE, "yoshida.jpg");
	if (pButton)
	{
		if (CCollisionMouse2DComponent* pMouseHit = pButton->AddComponent<CCollisionMouse2DComponent>())
		{
			pMouseHit->SetHoverColor(COLOR_RED);
			pMouseHit->SetOnClick([]() { nClickCount++; });
		}
	}

	//// 雪ブロックの間隔はモデルの大きさから決める
	//D3DXVECTOR3 snowSize = D3DXVECTOR3(50.0f, 50.0f, 50.0f);
	//CModelManager* pModelManager = CManager::GetInstance()->GetModelManager();
	//if (const CModelManager::MODEL_DATA* pData = pModelManager->GetData(pModelManager->Register(TITLEINFO::SnowModel)))
	//{
	//	snowSize = pData->Size;
	//}

	//const float fSpace = (std::max)(snowSize.x, snowSize.z) * 1.5f;
	//const float fLayerSpace = snowSize.y * 2.0f;
	//const float fHalf = (TITLEINFO::SnowRow - 1) * 0.5f;

	//// 雪ブロックを落とす
	//for (int nLayer = 0; nLayer < TITLEINFO::SnowLayer; nLayer++)
	//{
	//	for (int nZ = 0; nZ < TITLEINFO::SnowRow; nZ++)
	//	{
	//		for (int nX = 0; nX < TITLEINFO::SnowRow; nX++)
	//		{
	//			const D3DXVECTOR3 pos(
	//				TITLEINFO::SnowCenter.x + (nX - fHalf) * fSpace,
	//				TITLEINFO::SnowStartHeight + nLayer * fLayerSpace,
	//				TITLEINFO::SnowCenter.z + (nZ - fHalf) * fSpace);

	//			// 少しずつ傾けて自然に崩れるようにする
	//			const D3DXVECTOR3 rot(
	//				(rand() % 100 - 50) * 0.01f,
	//				(rand() % 628) * 0.01f,
	//				(rand() % 100 - 50) * 0.01f);

	//			// オブジェクト生成
	//			CGameObject* pSnow = ObjectXFactory::CreatePhysicsModel(pos, rot, INITSCALE, TITLEINFO::SnowModel, CRigidBodyComponent::MOTION_DYNAMIC);

	//			// コンポーネント取得
	//			CModelXComponent* pModel = nullptr;
	//			if (pSnow && pSnow->TryGetComponent(pModel))
	//			{
	//				pModel->SetInstancing(true);
	//			}
	//		}
	//	}
	//}
	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CTitle::Uninit(void)
{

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

	// プレイヤーの確認 
	CCharacterComponent* pCharacter = nullptr;
	if (m_pCharactor == nullptr || !m_pCharactor->TryGetComponent(pCharacter)) return;

	CMotionComponent* pMotion = nullptr;
	m_pCharactor->TryGetComponent(pMotion);

	CDebugproc::GetInstance()->Print("[PLAYER] 地面:%d 移動:%d 角度:%.2f モーション:%d\n",
		pCharacter->IsGround(), pCharacter->IsMove(), pCharacter->GetAngle(), pMotion ? pMotion->GetMotionType() : -1);
}
//=========================================================
// 描画処理
//=========================================================
void CTitle::Draw(void)
{

}