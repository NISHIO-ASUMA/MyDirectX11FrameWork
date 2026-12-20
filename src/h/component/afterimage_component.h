//=========================================================
//
// 残像コンポーネント [ afterimage_component.h ]
// Author : Asuma Nishio
//
// NOTE : 出している間、決めた間隔で持ち主の姿 ( モーションのパーツ全部 ) を写し取ってその場に残す
//        写した姿は1色 + 輪郭の光で描き ( CGhostRenderer )、古いものほど薄くなって消える
//        出すのを止めても、残っている姿は寿命まで描く
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <vector>
#include "component/component.h"
#include "core/ghost_renderer.h"

//*********************************************************
// 残像コンポーネントクラスを定義
//*********************************************************
class CAfterImageComponent : public CComponent
{
public:

	/// <summary>
	/// 生成処理 ( 付けただけでは出ない。Start で出す )
	/// </summary>
	/// <param name="style">光り方</param>
	CAfterImageComponent(const CGhostRenderer::Style& style = MakeDefaultStyle());
	~CAfterImageComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	/// <summary>
	/// 残像を出し始める ( 出している途中でも、出す時間はやり直す )
	/// </summary>
	/// <param name="nFrame">出す時間 ( フレーム数。0 で Stop するまでずっと )</param>
	/// <param name="col">色 ( 透明度は強さ )</param>
	/// <param name="nInterval">姿を写し取る間隔 ( フレーム数 )</param>
	/// <param name="nLife">写した姿が消えるまでの時間 ( フレーム数 )</param>
	void Start(int nFrame, const D3DXCOLOR& col, int nInterval = 3, int nLife = 18);
	void Stop(void) { m_isEmitting = false; }					// 出すのを止める ( 残っている姿はそのまま消えていく )
	void Clear(void) { m_numImage = 0; }						// 残っている姿を全部消す
	void SetStyle(const CGhostRenderer::Style& style) { m_style = style; }	// 光り方の設定

	bool IsEmitting(void) const { return m_isEmitting; }		// 出している最中か
	int GetNumImage(void) const { return m_numImage; }			// 残っている姿の数
	const CGhostRenderer::Style& GetStyle(void) const { return m_style; }	// 光り方の取得

	static CGhostRenderer::Style MakeDefaultStyle(void);		// 残像の光り方の初期値 ( 膨らませる量は少なめ )

private:

	//*************************
	// 写し取った姿1つ
	//*************************
	struct IMAGE
	{
		std::vector<CGhostRenderer::MODEL_POSE> pose;	// パーツ全部の姿
		int nLife;										// 残りの寿命
		int nMaxLife;									// 最初の寿命
	};

	std::vector<IMAGE> m_images;	// 写した姿 ( 前から m_numImage 個が使っている物。配列は使い回す )
	CGhostRenderer::Style m_style;	// 光り方
	int m_numImage;					// 使っている姿の数
	int m_nTime;					// 出し始めてからのフレーム数
	int m_nDuration;				// 出す時間 ( 0 でずっと )
	int m_nInterval;				// 姿を写し取る間隔
	int m_nLife;					// 写した姿の寿命
	bool m_isEmitting;				// 出している最中か
	bool m_isCapture;				// このフレームに姿を写し取るか
};
