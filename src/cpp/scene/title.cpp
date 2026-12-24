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
// インクルードファイル
//*********************************************************
#include <cmath>
#include "Factory/object_2d_factory.h"
#include "component/transform_component.h"
#include "component/ui_anim_component.h"
#include "core/debugproc.h"
#include "core/input.h"
#include "core/manager.h"
#include "object/game_object.h"
#include "scene/battlepreparation.h"
#include "scene/fade.h"
#include "scene/load_list.h"
#include "scene/test.h"
#include "scene/game.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace TITLEINFO
{
	constexpr const char* BackTex = "Title/title_back.png";			// 背景
	constexpr const char* LogoTex = "Title/logo_test.png";			// ロゴ ( 仮 )
	constexpr const char* StreakTex = "Effect/effect_streak.png";	// 流れる光の線

	constexpr const char* StartTex = "Menu/button_start.png";		// 始めるボタン
	constexpr const char* ExitTex = "Menu/button_exit.png";			// 終わるボタン

	const D3DXVECTOR3 ScreenCenter = D3DXVECTOR3(640.0f, 360.0f, 0.0f);	// 画面の中心
	const D3DXVECTOR2 ScreenSize = D3DXVECTOR2(1280.0f, 720.0f);		// 画面の大きさ
	const D3DXVECTOR3 LogoPos = D3DXVECTOR3(640.0f, 240.0f, 0.0f);		// ロゴの位置
	const D3DXVECTOR2 LogoSize = D3DXVECTOR2(700.0f, 220.0f);			// ロゴの大きさ
	const D3DXVECTOR3 ButtonPos = D3DXVECTOR3(640.0f, 480.0f, 0.0f);	// 一番上のボタンの位置
	constexpr float ButtonSpace = 100.0f;								// ボタンの縦の間隔

	constexpr int LogoDelay = 40;		// ロゴが動き始めるまでの時間 ( 画面の黒が割れるのを待つ )
	constexpr int ButtonDelay = 70;		// 最初のボタンが滑り込むまでの時間
	constexpr int ButtonDelayAdd = 8;	// 次のボタンを遅らせる時間
}

