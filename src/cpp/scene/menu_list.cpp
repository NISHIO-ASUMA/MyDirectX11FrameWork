//=========================================================
//
// メニューの選択処理 [ menu_list.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/menu_list.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/input.h"
#include "core/manager.h"
#include "object/game_object.h"
#include "scene/fade.h"

//=========================================================
// コンストラクタ
//=========================================================
CMenuList::CMenuList() : m_aItem(),
m_nSelect(0)
{

}
//=========================================================
// デストラクタ
//=========================================================
CMenuList::~CMenuList()
{

}
//=========================================================
// ボタンを足す
//=========================================================
void CMenuList::Add(const D3DXVECTOR3& pos, MenuButtonFactory::Desc desc, const std::function<void()>& onDecide)
{
	const int nIdx = static_cast<int>(m_aItem.size());

	// マウスが乗ったら選ぶ、クリックしたら決める
	desc.onEnter = [this, nIdx]() { SetSelect(nIdx); };
	desc.onClick = [this, nIdx]() { SetSelect(nIdx); Decide(); };

	m_aItem.push_back({ MenuButtonFactory::Create(pos, desc), onDecide });

	// 最初のボタンを選んだ見た目にする
	if (nIdx == m_nSelect) MenuButtonFactory::SetSelect(m_aItem[nIdx].button, true);
}
//=========================================================
// キーで選ぶ・決める
//=========================================================
void CMenuList::Update(void)
{
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	const int nNum = static_cast<int>(m_aItem.size());
	if (pKeyboard == nullptr || nNum == 0) return;

	// 上下で選ぶ ( 端まで行ったら反対側へ回る )
	if (pKeyboard->GetTrigger(DIK_UP) || pKeyboard->GetTrigger(DIK_W)) SetSelect((m_nSelect + nNum - 1) % nNum);
	if (pKeyboard->GetTrigger(DIK_DOWN) || pKeyboard->GetTrigger(DIK_S)) SetSelect((m_nSelect + 1) % nNum);

	if (pKeyboard->GetTrigger(DIK_RETURN)) Decide();
}
//=========================================================
// 選んでいるボタンを変える
//=========================================================
void CMenuList::SetSelect(int nSelect)
{
	if (nSelect == m_nSelect || nSelect < 0 || nSelect >= static_cast<int>(m_aItem.size())) return;

	// 前のボタンを戻して、新しいボタンを光らせる
	MenuButtonFactory::SetSelect(m_aItem[m_nSelect].button, false);
	MenuButtonFactory::SetSelect(m_aItem[nSelect].button, true);
	m_nSelect = nSelect;
}
//=========================================================
// 選んでいるボタンの処理をする
//=========================================================
void CMenuList::Decide(void)
{
	if (m_nSelect >= static_cast<int>(m_aItem.size())) return;

	// 画面が切り替わっている間は受け付けない
	CFade* pFade = CManager::GetInstance()->GetFade();
	if (pFade == nullptr || pFade->GetFade() != CFade::FADE_NONE) return;

	// 処理の中で Release されてもいいように、コピーしてから呼ぶ
	const std::function<void()> func = m_aItem[m_nSelect].onDecide;
	if (func) func();
}
//=========================================================
// ボタンを全部消す
//=========================================================
void CMenuList::Release(void)
{
	for (const ITEM& item : m_aItem)
	{
		if (item.button.pFrame) item.button.pFrame->SetDeath();
		if (item.button.pFill) item.button.pFill->SetDeath();
		if (item.button.pText) item.button.pText->SetDeath();
	}

	m_aItem.clear();
	m_nSelect = 0;
}
