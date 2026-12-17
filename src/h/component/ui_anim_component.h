//=========================================================
//
// 2Dのアニメーションコンポーネント [ ui_anim_component.h ]
// Author : Asuma Nishio
//
// NOTE : 位置・向き・拡大率は CTransformComponent、大きさ・色・α は CPolygon2DComponent を動かす
//        位置は画面の座標 ( 左上が原点、右が +X、下が +Y )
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
class CTransformComponent;
class CPolygon2DComponent;

//*********************************************************
// 2Dの位置アニメーションクラスを定義 ( XY。Z はそのまま )
//*********************************************************
class CUIPositionAnimComponent : public CAnimComponent<D3DXVECTOR2>
{
public:

	CUIPositionAnimComponent();
	~CUIPositionAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXVECTOR2 GetCurrent(void) const override;
	void Apply(const D3DXVECTOR2& value) override;
	bool CanPlay(void) const override { return m_pTransform != nullptr; }

private:

	CTransformComponent* m_pTransform;	// 動かす空間情報
};

//*********************************************************
// 2Dの向きアニメーションクラスを定義 ( 画面の上での回転。ラジアン )
//*********************************************************
class CUIRotationAnimComponent : public CAnimComponent<float>
{
public:

	CUIRotationAnimComponent();
	~CUIRotationAnimComponent() override;

	HRESULT Init(void) override;

	// PlayTo・PlayFromTo で近い方へ回るか ( 初期値 true。PlayBy は指定した分だけ回る )
	void SetShortestPath(bool isShortest) { m_isShortest = isShortest; }

protected:

	float GetCurrent(void) const override;
	void Apply(const float& value) override;
	bool CanPlay(void) const override { return m_pTransform != nullptr; }
	float AdjustTo(const float& from, const float& to) const override;

private:

	CTransformComponent* m_pTransform;	// 動かす空間情報
	bool m_isShortest;					// 近い方へ回るか
};

//*********************************************************
// 2Dの拡大率アニメーションクラスを定義 ( XY。ポンと弾ませる時など )
//*********************************************************
class CUIScaleAnimComponent : public CAnimComponent<D3DXVECTOR2>
{
public:

	CUIScaleAnimComponent();
	~CUIScaleAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXVECTOR2 GetCurrent(void) const override;
	void Apply(const D3DXVECTOR2& value) override;
	bool CanPlay(void) const override { return m_pTransform != nullptr; }

private:

	CTransformComponent* m_pTransform;	// 動かす空間情報
};

//*********************************************************
// 2Dの大きさアニメーションクラスを定義 ( ポリゴンの縦横の大きさ )
//*********************************************************
class CUISizeAnimComponent : public CAnimComponent<D3DXVECTOR2>
{
public:

	CUISizeAnimComponent();
	~CUISizeAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXVECTOR2 GetCurrent(void) const override;
	void Apply(const D3DXVECTOR2& value) override;
	bool CanPlay(void) const override { return m_pPolygon != nullptr; }

private:

	CPolygon2DComponent* m_pPolygon;	// 大きさを変えるポリゴン
};

//*********************************************************
// 2Dの色アニメーションクラスを定義
//*********************************************************
class CUIColorAnimComponent : public CAnimComponent<D3DXCOLOR>
{
public:

	CUIColorAnimComponent();
	~CUIColorAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXCOLOR GetCurrent(void) const override;
	void Apply(const D3DXCOLOR& value) override;
	bool CanPlay(void) const override { return m_pPolygon != nullptr; }

private:

	CPolygon2DComponent* m_pPolygon;	// 色を変えるポリゴン
};

//*********************************************************
// 2Dのα ( 透明度 ) アニメーションクラスを定義 ( 色の RGB はそのまま )
//*********************************************************
class CUIAlphaAnimComponent : public CAnimComponent<float>
{
public:

	CUIAlphaAnimComponent();
	~CUIAlphaAnimComponent() override;

	HRESULT Init(void) override;

protected:

	float GetCurrent(void) const override;
	void Apply(const float& value) override;
	bool CanPlay(void) const override { return m_pPolygon != nullptr; }

private:

	CPolygon2DComponent* m_pPolygon;	// 透明度を変えるポリゴン
};
