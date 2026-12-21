//=========================================================
//
// 衝撃波のコンポーネント [ shockwave_component.h ]
// Author : Asuma Nishio
//
// NOTE : 同じオブジェクトのリングを広げながら細く・薄くする
//        地形に沿わせる時はリングの SetFollowGround を使う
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
#include "utility/tween.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CMeshRingComponent;

//*********************************************************
// 衝撃波のコンポーネントクラスを定義
//*********************************************************
class CShockwaveComponent : public CComponent
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		float fStartRadius = 10.0f;							// 始めの外側の半径
		float fEndRadius = 200.0f;							// 終わりの外側の半径
		float fStartWidth = 40.0f;							// 始めの幅
		float fEndWidth = 6.0f;								// 終わりの幅
		int nLife = 40;										// 寿命 ( フレーム数 )
		D3DXCOLOR col = D3DXCOLOR(1.0f, 0.8f, 0.5f, 1.0f);	// 色 ( 透明度は強さ )
		float fEmissive = 0.8f;								// 色をどれだけ光らせるか ( ライトに関係なく足す )
		Tween::EASE ease = Tween::EASE_OUT_QUAD;			// 広がり方
		Tween::EASE fadeEase = Tween::EASE_IN_QUAD;			// 消え方
		bool isDeathOnEnd = true;							// 終わったら持ち主を消すか
	};

	CShockwaveComponent();
	explicit CShockwaveComponent(const Desc& desc);
	~CShockwaveComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void Restart(void);									// 最初からやり直す
	bool IsEnd(void) const { return m_nTime >= m_desc.nLife; }	// 終わったか
	float GetRate(void) const;							// 進み具合 ( 0 → 1 )
	const Desc& GetDesc(void) const { return m_desc; }	// 設定の取得

private:

	void Apply(float fRate);	// 進み具合をリングへ入れる

	Desc m_desc;					// 設定
	CMeshRingComponent* m_pRing;	// 広げるリング
	int m_nTime;					// 始めてからのフレーム数
};
