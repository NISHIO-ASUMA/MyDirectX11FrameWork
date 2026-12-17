//=========================================================
//
// タイトルシーン処理 [ title.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "scene/scene.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CGameObject;

//*********************************************************
// タイトルシーンクラスを定義
//*********************************************************
class CTitle final : public CScene
{
public:

	CTitle();
	~CTitle() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

private:

	void CreateAnimSample(void);	// アニメーションの確認用オブジェクトを作る
	void CreateBillboardSample(void);	// ビルボードの確認用オブジェクトを作る
	void UpdateEffectSample(void);		// エフェクトの確認 ( キーで出す )
	void CreateParticleSample(void);	// パーティクルの確認用エミッターを作る
	void UpdateParticleSample(void);	// パーティクルの確認 ( キーで出す )
	void CreateGPUParticleSample(void);	// GPUパーティクルの確認用エミッターを作る
	void UpdateGPUParticleSample(void);	// GPUパーティクルの確認 ( キーで出す )

	CGameObject* m_pCharactor;	// モーション確認用のキャラクター
	CGameObject* m_pFountain;	// パーティクル確認用の噴水
	CGameObject* m_pSmoke;		// パーティクル確認用の煙
	CGameObject* m_pGPUSnow;	// GPUパーティクル確認用の雪
};
