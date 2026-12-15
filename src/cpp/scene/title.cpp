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

//=========================================================
// コンストラクタ
//=========================================================
CTitle::CTitle() : CScene(CScene::MODE_TITLE)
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
	ObjectXFactory::CreatePhysicsModel(D3DXVECTOR3(0.0f, 200.0f, 0.0f), D3DXVECTOR3(0.4f, 0.0f, 0.6f), INITSCALE, "MapObject/Door.x");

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
}
//=========================================================
// 描画処理
//=========================================================
void CTitle::Draw(void)
{

}
