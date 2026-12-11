//=========================================================
//
// ライト処理 [ light.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// ライトのクラスを定義
//*********************************************************
class CLight final
{
public:

	static constexpr int NUMLIGHT = 3;	// ライトの数

	CLight();
	~CLight();

	// コピー禁止
	CLight(const CLight&) = delete;
	CLight& operator=(const CLight&) = delete;

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);
	void Update(void);
	void SetLight(ID3D11DeviceContext* pContext);	// 定数バッファへ書き込み、シェーダーへセット

	void ChangeLight(float fRatio);					// 全ライトの明るさを変える
	void ChangeLight(const D3DXCOLOR& color);		// 全ライトの色を変える
	void SetAmbient(const D3DXCOLOR& color) { m_ambient = color; }	// 環境光の設定
	void Reset(void);								// 初期状態に戻す

private:

	//*************************
	// 定数バッファ構造体
	//*************************
	struct LightBuffer
	{
		D3DXVECTOR4 aDir[NUMLIGHT];		// 向き
		D3DXCOLOR aDiffuse[NUMLIGHT];	// 色
		D3DXCOLOR ambient;				// 環境光
	};
	static_assert(sizeof(LightBuffer) % 16 == 0, "定数バッファのサイズは16の倍数にする");

	void SetDefault(void);	// 初期値の設定

	D3DXVECTOR3 m_aDir[NUMLIGHT];			// 向き
	D3DXCOLOR m_aDiffuse[NUMLIGHT];			// 色
	D3DXCOLOR m_ambient;					// 環境光
	ComPtr<ID3D11Buffer> m_pConstantBuffer;	// 定数バッファ
};
