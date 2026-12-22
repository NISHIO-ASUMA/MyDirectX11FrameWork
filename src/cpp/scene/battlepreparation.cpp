//=========================================================
//
// 戦闘準備シーン処理 [ battlepreparation.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/battlepreparation.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/transform_component.h"
#include "core/debugproc.h"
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
namespace BATTLEPREPARATIONINFO
{
	constexpr const char* MotionFile = "data/MOTION/motionSamurai.txt";	// 映すキャラクター
	constexpr const char* BackTex = "BattlePreparation/panel_back_samurai.png";	// パネルの後ろの大きい文字 ( 仮 )
	constexpr const char* NameTex = "BattlePreparation/name_samurai.png";	// 名前 ( 仮 )
	constexpr const char* SortieTex = "Menu/button_sortie.png";			// 出撃ボタン
	constexpr const char* BackButtonTex = "Menu/button_back.png";		// 戻るボタン
	constexpr int SlideDelay = 70;										// パネルが滑り込み始めるまで待つ時間
	constexpr float RotSpeed = 0.04f;									// キャラクターを回す速さ

	const D3DXVECTOR3 PanelPos = D3DXVECTOR3(640.0f, 360.0f, 0.0f);		// パネルの中心
	const D3DXVECTOR2 PanelSize = D3DXVECTOR2(500.0f, 620.0f);			// パネルの大きさ

	const D3DXVECTOR2 NameOffset = D3DXVECTOR2(-50.0f, 254.0f);	// パネルの中心から見た名前の位置
	const D3DXVECTOR2 NameSize = D3DXVECTOR2(320.0f, 72.0f);			// 名前の画像の大きさ

	const D3DXVECTOR3 SortiePos = D3DXVECTOR3(1070.0f, 570.0f, 0.0f);	// 出撃ボタンの位置
	const D3DXVECTOR3 BackPos = D3DXVECTOR3(170.0f, 650.0f, 0.0f);		// 戻るボタンの位置

	const D3DXVECTOR3 CameraPosV = D3DXVECTOR3(0.0f, 54.0f, -155.0f);	// 映すカメラの位置
	const D3DXVECTOR3 CameraPosR = D3DXVECTOR3(0.0f, 48.0f, 0.0f);		// 映すカメラが見る場所
}

