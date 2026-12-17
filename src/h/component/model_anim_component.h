//=========================================================
//
// モデルのアニメーションコンポーネント [ model_anim_component.h ]
// Author : Asuma Nishio
//
// NOTE : モデルに剛体がついていないものが対象になる。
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
class CRigidBodyComponent;
class CModelXComponent;

//*********************************************************
// モデルの位置アニメーションクラスを定義
//*********************************************************
class CModelPositionAnimComponent : public CAnimComponent<D3DXVECTOR3>
{
public:

	CModelPositionAnimComponent();
	~CModelPositionAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXVECTOR3 GetCurrent(void) const override;
	void Apply(const D3DXVECTOR3& value) override;
	bool CanPlay(void) const override;

private:

	CTransformComponent* m_pTransform;	// 動かす空間情報
	CRigidBodyComponent* m_pRigidBody;	// 付いている剛体
};

//*********************************************************
// モデルの向きアニメーションクラスを定義
//*********************************************************
class CModelRotationAnimComponent : public CAnimComponent<D3DXVECTOR3>
{
public:

	CModelRotationAnimComponent();
	~CModelRotationAnimComponent() override;

	HRESULT Init(void) override;

	// PlayTo・PlayFromTo で近い方へ回るか
	void SetShortestPath(bool isShortest) { m_isShortest = isShortest; }

protected:

	D3DXVECTOR3 GetCurrent(void) const override;
	void Apply(const D3DXVECTOR3& value) override;
	bool CanPlay(void) const override;
	D3DXVECTOR3 AdjustTo(const D3DXVECTOR3& from, const D3DXVECTOR3& to) const override;

private:

	CTransformComponent* m_pTransform;	// 動かす空間情報
	CRigidBodyComponent* m_pRigidBody;	// 付いている剛体
	bool m_isShortest;					// 近い方へ回るか
};

//*********************************************************
// モデルの拡大率アニメーションクラスを定義
// ( 剛体の形は変わらないので、当たり判定のある物では注意 )
//*********************************************************
class CModelScaleAnimComponent : public CAnimComponent<D3DXVECTOR3>
{
public:

	CModelScaleAnimComponent();
	~CModelScaleAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXVECTOR3 GetCurrent(void) const override;
	void Apply(const D3DXVECTOR3& value) override;
	bool CanPlay(void) const override;

private:

	CTransformComponent* m_pTransform;	// 動かす空間情報
	CRigidBodyComponent* m_pRigidBody;	// 付いている剛体 ( 無ければ nullptr )
};

//*********************************************************
// モデルの色アニメーションクラスを定義
//*********************************************************
class CModelColorAnimComponent : public CAnimComponent<D3DXCOLOR>
{
public:

	CModelColorAnimComponent();
	~CModelColorAnimComponent() override;

	HRESULT Init(void) override;

protected:

	D3DXCOLOR GetCurrent(void) const override;
	void Apply(const D3DXCOLOR& value) override;
	bool CanPlay(void) const override { return m_pModel != nullptr; }

private:

	CModelXComponent* m_pModel;	// 色を変えるモデル
};
