//=========================================================
//
// カメラ処理 [ camera.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// 前方宣言
//*********************************************************
class CInputMouse;

//*********************************************************
// カメラクラスを定義
//*********************************************************
class CCamera
{
public:

	//*************************
	// カメラ構造体を定義
	//*************************
	struct Camera
	{
		D3DXMATRIX mtxProjection;	// プロジェクションマトリックス
		D3DXMATRIX mtxView;			// ビューマトリックス
		D3DXVECTOR3 posV;			// 視点
		D3DXVECTOR3 posR;			// 注視点
		D3DXVECTOR3 vecU;			// 上方向ベクトル
		D3DXVECTOR3 rot;			// 角度
		float fDistance;			// 視点から注視点までの距離
	};

	CCamera();
	~CCamera();

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);
	void Update(void);
	void SetCamera(ID3D11DeviceContext* pContext);	// 行列を定数バッファへ書き込み、シェーダーへセット

	void MouseView(CInputMouse* pMouse);	// マウス操作の視点移動
	void WheelMouse(int nDelta);			// マウスホイール関数

	void SetPosV(const D3DXVECTOR3& posV) { m_Camera.posV = posV; }		// 視点の設定
	void SetPosR(const D3DXVECTOR3& posR) { m_Camera.posR = posR; }		// 注視点の設定
	void SetRot(const D3DXVECTOR3& rot) { m_Camera.rot = rot; }			// 角度の設定

	const D3DXVECTOR3& GetPosV(void) const { return m_Camera.posV; }				// 視点の取得
	const D3DXVECTOR3& GetPosR(void) const { return m_Camera.posR; }				// 注視点の取得
	const D3DXVECTOR3& GetRot(void) const { return m_Camera.rot; }					// 角度の取得
	const D3DXMATRIX& GetView(void) const { return m_Camera.mtxView; }				// ビューマトリックスの取得
	const D3DXMATRIX& GetProjection(void) const { return m_Camera.mtxProjection; }	// プロジェクションマトリックスの取得

private:

	//*************************
	// 定数バッファ構造体 
	//*************************
	struct CameraBuffer
	{
		D3DXMATRIX mtxView;			// ビュー行列
		D3DXMATRIX mtxProjection;	// プロジェクション行列
	};
	static_assert(sizeof(CameraBuffer) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	void UpdateMatrix(void);		// 行列の計算
	void CalcRotFromPos(void);		// 距離を求める
	void UpdatePosV(void);			// 視点を求める
	void UpdatePosR(void);			// 注視点を求める

	Camera m_Camera;						// カメラ情報
	ComPtr<ID3D11Buffer> m_pConstantBuffer;	// 定数バッファ
};
