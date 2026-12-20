//=========================================================
//
// キャラクターが光るコンポーネント [ character_glow_component.h ]
// Author : Asuma Nishio
//
// NOTE : 光っている間、持ち主の今の姿 ( モーションのパーツ全部 ) を CGhostRenderer へ渡す
//        元のモデルの上に、1色 + 輪郭の光を重ねて描く
//        Start で時間を決めて光らせる ( 始まりはだんだん強く、終わりはだんだん弱く )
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
#include "core/ghost_renderer.h"

//*********************************************************
// キャラクターが光るコンポーネントクラスを定義
//*********************************************************
class CCharacterGlowComponent : public CComponent
{
public:

	/// <summary>
	/// 生成処理 ( 付けただけでは光らない。Start か SetGlow で光らせる )
	/// </summary>
	/// <param name="style">光り方</param>
	CCharacterGlowComponent(const CGhostRenderer::Style& style = CGhostRenderer::Style());
	~CCharacterGlowComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	/// <summary>
	/// 時間を決めて光らせる ( 光っている途中でも最初からやり直す )
	/// </summary>
	/// <param name="nFrame">光る時間 ( フレーム数。0 で Stop するまでずっと )</param>
	/// <param name="col">色 ( 透明度は強さ )</param>
	/// <param name="nFadeIn">だんだん強くなる時間 ( フレーム数 )</param>
	/// <param name="nFadeOut">だんだん弱くなる時間 ( フレーム数 )</param>
	void Start(int nFrame, const D3DXCOLOR& col, int nFadeIn = 4, int nFadeOut = 12);
	void Stop(void);											// 今からだんだん弱くして消す
	void SetGlow(bool isGlow);									// すぐに光らせる・消す ( だんだん変わらない )
	void SetStyle(const CGhostRenderer::Style& style) { m_style = style; }	// 光り方の設定

	bool IsGlow(void) const { return m_isGlow; }				// 光っているか
	float GetRate(void) const;									// 今の強さの割合 ( 0～1 )
	const CGhostRenderer::Style& GetStyle(void) const { return m_style; }	// 光り方の取得

private:

	CGhostRenderer::Style m_style;	// 光り方
	int m_nTime;					// 光り始めてからのフレーム数
	int m_nLife;					// 光る時間 ( 0 でずっと )
	int m_nFadeIn;					// だんだん強くなる時間
	int m_nFadeOut;					// だんだん弱くなる時間
	bool m_isGlow;					// 光っているか
};