//=========================================================
// コンストラクタ
//=========================================================
CTitle::CTitle() : CScene(CScene::MODE_TITLE),
m_menu()
{

}
//=========================================================
// デストラクタ
//=========================================================
CTitle::~CTitle()
{

}
//=========================================================
// 読み込みリストに書く
//=========================================================
void CTitle::SetupLoad(CLoadList& list)
{
	list.AddTexture(TITLEINFO::BackTex);
	list.AddTexture(TITLEINFO::LogoTex);
	list.AddTexture(TITLEINFO::StreakTex);
	list.AddTexture(TITLEINFO::StartTex);
	list.AddTexture(TITLEINFO::ExitTex);
	MenuButtonFactory::SetupLoad(list);
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CTitle::Init(void)
{
	// 2D は作った順に重なるので、後ろの物から作る
	CreateBack();
	CreateLogo();
	CreateButton();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CTitle::Uninit(void)
{
	// オブジェクトは CManager::SetScene がまとめて消すので、ここでは何もしない
}
//=========================================================
// 更新処理
//=========================================================
void CTitle::Update(void)
{
	CDebugproc::GetInstance()->Print("scene : [ TITLE ]\n");
	CDebugproc::GetInstance()->Print("[KEY] W・S / 上下:選ぶ ENTER:決定 F2:テストへ\n");

	m_menu.Update();

	// 開発用 : テストシーンへ
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard && pKeyboard->GetTrigger(DIK_F2))
	{
		CManager::GetInstance()->GetFade()->SetFade(std::make_unique<CGame>());
	}
}
//=========================================================
// 背景と、流れる光の線を作る
//=========================================================
void CTitle::CreateBack(void)
{
	Object2DFactory::CreatePolygon(TITLEINFO::ScreenCenter, TITLEINFO::ScreenSize, COLOR_WHITE, TITLEINFO::BackTex);

	// 流れる光の線1本の設定
	struct LineSetting
	{
		D3DXVECTOR2 center;	// 通る場所
		float fWidth;		// 太さ
		float fAlpha;		// 濃さ
		int nFrame;			// 端から端まで流れる時間 ( 線ごとに変えて、そろわないようにする )
	};
	const LineSetting aLine[] =
	{
		{ D3DXVECTOR2(980.0f, 560.0f), 10.0f, 0.8f, 170 },
		{ D3DXVECTOR2(180.0f, 60.0f), 8.0f, 0.6f, 230 },
		{ D3DXVECTOR2(260.0f, 130.0f), 5.0f, 0.5f, 290 },
	};

	// 斬撃と同じ、右上がり25度の向き
	const float fAngle = D3DXToRadian(-25.0f);
	const D3DXVECTOR2 dir(cosf(fAngle), sinf(fAngle));
	constexpr float MoveLength = 1300.0f;	// 中心から画面の外までの長さ

	for (const LineSetting& line : aLine)
	{
		CGameObject* pLine = Object2DFactory::CreatePolygon(D3DXVECTOR3(line.center.x, line.center.y, 0.0f),
			D3DXVECTOR2(600.0f, line.fWidth), D3DXCOLOR(0.45f, 0.8f, 1.0f, line.fAlpha), TITLEINFO::StreakTex);
		if (pLine == nullptr) continue;

		CTransformComponent* pTransform = nullptr;
		if (pLine->TryGetComponent(pTransform)) pTransform->QuaternionYawPitchRoll(D3DXVECTOR3(0.0f, 0.0f, fAngle));

		// 画面の外から外へ、ずっと流し続ける
		if (CUIPositionAnimComponent* pMove = pLine->AddComponent<CUIPositionAnimComponent>())
		{
			Tween::Setting setting;
			setting.nFrame = line.nFrame;
			setting.loop = Tween::LOOP_RESTART;
			pMove->PlayFromTo(line.center - dir * MoveLength, line.center + dir * MoveLength, setting);
		}
	}
}
//=========================================================
// ロゴを作る
//=========================================================
void CTitle::CreateLogo(void)
{
	CGameObject* pLogo = Object2DFactory::CreatePolygon(TITLEINFO::LogoPos, TITLEINFO::LogoSize, COLOR_WHITE, TITLEINFO::LogoTex);
	if (pLogo == nullptr) return;

	Tween::Setting setting;
	setting.nFrame = 40;
	setting.nDelay = TITLEINFO::LogoDelay;
	setting.ease = Tween::EASE_OUT_CUBIC;

	// 大きい所から縮みながら、だんだん見えてくる
	if (CUIScaleAnimComponent* pScale = pLogo->AddComponent<CUIScaleAnimComponent>())
	{
		pScale->PlayFromTo(D3DXVECTOR2(1.4f, 1.4f), D3DXVECTOR2(1.0f, 1.0f), setting);
	}
	if (CUIAlphaAnimComponent* pAlpha = pLogo->AddComponent<CUIAlphaAnimComponent>())
	{
		pAlpha->PlayFromTo(0.0f, 1.0f, setting);
	}
}
//=========================================================
// ボタンを作る
//=========================================================
void CTitle::CreateButton(void)
{
	MenuButtonFactory::Desc desc;

	// 始める
	desc.textTexName = TITLEINFO::StartTex;
	desc.nSlideDelay = TITLEINFO::ButtonDelay;
	m_menu.Add(TITLEINFO::ButtonPos, desc, []()
		{
			CManager::GetInstance()->GetFade()->SetFade(std::make_unique<CBattlePreparation>());
		});

	// 終わる
	desc.textTexName = TITLEINFO::ExitTex;
	desc.nSlideDelay = TITLEINFO::ButtonDelay + TITLEINFO::ButtonDelayAdd;
	m_menu.Add(TITLEINFO::ButtonPos + D3DXVECTOR3(0.0f, TITLEINFO::ButtonSpace, 0.0f), desc, []()
		{
			PostQuitMessage(0);
		});
}
//=========================================================
// 描画処理
//=========================================================
void CTitle::Draw(void)
{

}