//=========================================================
// コンストラクタ
//=========================================================
CBattlePreparation::CBattlePreparation() : CScene(CScene::MODE_BATTLEPREPARATION),
m_menu(),
m_panel(),
m_isSelect(true),
m_fAngle(0.0f)
{

}
//=========================================================
// デストラクタ
//=========================================================
CBattlePreparation::~CBattlePreparation()
{

}
//=========================================================
// 読み込みリストに書く
//=========================================================
void CBattlePreparation::SetupLoad(CLoadList& list)
{
	CharacterPanelFactory::SetupLoad(list, MakePanelDesc());
	MenuButtonFactory::SetupLoad(list);
	list.AddTexture(BATTLEPREPARATIONINFO::SortieTex);
	list.AddTexture(BATTLEPREPARATIONINFO::BackButtonTex);
}
//=========================================================
// パネルの設定を作る ( 読み込みと生成で同じ設定を使う )
//=========================================================
CharacterPanelFactory::Desc CBattlePreparation::MakePanelDesc(void) const
{
	CharacterPanelFactory::Desc desc;
	desc.motionFile = BATTLEPREPARATIONINFO::MotionFile;
	desc.size = BATTLEPREPARATIONINFO::PanelSize;

	// パネルの後ろの大きい文字
	desc.panel.backTexName = BATTLEPREPARATIONINFO::BackTex;

	// 映すカメラ ( ひざから上が大きく映る )
	desc.view.posV = BATTLEPREPARATIONINFO::CameraPosV;
	desc.view.posR = BATTLEPREPARATIONINFO::CameraPosR;

	// 名前
	desc.nameTexName = BATTLEPREPARATIONINFO::NameTex;
	desc.nameOffset = BATTLEPREPARATIONINFO::NameOffset;
	desc.nameSize = BATTLEPREPARATIONINFO::NameSize;

	// 画面切り替えの黒が割れてから滑り込むように、少し待つ
	desc.nSlideDelay = BATTLEPREPARATIONINFO::SlideDelay;

	return desc;
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CBattlePreparation::Init(void)
{
	// キャラクターパネル ( 並べる時は、位置を変えてもう1つ作る )
	m_panel = CharacterPanelFactory::Create(BATTLEPREPARATIONINFO::PanelPos, MakePanelDesc());
	if (m_panel.pPanel == nullptr) return E_FAIL;

	CreateButton();

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CBattlePreparation::Uninit(void)
{
	// オブジェクトは CManager::SetScene がまとめて消すので、ここでは何もしない
}
//=========================================================
// 更新処理
//=========================================================
void CBattlePreparation::Update(void)
{
	CDebugproc::GetInstance()->Print("scene : [ BATTLE PREPARATION ]\n");
	CDebugproc::GetInstance()->Print("[KEY] W・S / 上下:選ぶ ENTER:決定\n");
	CDebugproc::GetInstance()->Print("[MODEL VIEW] 左右キー:キャラクターを回す SPACE:選ぶ・外す\n");

	m_menu.Update();

	// キャラクターを回す
	RotateCharactor();

	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();

	// 選ぶ・外すの確認
	if (pKeyboard && pKeyboard->GetTrigger(DIK_SPACE))
	{
		m_isSelect = !m_isSelect;
		CharacterPanelFactory::SetSelect(m_panel, m_isSelect);
	}
}
//=========================================================
// 出撃・戻るボタンを作る
//=========================================================
void CBattlePreparation::CreateButton(void)
{
	MenuButtonFactory::Desc desc;
	desc.nSlideDelay = BATTLEPREPARATIONINFO::SlideDelay + 20;

	// 出撃 ( 右から滑り込む )
	desc.textTexName = BATTLEPREPARATIONINFO::SortieTex;
	desc.slideOffset = D3DXVECTOR2(500.0f, 0.0f);
	m_menu.Add(BATTLEPREPARATIONINFO::SortiePos, desc, []()
	{
		CManager::GetInstance()->GetFade()->SetFade(std::make_unique<CGame>());
	});

	// 戻る ( 左から滑り込む。少し小さくする )
	desc.textTexName = BATTLEPREPARATIONINFO::BackButtonTex;
	desc.slideOffset = D3DXVECTOR2(-500.0f, 0.0f);
	desc.size = D3DXVECTOR2(300.0f, 73.0f);
	desc.hitSize = D3DXVECTOR2(270.0f, 57.0f);
	m_menu.Add(BATTLEPREPARATIONINFO::BackPos, desc, []()
	{
		CManager::GetInstance()->GetFade()->SetFade(std::make_unique<CTitle>());
	});
}
//=========================================================
// 左右キーでキャラクターを回す
//=========================================================
void CBattlePreparation::RotateCharactor(void)
{
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	CTransformComponent* pTransform = nullptr;
	if (pKeyboard == nullptr || m_panel.pCharactor == nullptr || !m_panel.pCharactor->TryGetComponent(pTransform)) return;

	if (pKeyboard->GetPress(DIK_LEFT)) m_fAngle += BATTLEPREPARATIONINFO::RotSpeed;
	if (pKeyboard->GetPress(DIK_RIGHT)) m_fAngle -= BATTLEPREPARATIONINFO::RotSpeed;

	pTransform->QuaternionYawPitchRoll(D3DXVECTOR3(0.0f, m_fAngle, 0.0f));
}
//=========================================================
// 描画処理
//=========================================================
void CBattlePreparation::Draw(void)
{

}
