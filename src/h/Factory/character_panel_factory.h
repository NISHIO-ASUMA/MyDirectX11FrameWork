//=========================================================
//
// キャラクターパネルのファクトリー [ character_panel_factory.h ]
// Author : Asuma Nishio
//
// NOTE : キャラクターが映る斜めのパネルを、関数1つで作る
//        2体以上並べたい時は、位置を変えて Create を呼ぶ数を増やすだけ
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <string>
#include "component/character_panel_component.h"
#include "component/model_view_component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CGameObject;
class CLoadList;

//*********************************************************
// ファクトリー空間定義
//*********************************************************
namespace CharacterPanelFactory
{
	//*************************
	// パネルの設定
	//*************************
	struct Desc
	{
		std::string motionFile;									// 映すキャラクターのモーションファイル
		int nMotion = 0;										// 再生するモーション番号
		D3DXVECTOR2 size = D3DXVECTOR2(500.0f, 620.0f);			// パネルの大きさ
		CCharacterPanelComponent::Desc panel;					// パネルの見た目
		CModelViewComponent::Desc view;							// キャラクターを映すカメラ

		std::string nameTexName;								// 名前の画像 ( 空なら無し )
		D3DXVECTOR2 nameOffset = D3DXVECTOR2(-50.0f, 254.0f);	// パネルの中心から見た名前の位置
		D3DXVECTOR2 nameSize = D3DXVECTOR2(320.0f, 72.0f);		// 名前の画像の大きさ

		D3DXVECTOR2 slideOffset = D3DXVECTOR2(1000.0f, 0.0f);	// 滑り込む前にいる場所 ( 止まる位置からのずれ )
		int nSlideFrame = 45;									// 滑り込む時間 ( 0 で最初から止まった位置に出す )
		int nSlideDelay = 0;									// 滑り込み始めるまで待つ時間
	};

	//*************************
	// 作った物
	//*************************
	struct PANEL
	{
		CGameObject* pPanel = nullptr;		// パネル
		CGameObject* pCharactor = nullptr;	// 映しているキャラクター
		CGameObject* pName = nullptr;		// 名前 ( パネルと一緒に動く )
	};

	/// <summary>
	/// キャラクターパネルを生成する ( 名前なし )
	/// </summary>
	/// <param name="pos">パネルの中心</param>
	/// <param name="pMotionFile">映すキャラクターのモーションファイル</param>
	/// <returns>作った物 ( 失敗したら全部 nullptr )</returns>
	PANEL Create(const D3DXVECTOR3& pos, const char* pMotionFile);

	/// <summary>
	/// キャラクターパネルを生成する
	/// </summary>
	/// <param name="pos">パネルの中心</param>
	/// <param name="desc">パネルの設定</param>
	/// <returns>作った物 ( 失敗したら全部 nullptr )</returns>
	PANEL Create(const D3DXVECTOR3& pos, const Desc& desc);

	/// <summary>
	/// パネルを選んだ状態にする・戻す ( 選ぶと明るくなって、キャラクターが少し寄る )
	/// </summary>
	/// <param name="panel">Create で作った物</param>
	/// <param name="isSelect">選んでいるか</param>
	void SetSelect(const PANEL& panel, bool isSelect);

	/// <summary>
	/// パネルで使う物を読み込みリストに書く ( シーンの SetupLoad から呼ぶ )
	/// </summary>
	/// <param name="list">読み込みリスト</param>
	/// <param name="desc">Create に渡す設定</param>
	void SetupLoad(CLoadList& list, const Desc& desc);
};
