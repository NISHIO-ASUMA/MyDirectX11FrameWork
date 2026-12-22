//=========================================================
//
// メニューボタンのファクトリー [ menu_button_factory.h ]
// Author : Asuma Nishio
//
// NOTE : 斜めの光る枠のボタンを作る
//        「枠 → 中の光 → 文字」の3枚を重ねていて、中の光と文字は枠の子なので一緒に動く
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
#include <string>
#include "object/game_object.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CLoadList;

//*********************************************************
// ファクトリー空間定義
//*********************************************************
namespace MenuButtonFactory
{
	//*************************
	// ボタンの設定
	//*************************
	struct Desc
	{
		std::string textTexName;								// 文字の画像 ( ボタンと同じ大きさで描く )
		D3DXVECTOR2 size = D3DXVECTOR2(380.0f, 92.0f);			// ボタンの大きさ
		D3DXVECTOR2 hitSize = D3DXVECTOR2(340.0f, 72.0f);		// マウスが当たる大きさ

		D3DXVECTOR2 slideOffset = D3DXVECTOR2(-900.0f, 0.0f);	// 滑り込む前にいる場所 ( 止まる位置からのずれ )
		int nSlideFrame = 35;									// 滑り込む時間 ( 0 で最初から止まった位置に出す )
		int nSlideDelay = 0;									// 滑り込み始めるまで待つ時間

		CGameObject::PRIORITY priority = CGameObject::PRIORITY_UI;	// 描画番号

		std::function<void()> onEnter;							// マウスが乗った時の処理
		std::function<void()> onClick;							// クリックした時の処理
	};

	//*************************
	// 作った物
	//*************************
	struct BUTTON
	{
		CGameObject* pFrame = nullptr;	// 枠 ( ボタンの本体 )
		CGameObject* pFill = nullptr;	// 選んだ時の中の光
		CGameObject* pText = nullptr;	// 文字
	};

	/// <summary>
	/// ボタンを生成する ( 最初は選ばれていない見た目 )
	/// </summary>
	/// <param name="pos">ボタンの中心</param>
	/// <param name="desc">ボタンの設定</param>
	/// <returns>作った物 ( 失敗したら全部 nullptr )</returns>
	BUTTON Create(const D3DXVECTOR3& pos, const Desc& desc);

	/// <summary>
	/// 選んだ見た目にする・戻す ( 選ぶと光って少し大きくなる )
	/// </summary>
	/// <param name="button">Create で作った物</param>
	/// <param name="isSelect">選んでいるか</param>
	void SetSelect(const BUTTON& button, bool isSelect);

	/// <summary>
	/// ボタンで使う画像を読み込みリストに書く ( 文字の画像は別に書く )
	/// </summary>
	/// <param name="list">読み込みリスト</param>
	void SetupLoad(CLoadList& list);
};
