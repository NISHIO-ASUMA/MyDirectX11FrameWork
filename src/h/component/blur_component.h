//=========================================================
//
// 画面のブラーコンポーネント [ blur_component.h ]
// Author : Asuma Nishio
//
// NOTE : 付いている間、CBlurRenderer へブラーを頼む ( 一番強い頼みが使われる )
//        強さは始まりにだんだん強く、終わりにだんだん弱くできる
//        流れの中心を持ち主の位置にすると、3D の位置が画面のどこに映るかを毎フレーム計算する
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

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// 画面のブラーコンポーネントクラスを定義
//*********************************************************
class CBlurComponent : public CComponent
{
public:

	//*************************
	// ブラーの設定
	//*************************
	struct Desc
	{
		float fAlpha = 0.66f;								// 前の画面を残す強さ ( 0～1 )
		float fScale = 1.01f;								// 前の画面の拡大率 ( 1 で残像だけ )
		int nLife = 60;										// かける時間 ( フレーム数。0 で消すまでずっと )
		int nFadeIn = 6;									// だんだん強くなる時間 ( フレーム数 )
		int nFadeOut = 20;									// だんだん弱くなる時間 ( フレーム数 )
		bool isUseWorldPos = false;							// true : 持ち主の位置を流れの中心にする / false : center を使う
		D3DXVECTOR2 center = D3DXVECTOR2(0.5f, 0.5f);		// 流れの中心 ( 画面の左上 0,0 / 右下 1,1 )
	};

	/// <summary>
	/// 生成処理
	/// </summary>
	/// <param name="desc">ブラーの設定</param>
	CBlurComponent(const Desc& desc);
	~CBlurComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void SetDesc(const Desc& desc) { m_desc = desc; }		// 設定の変更
	void Restart(void) { m_nTime = 0; }						// 最初からかけ直す
	void FadeOut(void);										// 今からだんだん弱くして消す

	const Desc& GetDesc(void) const { return m_desc; }		// 設定の取得
	float GetRate(void) const;								// 今の強さの割合 ( 0～1 )

	/// <summary>
	/// 位置が画面のどこに映るかを計算する
	/// </summary>
	/// <param name="pTransform">調べる空間情報</param>
	/// <param name="outPos">画面の位置 ( 左上 0,0 / 右下 1,1 )。映らない時は変えない</param>
	/// <returns>映っていれば true</returns>
	static bool CalcScreenPos(const CTransformComponent* pTransform, D3DXVECTOR2& outPos);

private:

	CTransformComponent* m_pTransform;	// 持ち主の空間情報
	Desc m_desc;						// ブラーの設定
	int m_nTime;						// かけ始めてからのフレーム数
};
