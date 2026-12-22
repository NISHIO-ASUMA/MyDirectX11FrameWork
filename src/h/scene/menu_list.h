//=========================================================
//
// メニューの選択処理 [ menu_list.h ]
// Author : Asuma Nishio
//
// NOTE : ボタンを並べて「選ぶ・決める」をまとめて行う
//        キーは W・S / 上下で選んで ENTER で決定。マウスは乗せて選んでクリックで決定
//        使い方 : Add でボタンを足す → 毎フレーム Update を呼ぶ
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <functional>
#include <vector>
#include "Factory/menu_button_factory.h"

//*********************************************************
// メニューの選択クラスを定義
//*********************************************************
class CMenuList final
{
public:

	CMenuList();
	~CMenuList();

	// コピー禁止 ( ボタンがこのクラスを覚えているため )
	CMenuList(const CMenuList&) = delete;
	CMenuList& operator=(const CMenuList&) = delete;

	/// <summary>
	/// ボタンを足す ( 最初に足した物が選ばれた状態になる )
	/// </summary>
	/// <param name="pos">ボタンの中心</param>
	/// <param name="desc">ボタンの設定 ( マウスの処理はこのクラスが入れる )</param>
	/// <param name="onDecide">決めた時の処理</param>
	void Add(const D3DXVECTOR3& pos, MenuButtonFactory::Desc desc, const std::function<void()>& onDecide);

	void Update(void);				// キーで選ぶ・決める
	void SetSelect(int nSelect);	// 選んでいるボタンを変える
	void Decide(void);				// 選んでいるボタンの処理をする ( 画面が切り替わっている間は何もしない )
	void Release(void);				// ボタンを全部消す

	int GetSelect(void) const { return m_nSelect; }	// 選んでいるボタンの番号の取得

private:

	//**********************
	// ボタン1つ
	//**********************
	struct ITEM
	{
		MenuButtonFactory::BUTTON button;	// ボタン
		std::function<void()> onDecide;		// 決めた時の処理
	};

	std::vector<ITEM> m_aItem;	// ボタンの一覧
	int m_nSelect;				// 選んでいるボタンの番号
};
