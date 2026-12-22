//=========================================================
//
// ポーズ画面処理 [ pause_menu.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/pause_menu.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "Factory/object_2d_factory.h"
#include "component/ui_anim_component.h"
#include "core/input.h"
#include "core/manager.h"
#include "object/game_object.h"
#include "scene/fade.h"
#include "scene/game.h"
#include "scene/load_list.h"
#include "scene/title.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace PAUSEINFO
{
	constexpr const char* LogoTex = "Menu/logo_pause.png";			// PAUSE の文字
	constexpr const char* ResumeTex = "Menu/button_resume.png";		// 続ける
	constexpr const char* RetryTex = "Menu/button_retry.png";		// やり直す
	constexpr const char* TitleTex = "Menu/button_to_title.png";	// タイトルへ

	const D3DXVECTOR3 ScreenCenter = D3DXVECTOR3(640.0f, 360.0f, 0.0f);	// 画面の中心
	const D3DXVECTOR2 ScreenSize = D3DXVECTOR2(1280.0f, 720.0f);		// 画面の大きさ
	const D3DXVECTOR3 LogoPos = D3DXVECTOR3(640.0f, 190.0f, 0.0f);		// 文字の位置
	const D3DXVECTOR2 LogoSize = D3DXVECTOR2(600.0f, 160.0f);			// 文字の大きさ
	const D3DXVECTOR3 ButtonPos = D3DXVECTOR3(640.0f, 370.0f, 0.0f);	// 一番上のボタンの位置

	constexpr float ButtonSpace = 100.0f;	// ボタンの縦の間隔
	constexpr float BackAlpha = 0.65f;		// 画面を暗くする濃さ
	constexpr int FadeFrame = 12;			// 暗くなる時間
	constexpr int SlideFrame = 18;			// ボタンが滑り込む時間
	constexpr int SlideDelayAdd = 4;		// 次のボタンを遅らせる時間
}

//=========================================================
// コンストラクタ
//=========================================================
CPauseMenu::CPauseMenu() : m_menu(),
m_pBack(nullptr),
m_pLogo(nullptr),
m_isOpen(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CPauseMenu::~CPauseMenu()
{

}
//=========================================================
// 使う画像を読み込みリストに書く
//=========================================================
void CPauseMenu::SetupLoad(CLoadList& list)
{
	list.AddTexture(PAUSEINFO::LogoTex);
	list.AddTexture(PAUSEINFO::ResumeTex);
	list.AddTexture(PAUSEINFO::RetryTex);
	list.AddTexture(PAUSEINFO::TitleTex);
	MenuButtonFactory::SetupLoad(list);
}
//=========================================================
// 更新処理
//=========================================================
bool CPauseMenu::Update(void)
{
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	CFade* pFade = CManager::GetInstance()->GetFade();
	if (pKeyboard == nullptr || pFade == nullptr) return m_isOpen;

	// P キーで開く・閉じる ( 画面が切り替わっている間は受け付けない )
	if (pKeyboard->GetTrigger(DIK_P) && pFade->GetFade() == CFade::FADE_NONE)
	{
		if (m_isOpen) Close();
		else Open();
		return true;
	}

	if (!m_isOpen) return false;

	m_menu.Update();
	return true;
}
//=========================================================
// 開いてゲームを止める
//=========================================================
void CPauseMenu::Open(void)
{
	if (m_isOpen) return;

	m_isOpen = true;
	CManager::GetInstance()->SetPause(true);

	// 2D は作った順に重なるので、後ろの物から作る
	CreateBack();
	CreateButton();
}
//=========================================================
// 閉じてゲームを続ける
//=========================================================
void CPauseMenu::Close(void)
{
	if (!m_isOpen) return;

	m_isOpen = false;
	CManager::GetInstance()->SetPause(false);

	// 作った物を消す
	m_menu.Release();
	if (m_pBack) m_pBack->SetDeath();
	if (m_pLogo) m_pLogo->SetDeath();
	m_pBack = nullptr;
	m_pLogo = nullptr;
}
//=========================================================
// 暗くする幕とロゴを作る
//=========================================================
void CPauseMenu::CreateBack(void)
{
	// 止まっている間も動かしたいので、描画番号は PRIORITY_PAUSE にする
	const D3DXCOLOR backCol(0.0f, 0.01f, 0.03f, 0.0f);
	m_pBack = Object2DFactory::CreatePolygon(PAUSEINFO::ScreenCenter, PAUSEINFO::ScreenSize, backCol, nullptr, CGameObject::PRIORITY_PAUSE);
	if (m_pBack)
	{
		if (CUIAlphaAnimComponent* pAlpha = m_pBack->AddComponent<CUIAlphaAnimComponent>())
		{
			pAlpha->PlayFromTo(0.0f, PAUSEINFO::BackAlpha, PAUSEINFO::FadeFrame, Tween::EASE_OUT_QUAD);
		}
	}

	// 文字は大きい所から縮みながら出てくる
	m_pLogo = Object2DFactory::CreatePolygon(PAUSEINFO::LogoPos, PAUSEINFO::LogoSize, COLOR_WHITE, PAUSEINFO::LogoTex, CGameObject::PRIORITY_PAUSE);
	if (m_pLogo == nullptr) return;

	if (CUIAlphaAnimComponent* pAlpha = m_pLogo->AddComponent<CUIAlphaAnimComponent>())
	{
		pAlpha->PlayFromTo(0.0f, 1.0f, PAUSEINFO::FadeFrame, Tween::EASE_OUT_QUAD);
	}
	if (CUIScaleAnimComponent* pScale = m_pLogo->AddComponent<CUIScaleAnimComponent>())
	{
		pScale->PlayFromTo(D3DXVECTOR2(1.3f, 1.3f), D3DXVECTOR2(1.0f, 1.0f), PAUSEINFO::SlideFrame, Tween::EASE_OUT_CUBIC);
	}
}
//=========================================================
// ボタンを作る
//=========================================================
void CPauseMenu::CreateButton(void)
{
	// 上から並べる
	int nCnt = 0;
	auto Add = [this, &nCnt](const char* pTexName, const std::function<void()>& onDecide)
	{
		MenuButtonFactory::Desc desc;
		desc.textTexName = pTexName;
		desc.priority = CGameObject::PRIORITY_PAUSE;
		desc.nSlideFrame = PAUSEINFO::SlideFrame;
		desc.nSlideDelay = PAUSEINFO::SlideDelayAdd * nCnt;

		m_menu.Add(PAUSEINFO::ButtonPos + D3DXVECTOR3(0.0f, PAUSEINFO::ButtonSpace * nCnt, 0.0f), desc, onDecide);
		nCnt++;
	};

	// 続ける
	Add(PAUSEINFO::ResumeTex, [this]() { Close(); });

	// やり直す・タイトルへ ( 閉じる演出の間もゲームは止めておく。シーンが変わると CManager が戻す )
	Add(PAUSEINFO::RetryTex, []() { CManager::GetInstance()->GetFade()->SetFade(std::make_unique<CGame>()); });
	Add(PAUSEINFO::TitleTex, []() { CManager::GetInstance()->GetFade()->SetFade(std::make_unique<CTitle>()); });
}
