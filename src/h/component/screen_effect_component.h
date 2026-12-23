//=========================================================
//
// 画面全体の演出コンポーネント [ screen_effect_component.h ]
// Author : Asuma Nishio
//
// NOTE : 決めた時間だけ、画面の色を変えてスピードラインを出す
//        スピードラインは持ち主の位置から外へ向かう。時間が来たら持ち主を消す
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/component.h"
#include "core/screen_effect_renderer.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// 画面全体の演出コンポーネントクラスを定義
//*********************************************************
class CScreenEffectComponent : public CComponent
{
public:

	//*************************
	// 演出の設定
	//*************************
	struct Desc
	{
		CScreenEffectRenderer::Param param;	// 一番強い時の色と線
		int nColorLife = 6;					// 色を変えている時間
		int nColorFadeIn = 1;				// 色がだんだん変わる時間
		int nColorFadeOut = 2;				// 色がだんだん戻る時間
		int nLineLife = 16;					// スピードラインを出している時間
		int nLineChange = 3;				// 線の並びを変える間隔

		// 最初の値
		Desc()
		{
			param.fColorRate = 1.0f;
			param.fLineRate = 0.28f;
		}
	};

	CScreenEffectComponent();
	explicit CScreenEffectComponent(const Desc& desc);
	~CScreenEffectComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

private:

	float GetColorRate(void) const;	// 今の色の割合
	float GetLineRate(void) const;	// 今の線の割合

	CTransformComponent* m_pTransform;	// 持ち主の空間情報
	Desc m_desc;						// 演出の設定
	int m_nTime;						// 始めてからの時間
};