//=========================================================
//
// マネージャー処理 [ manager.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "scene/scene.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CRenderer;
class CCamera;
class CTexture;
class CModelManager;
class CMotionManager;
class CLight;
class CInputKeyboard;
class CJoyPad;
class CInputMouse;
class CFade;
class CPhysicsWorld;

//*********************************************************
// マネージャークラスを定義
//*********************************************************
class CManager final
{
public:

	HRESULT Init(HINSTANCE hInstance, HWND hWnd, BOOL bWindow);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	CRenderer* GetRenderer(void) const { return m_pRenderer.get(); }	// レンダラークラスの取得
	CCamera* GetCamera(void) const { return m_pCamera.get(); }			// カメラクラスの取得
	CTexture* GetTexture(void) const { return m_pTexture.get(); }		// テクスチャクラスの取得
	CModelManager* GetModelManager(void) const { return m_pModelManager.get(); }	// モデル管理クラスの取得
	CMotionManager* GetMotionManager(void) const { return m_pMotionManager.get(); }	// モーション管理クラスの取得
	CLight* GetLight(void) const { return m_pLight.get(); }				// ライトクラスの取得
	CInputKeyboard* GetInputKeyboard(void) const { return m_pInputKeyboard.get(); }	// キーボードの取得
	CJoyPad* GetJoyPad(void) const { return m_pJoyPad.get(); }						// ゲームパッドの取得
	CInputMouse* GetMouse(void) const { return m_pInputMouse.get(); }				// マウスの取得
	CScene* GetSceneRaw(void) const { return m_pScene.get(); }						// シーンの取得
	CFade* GetFade(void) const { return m_pFade.get(); }							// フェードの取得
	CPhysicsWorld* GetPhysicsWorld(void) const { return m_pPhysicsWorld.get(); }	// 物理世界の取得

	void SetScene(std::unique_ptr<CScene> pNewScene);	// 切り替えは基本CFade::SetFadeを使う
	CScene::MODE GetScene(void) const;

	void SetPause(bool isPause) { m_isPause = isPause; }	// ポーズの設定 ( 止めている間は PRIORITY_PAUSE のオブジェクトだけ動く )
	bool IsPause(void) const { return m_isPause; }			// ポーズ中か

public:
	static CManager* GetInstance(void);

private:

	CManager();
	~CManager();

	// コピー禁止
	CManager(const CManager&) = delete;
	CManager& operator=(const CManager&) = delete;

private:
	std::unique_ptr<CRenderer> m_pRenderer; // レンダラークラス
	std::unique_ptr<CCamera> m_pCamera;		// カメラクラス
	std::unique_ptr<CTexture> m_pTexture;	// テクスチャクラス
	std::unique_ptr<CModelManager> m_pModelManager;		// モデル管理クラス
	std::unique_ptr<CMotionManager> m_pMotionManager;	// モーション管理クラス
	std::unique_ptr<CLight> m_pLight;		// ライトクラス
	std::unique_ptr<CInputKeyboard> m_pInputKeyboard;	// キーボードクラス
	std::unique_ptr<CJoyPad> m_pJoyPad;					// ゲームパッドクラス
	std::unique_ptr<CInputMouse> m_pInputMouse;			// マウスクラス
	std::unique_ptr<CScene> m_pScene;					// 現在のシーン
	std::unique_ptr<CFade> m_pFade;						// フェードクラス
	std::unique_ptr<CPhysicsWorld> m_pPhysicsWorld;		// 物理世界
	bool m_isPause;										// ポーズ中か
};
