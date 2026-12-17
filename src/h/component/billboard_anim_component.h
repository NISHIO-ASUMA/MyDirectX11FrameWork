//=========================================================
//
// ビルボードのアニメーションコンポーネント [ billboard_anim_component.h ]
// Author : Asuma Nishio
//
// NOTE : CBillboardComponent を先に付けておく
//        位置・拡大率は CModelPositionAnimComponent・CModelScaleAnimComponent を使う
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/anim_component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CBillboardComponent;

//*********************************************************
// ビルボードの色アニメーションクラスを定義
//*********************************************************
class CBillboardColorAnimComponent : public CAnimComponent<D3DXCOLOR>
{
public:

	CBillboardColorAnimComponent();
	~CBillboardColorAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXCOLOR GetCurrent(void) const override;
	void Apply(const D3DXCOLOR& value) override;
	bool CanPlay(void) const override { return m_pBillboard != nullptr; }

private:

	CBillboardComponent* m_pBillboard;	// 色を変えるビルボード
};

//*********************************************************
// ビルボードの透明度アニメーションクラスを定義
//*********************************************************
class CBillboardAlphaAnimComponent : public CAnimComponent<float>
{
public:

	CBillboardAlphaAnimComponent();
	~CBillboardAlphaAnimComponent() override;

	HRESULT Init(void) override;

protected:

	float GetCurrent(void) const override;
	void Apply(const float& value) override;
	bool CanPlay(void) const override { return m_pBillboard != nullptr; }

private:

	CBillboardComponent* m_pBillboard;	// 透明度を変えるビルボード
};

//*********************************************************
// ビルボードの大きさアニメーションクラスを定義
//*********************************************************
class CBillboardSizeAnimComponent : public CAnimComponent<D3DXVECTOR2>
{
public:

	CBillboardSizeAnimComponent();
	~CBillboardSizeAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXVECTOR2 GetCurrent(void) const override;
	void Apply(const D3DXVECTOR2& value) override;
	bool CanPlay(void) const override { return m_pBillboard != nullptr; }

private:

	CBillboardComponent* m_pBillboard;	// 大きさを変えるビルボード
};

//*********************************************************
// ビルボードの回転アニメーションクラスを定義 ( 画面の上での回転 )
//*********************************************************
class CBillboardRotationAnimComponent : public CAnimComponent<float>
{
public:

	CBillboardRotationAnimComponent();
	~CBillboardRotationAnimComponent() override;

	HRESULT Init(void) override;

protected:

	float GetCurrent(void) const override;
	void Apply(const float& value) override;
	bool CanPlay(void) const override { return m_pBillboard != nullptr; }

private:

	CBillboardComponent* m_pBillboard;	// 回すビルボード
};
