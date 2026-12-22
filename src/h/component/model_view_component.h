//=========================================================
//
// 3Dモデルを2Dに映すコンポーネント [ model_view_component.h ]
// Author : Asuma Nishio
//
// NOTE : 2D ポリゴンに付けると、その中に 3D のモデルが映る ( キャラクター編成画面など )
//
//        仕組み
//        1. AddObject したオブジェクトだけを、専用のカメラで専用のテクスチャに描く
//        2. そのテクスチャを、2D ポリゴンに画像として貼る
//
//        AddObject したオブジェクトは普通の画面には出なくなる
//        背景は透明なので、後ろに置いた 2D が見える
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
#include "core/renderer.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CGameObject;

//*********************************************************
// 3Dモデルを2Dに映すコンポーネントクラスを定義
//*********************************************************
class CModelViewComponent : public CComponent
{
public:

	//*************************
	// 映し方の設定
	//*************************
	struct Desc
	{
		D3DXVECTOR3 posV = D3DXVECTOR3(0.0f, 50.0f, -190.0f);		// カメラの位置
		D3DXVECTOR3 posR = D3DXVECTOR3(0.0f, 42.0f, 0.0f);			// カメラが見る場所
		float fFov = 30.0f;											// 見える広さ ( 度。小さいほど大きく映り、ゆがみも減る )
		float fNear = 10.0f;										// 映る一番近い距離
		float fFar = 1000.0f;										// 映る一番遠い距離
		float fQuality = 2.0f;										// テクスチャの細かさ ( 2 なら縦横2倍で描いて縮めるので、ふちがなめらかになる )
		D3DXCOLOR backCol = D3DXCOLOR(0.0f, 0.0f, 0.0f, 0.0f);		// 背景の色 ( 透明度 0 で後ろの 2D が見える )
	};

	CModelViewComponent();
	explicit CModelViewComponent(const Desc& desc);
	~CModelViewComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	/// <summary>
	/// この中に映すオブジェクトを足す ( モーションのパーツも一緒に映る )
	/// </summary>
	/// <param name="pObject">映すオブジェクト</param>
	void AddObject(CGameObject* pObject);

	/// <summary>
	/// カメラの位置を変える
	/// </summary>
	/// <param name="posV">カメラの位置</param>
	/// <param name="posR">カメラが見る場所</param>
	void SetCamera(const D3DXVECTOR3& posV, const D3DXVECTOR3& posR) { m_desc.posV = posV; m_desc.posR = posR; }

	void SetZoom(float fZoom) { m_fZoom = fZoom; }		// 寄る強さの設定 ( 1 で普通。大きいほどカメラが近づく )

	const Desc& GetDesc(void) const { return m_desc; }	// 映し方の取得
	int GetViewNo(void) const { return m_nViewNo; }		// この画面の番号の取得

	static void DrawAllView(void);	// 全部のモデルをテクスチャに描く ( CRenderer が画面を描く前に呼ぶ )

private:

	//*************************
	// カメラの定数バッファ
	//*************************
	struct CameraBuffer
	{
		D3DXMATRIX mtxView;			// ビュー行列
		D3DXMATRIX mtxProjection;	// プロジェクション行列
	};
	static_assert(sizeof(CameraBuffer) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	void DrawView(void);					// モデルをテクスチャに描く
	void SetCameraBuffer(ID3D11DeviceContext* pContext);	// 専用のカメラをシェーダーへセット

	static std::vector<CModelViewComponent*> m_views;	// 今ある画面の一覧
	static int m_nNextNo;								// 次に使う番号

	CRenderer::ViewTarget m_target;			// モデルを描くテクスチャ
	ComPtr<ID3D11Buffer> m_pCameraBuffer;	// カメラの定数バッファ
	Desc m_desc;							// 映し方の設定
	float m_fZoom;							// 寄る強さ
	int m_nViewNo;							// この画面の番号
};
