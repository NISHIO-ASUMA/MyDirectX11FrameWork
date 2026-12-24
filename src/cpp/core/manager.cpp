//=========================================================
//
// マネージャー処理 [ manager.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/manager.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/renderer.h"
#include "object/object_manager.h"
#include "core/camera.h"
#include "core/texture.h"
#include "manager/model_manager.h"
#include "manager/motion_manager.h"
#include "core/light.h"
#include "core/input.h"
#include "scene/title.h"
#include "scene/fade.h"
#include "core/debugproc.h"
#include "physics/physics_world.h"
#include "physics/physics_debug_renderer.h"
#include "core/instancing_renderer.h"
#include "core/blur_renderer.h"
#include "core/screen_effect_renderer.h"
#include "core/ghost_renderer.h"
#include "utility/profiler.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace MANAGERINFO
{
	const D3DXVECTOR3 Gravity = D3DXVECTOR3(0.0f, -980.0f, 0.0f);	// 物理世界の重力
}

//=========================================================
// コンストラクタ
//=========================================================
CManager::CManager() : m_pRenderer(nullptr),
m_pCamera(nullptr),
m_pTexture(nullptr),
m_pModelManager(nullptr),
m_pMotionManager(nullptr),
m_pLight(nullptr),
m_pInputKeyboard(nullptr),
m_pJoyPad(nullptr),
m_pInputMouse(nullptr),
m_pScene(nullptr),
m_pFade(nullptr),
m_pPhysicsWorld(nullptr),
m_isPause(false),
m_nSlowTime(0),
m_nSlowFade(0),
m_fSlowRate(1.0f),
m_fSlowStep(0.0f)
{

}
//=========================================================
// デストラクタ
//=========================================================
CManager::~CManager()
{

}
//=========================================================
// インスタンスの取得
//=========================================================
CManager* CManager::GetInstance(void)
{
	static CManager Instance;
	return &Instance;
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CManager::Init(HINSTANCE hInstance, HWND hWnd, BOOL bWindow)
{
	// レンダラークラスの生成
	m_pRenderer = std::make_unique<CRenderer>();
	if (FAILED(m_pRenderer->Init(hWnd, bWindow)))
	{
		return E_FAIL;
	}

	// キーボードの生成
	m_pInputKeyboard = std::make_unique<CInputKeyboard>();
	if (FAILED(m_pInputKeyboard->Init(hInstance, hWnd)))
	{
		return E_FAIL;
	}

	// ゲームパッドの生成
	m_pJoyPad = std::make_unique<CJoyPad>();
	if (FAILED(m_pJoyPad->Init(hInstance, hWnd)))
	{
		return E_FAIL;
	}

	// マウスの生成
	m_pInputMouse = std::make_unique<CInputMouse>();
	if (FAILED(m_pInputMouse->Init(hInstance, hWnd)))
	{
		return E_FAIL;
	}

	// カメラクラスの生成
	m_pCamera = std::make_unique<CCamera>();
	if (FAILED(m_pCamera->Init(m_pRenderer->GetDevice())))
	{
		return E_FAIL;
	}

	// ライトクラスの生成
	m_pLight = std::make_unique<CLight>();
	if (FAILED(m_pLight->Init(m_pRenderer->GetDevice())))
	{
		return E_FAIL;
	}

	// テクスチャクラスの生成
	m_pTexture = std::make_unique<CTexture>();
	if (FAILED(m_pTexture->Init(m_pRenderer->GetDevice())))
	{
		return E_FAIL;
	}

	// モデル管理クラスの生成
	m_pModelManager = std::make_unique<CModelManager>();
	if (FAILED(m_pModelManager->Init(m_pRenderer->GetDevice())))
	{
		return E_FAIL;
	}

	// モーション管理クラスの生成
	m_pMotionManager = std::make_unique<CMotionManager>();
	if (FAILED(m_pMotionManager->Init()))
	{
		return E_FAIL;
	}

	// 物理世界の生成
	m_pPhysicsWorld = std::make_unique<CPhysicsWorld>();
	if (FAILED(m_pPhysicsWorld->Init(MANAGERINFO::Gravity)))
	{
		return E_FAIL;
	}

	// デバッグ表示の初期化
	if (FAILED(CDebugproc::GetInstance()->Init(m_pRenderer->GetSwapChain())))
	{
		return E_FAIL;
	}

	// 物理のデバッグ描画の初期化
	if (FAILED(CPhysicsDebugRenderer::GetInstance()->Init(m_pRenderer->GetDevice())))
	{
		return E_FAIL;
	}

	// インスタンシング描画の初期化
	if (FAILED(CInstancingRenderer::GetInstance()->Init(m_pRenderer->GetDevice())))
	{
		return E_FAIL;
	}

	// 画面のブラーの初期化
	if (FAILED(CBlurRenderer::GetInstance()->Init(m_pRenderer.get())))
	{
		return E_FAIL;
	}

	// 画面全体の演出の初期化
	if (FAILED(CScreenEffectRenderer::GetInstance()->Init(m_pRenderer.get())))
		return E_FAIL;

	// 光るモデルの描画の初期化
	if (FAILED(CGhostRenderer::GetInstance()->Init(m_pRenderer->GetDevice())))
	{
		return E_FAIL;
	}

	// フェードクラスの生成
	m_pFade = std::make_unique<CFade>();
	if (FAILED(m_pFade->Init(m_pRenderer->GetDevice())))
	{
		return E_FAIL;
	}

	// 最初のシーンをセット
	m_pFade->SetFade(std::make_unique<CTitle>());

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CManager::Uninit(void)
{
	// デバッグ表示の破棄
	CDebugproc::GetInstance()->Uninit();

	// 物理のデバッグ描画の破棄
	CPhysicsDebugRenderer::GetInstance()->Uninit();

	// インスタンシング描画の破棄
	CInstancingRenderer::GetInstance()->Uninit();

	// 画面のブラーの破棄
	CBlurRenderer::GetInstance()->Uninit();

	// 画面全体の演出の破棄
	CScreenEffectRenderer::GetInstance()->Uninit();

	// 光るモデルの描画の破棄
	CGhostRenderer::GetInstance()->Uninit();

	// シーンの破棄
	if (m_pScene)
	{
		m_pScene->Uninit();
		m_pScene.reset();
	}

	// 全オブジェクトの破棄
	CObjectManager::GetInstance()->Uninit();

	// フェードの破棄
	if (m_pFade)
	{
		m_pFade->Uninit();
		m_pFade.reset();
	}

	// 物理世界の破棄
	if (m_pPhysicsWorld)
	{
		m_pPhysicsWorld->Uninit();
		m_pPhysicsWorld.reset();
	}

	// モーション管理クラスの破棄
	if (m_pMotionManager)
	{
		m_pMotionManager->Uninit();
		m_pMotionManager.reset();
	}

	// モデル管理クラスの破棄
	if (m_pModelManager)
	{
		m_pModelManager->Uninit();
		m_pModelManager.reset();
	}

	// テクスチャクラスの破棄
	if (m_pTexture)
	{
		m_pTexture->Uninit();
		m_pTexture.reset();
	}

	// ライトクラスの破棄
	if (m_pLight)
	{
		m_pLight->Uninit();
		m_pLight.reset();
	}

	// カメラクラスの破棄
	if (m_pCamera)
	{
		m_pCamera->Uninit();
		m_pCamera.reset();
	}

	// 入力の破棄
	if (m_pInputMouse)
	{
		m_pInputMouse->Uninit();
		m_pInputMouse.reset();
	}

	if (m_pJoyPad)
	{
		m_pJoyPad->Uninit();
		m_pJoyPad.reset();
	}

	if (m_pInputKeyboard)
	{
		m_pInputKeyboard->Uninit();
		m_pInputKeyboard.reset();
	}

	// レンダラーの破棄
	if (m_pRenderer)
	{
		m_pRenderer->Uninit();
		m_pRenderer.reset();
	}

}
//=========================================================
// 更新処理
//=========================================================
void CManager::Update(void)
{
	// 処理時間の区切り
	CProfiler::GetInstance()->NewFrame();

	// 入力の更新
	if (m_pInputKeyboard)
		m_pInputKeyboard->Update();

	if (m_pJoyPad)
	{
		m_pJoyPad->Update();
		//m_pJoyPad->UpdateVibration();
	}

	if (m_pInputMouse)
		m_pInputMouse->Update();

	// デバッグ表示の更新
	CDebugproc::GetInstance()->Update();

	// 物理のデバッグ描画の更新
	CPhysicsDebugRenderer::GetInstance()->Update();

	// カメラクラスの更新 ( ポーズ中は止める )
	if (m_pCamera && !m_isPause)
		m_pCamera->Update();

	// ライトクラスの更新
	if (m_pLight)
		m_pLight->Update();

	// フェードの更新
	if (m_pFade)
		m_pFade->Update();

	// ロード画面の間は、後ろに隠れているシーンを止める ( 見えないのに動いたり、キーに反応したりしないように )
	if (m_pFade && m_pFade->IsLoading()) return;

	// シーンの更新
	if (m_pScene)
	{
		CProfiler::CScope scope("シーン更新");
		m_pScene->Update();
	}

	// ポーズ中は、ポーズ画面のオブジェクトだけ動かして終わる
	if (m_isPause)
	{
		CObjectManager::GetInstance()->Update(CGameObject::PRIORITY_PAUSE, CGameObject::PRIORITY_MAX);
		return;
	}

	// 時間を遅くしている間は、何フレームかに1回だけゲームを動かす
	const bool isStep = UpdateSlow();

	// 物理世界の更新
	if (m_pPhysicsWorld && isStep)
	{
		CProfiler::CScope scope("物理");
		m_pPhysicsWorld->Update();
	}

	// レンダラーの更新 ( 全オブジェクトの更新 )
	if (m_pRenderer)
	{
		CProfiler::CScope scope("オブジェクト更新");
		if (isStep) m_pRenderer->Update();

		// 遅くしている間は、次に動くまでの途中の見た目にする ( 何フレームかに1回しか動かなくても、なめらかに見える )
		if (IsSlow()) CObjectManager::GetInstance()->UpdateSlow(m_fSlowStep);

		// 動かさないフレームも、エフェクトと UI だけは普通の速さで動かす
		if (!isStep) CObjectManager::GetInstance()->Update(CGameObject::PRIORITY_EFFECT, CGameObject::PRIORITY_MAX);
	}

	// 処理時間と剛体の数を表示
	CProfiler::GetInstance()->Print();

	if (m_pPhysicsWorld && m_pPhysicsWorld->GetPhysicsSystem())
	{
		const JPH::PhysicsSystem* pSystem = m_pPhysicsWorld->GetPhysicsSystem();
		CDebugproc::GetInstance()->Print("[PHYSICS] 剛体:%u 起きている:%u\n",
			pSystem->GetNumBodies(), pSystem->GetNumActiveBodies(JPH::EBodyType::RigidBody));
	}
}
//=========================================================
// 時間を遅くする
//=========================================================
void CManager::StartSlow(int nFrame, float fRate, int nFadeFrame)
{
	m_nSlowTime = nFrame;
	m_nSlowFade = nFadeFrame;
	m_fSlowRate = std::clamp(fRate, 0.0f, 1.0f);
	m_fSlowStep = 0.0f;
}
//=========================================================
// このフレームでゲームを動かすか
//=========================================================
bool CManager::UpdateSlow(void)
{
	if (m_nSlowTime <= 0) return true;

	// 終わりの方は、だんだん普通の速さへ戻す
	float fRate = m_fSlowRate;
	if (m_nSlowTime < m_nSlowFade)
	{
		fRate += (1.0f - m_fSlowRate) * (1.0f - static_cast<float>(m_nSlowTime) / m_nSlowFade);
	}
	m_nSlowTime--;

	// 時間の速さをためていき、1フレーム分たまったら動かす
	m_fSlowStep += fRate;
	if (m_fSlowStep < 1.0f) return false;

	m_fSlowStep -= 1.0f;
	return true;
}
//=========================================================
// 描画処理
//=========================================================
void CManager::Draw(void)
{
	// レンダラーの描画
	if (m_pRenderer)
		m_pRenderer->Draw();
}
//=========================================================
// シーンの切り替え
//=========================================================
void CManager::SetScene(std::unique_ptr<CScene> pNewScene)
{
	// ポーズしたままシーンが変わっても、次のシーンは動くようにする
	m_isPause = false;
	m_nSlowTime = 0;

	// 今のシーンを破棄
	if (m_pScene)
	{
		m_pScene->Uninit();
		m_pScene.reset();
	}

	// 前のシーンのオブジェクトを全て破棄
	CObjectManager::GetInstance()->Uninit();

	if (!pNewScene) return;

	// 新しいシーンの初期化
	if (FAILED(pNewScene->Init()))
	{
		MessageBox(GetActiveWindow(), TEXT("シーンの初期化に失敗しました"), TEXT("エラー"), MB_OK);
		return;
	}

	m_pScene = std::move(pNewScene);
}
//=========================================================
// 現在のシーンの取得
//=========================================================
CScene::MODE CManager::GetScene(void) const
{
	if (m_pScene)
		return m_pScene->GetScene();

	return CScene::MODE_NONE;
}
