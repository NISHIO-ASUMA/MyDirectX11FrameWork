//=========================================================
//
// 寿命コンポーネント [ life_component.h ]
// Author : Asuma Nishio
//
// NOTE : 決めたフレーム数が経つと持ち主のオブジェクトを消す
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
#include "component/component.h"

//*********************************************************
// 寿命コンポーネントクラスを定義
//*********************************************************
class CLifeComponent : public CComponent
{
public:

	/// <summary>
	/// 生成処理
	/// </summary>
	/// <param name="nLife">寿命 ( フレーム数 )</param>
	/// <param name="onDeath">消える直前に呼ぶ処理 ( nullptr で無し )</param>
	CLifeComponent(int nLife, std::function<void(void)> onDeath = nullptr);
	~CLifeComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void SetLife(int nLife);													// 寿命を決め直す ( 最大値も変わる )
	void AddLife(int nAdd) { m_nLife += nAdd; }									// 寿命を増やす・減らす
	void SetOnDeath(std::function<void(void)> onDeath) { m_onDeath = std::move(onDeath); }	// 消える直前の処理の設定
	void SetPause(bool isPause) { m_isPause = isPause; }						// 寿命を減らすのを止めるか

	int GetLife(void) const { return m_nLife; }			// 残りの寿命
	int GetMaxLife(void) const { return m_nMaxLife; }	// 最初の寿命
	float GetRate(void) const;							// 残りの割合 ( 1 → 0 )

private:

	std::function<void(void)> m_onDeath;	// 消える直前に呼ぶ処理
	int m_nLife;							// 残りの寿命
	int m_nMaxLife;							// 最初の寿命
	bool m_isPause;							// 寿命を減らすのを止めているか
};
