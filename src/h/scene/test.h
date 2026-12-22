//=========================================================
//
// テストシーン処理 [ test.h ]
// Author : Asuma Nishio
//
// NOTE : 作った機能やエフェクトを、キーで出して確認するシーン
//        ゲーム本編では使わない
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
// テストシーンクラスを定義
//*********************************************************
class CTest final : public CScene
{
public:

	CTest();
	~CTest() override;

	void SetupLoad(CLoadList& list) override;
	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

private:

	void CreateAnimSample(void);	// アニメーションの確認用オブジェクトを作る
	void CreateMeshSample(void);		// メッシュの確認用オブジェクトを作る
	void UpdateCameraSample(void);			// カメラの確認 ( キーで切り替え )
	void UpdateSlamSample(void);			// たたきつけの確認 ( キーで出す )
	void UpdateTrailSample(void);			// 剣の軌跡の確認 ( キーで攻撃 )
	void UpdateGroundFollowSample(void);	// 地面に沿わせる確認 ( キーで衝撃波 )
	void UpdateWaveSample(void);		// 地面の波の確認 ( キーで起こす )
	void UpdateFieldSample(void);		// 地面の起伏の確認 ( キーで変える )
	void CreateBillboardSample(void);	// ビルボードの確認用オブジェクトを作る
	void UpdateEffectSample(void);		// エフェクトの確認 ( キーで出す )
	void CreateParticleSample(void);	// パーティクルの確認用エミッターを作る
	void UpdateParticleSample(void);	// パーティクルの確認 ( キーで出す )
	void CreateGPUParticleSample(void);	// GPUパーティクルの確認用エミッターを作る
	void UpdateGPUParticleSample(void);	// GPUパーティクルの確認 ( キーで出す )
	void UpdateFlashSample(void);		// 攻撃の予兆の閃光の確認 ( キーで出す )
	void UpdateBlurSample(void);		// 画面のブラーの確認 ( キーで切り替え )
	void StartBlurTest(int nFrame, bool isFollow);	// 決めた時間だけブラーをかける ( 確認用 )
	void UpdateGlowSample(void);		// キャラクターが光る確認 ( キーで切り替え )
	void StartGlowTest(int nFrame, const D3DXCOLOR& col);	// 決めた時間だけキャラクターを光らせる ( 確認用 )
	void UpdateAfterImageSample(void);	// 残像の確認 ( キーで出す )
	void StartAfterImageTest(int nFrame, const D3DXCOLOR& col);	// 決めた時間だけ残像を出す ( 確認用 )

	CGameObject* m_pCharactor;	// モーション確認用のキャラクター
	CGameObject* m_pFountain;	// パーティクル確認用の噴水
	CGameObject* m_pSmoke;		// パーティクル確認用の煙
	CGameObject* m_pGPUSnow;	// GPUパーティクル確認用の雪
	CGameObject* m_pField;		// 起伏確認用の地面
	CGameObject* m_pFollowBox;	// 地面に沿って動く箱
	float m_fFollowAngle;		// 箱が回る角度
	CGameObject* m_pEnemy;		// ロックオン確認用の敵
};
