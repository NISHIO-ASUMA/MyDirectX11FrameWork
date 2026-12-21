//=========================================================
//
// 地面の高さに合わせるコンポーネント [ ground_follow_component.h ]
// Author : Asuma Nishio
//
// NOTE : 物理で動かない物 ( エフェクト・飾りなど ) を地面の上に置く
//        横の位置はそのまま、高さだけ地面に合わせる
//        傾きは Transform の向きのオフセット ( X・Z ) を使う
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
// 地面の高さに合わせるコンポーネントクラスを定義
//*********************************************************
class CGroundFollowComponent : public CComponent
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		float fOffset = 0.0f;		// 地面からの高さ
		bool isWave = true;			// 地面の波にも合わせるか
		bool isAlign = false;		// 地面の傾きに合わせて傾けるか
		float fAlignRate = 0.3f;	// 傾きの追いつき方 ( 1 ですぐ )
	};

	CGroundFollowComponent();
	explicit CGroundFollowComponent(const Desc& desc);
	~CGroundFollowComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void SetDesc(const Desc& desc) { m_desc = desc; }	// 設定の変更
	void SetOffset(float fOffset) { m_desc.fOffset = fOffset; }	// 地面からの高さの設定
	void SetEnable(bool isEnable);						// 合わせるか

	bool IsOnField(void) const { return m_isOnField; }	// 地面の上にいるか
	const Desc& GetDesc(void) const { return m_desc; }	// 設定の取得

private:

	void SetTilt(const D3DXVECTOR2& tilt);	// 傾きを Transform へ入れる

	Desc m_desc;						// 設定
	CTransformComponent* m_pTransform;	// 空間情報
	D3DXVECTOR2 m_tilt;					// 今の傾き ( X・Z の回転 )
	bool m_isOnField;					// 地面の上にいるか
	bool m_isEnable;					// 合わせるか
};
