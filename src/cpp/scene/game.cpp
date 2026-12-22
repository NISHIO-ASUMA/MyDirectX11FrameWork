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
#include "Factory/object_x_factory.h"
#include "component/model_anim_component.h"
#include "core/camera.h"
#include "core/debugproc.h"
#include "core/input.h"
#include "core/manager.h"
#include "scene/fade.h"
#include "scene/load_list.h"
#include "scene/title.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace GAMEINFO
{
	constexpr const char* DoorModel = "MapObject/Door.x";	// 遷移の確認用のモデル
	constexpr int SpinFrame = 180;							// モデルが1周する時間 ( フレーム数 )
	constexpr float CameraDistance = 180.0f;				// カメラの距離
	const D3DXVECTOR3 CameraRot = D3DXVECTOR3(1.75f, 0.0f, 0.0f);	// カメラの角度 ( 少し上から見下ろす )
}

//=========================================================
// コンストラクタ
//=========================================================
CGame::CGame() : CScene(CScene::MODE_GAME)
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
	list.AddModel(GAMEINFO::DoorModel);
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CGame::Init(void)
{
	// 遷移の確認用のモデルを1つだけ置く
	CGameObject* pDoor = ObjectXFactory::CreateNormalModel(VECTOR3_NULL, VECTOR3_NULL, INITSCALE, GAMEINFO::DoorModel);
	if (pDoor == nullptr) return E_FAIL;

	// ずっと回す ( シーンが動いているか見て分かるように )
	if (CModelRotationAnimComponent* pSpin = pDoor->AddComponent<CModelRotationAnimComponent>())
	{
		Tween::Setting setting;
		setting.nFrame = GAMEINFO::SpinFrame;
		setting.loop = Tween::LOOP_RESTART;
		pSpin->PlayBy(D3DXVECTOR3(0.0f, D3DX_PI * 2.0f, 0.0f), setting);
	}

	// カメラは前のシーンの位置が残っているので、モデルの前に置き直す
	if (CCamera* pCamera = CManager::GetInstance()->GetCamera())
	{
		pCamera->SetFreeMode(false);
		pCamera->SetRot(GAMEINFO::CameraRot);
		pCamera->SetDistance(GAMEINFO::CameraDistance);
		pCamera->SetPosR(VECTOR3_NULL);
		pCamera->SetPosV(CCameraSystemBase::CalcPosV(VECTOR3_NULL, GAMEINFO::CameraRot, GAMEINFO::CameraDistance));
	}

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CGame::Uninit(void)
{
	// オブジェクトは CManager::SetScene がまとめて消すので、ここでは何もしない
}
//=========================================================
// 更新処理
//=========================================================
void CGame::Update(void)
{
	CDebugproc::GetInstance()->Print("scene : [ GAME ]\n");
	CDebugproc::GetInstance()->Print("[FADE] F8:タイトルへ\n");

	// 画面切り替えの確認 ( F8 : タイトルへ戻る )
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard && pKeyboard->GetTrigger(DIK_F8))
	{
		CManager::GetInstance()->GetFade()->SetFade(std::make_unique<CTitle>());
	}
}
//=========================================================
// 描画処理
//=========================================================
void CGame::Draw(void)
{

}
