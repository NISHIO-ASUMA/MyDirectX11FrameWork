//=========================================================
//
// コンピュートシェーダー処理 [ compute_shader.h ]
// Author : Asuma Nishio
//
// NOTE : hlslファイルを実行時にコンパイルしてコンピュートシェーダーを生成する
//        描画とは別に GPU で計算だけしたい時に使う
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// コンピュートシェーダークラスを定義
//*********************************************************
class CComputeShader
{
public:

	CComputeShader();
	~CComputeShader();

	// コピー禁止
	CComputeShader(const CComputeShader&) = delete;
	CComputeShader& operator=(const CComputeShader&) = delete;

	/// <summary>
	/// シェーダーの読み込み
	/// </summary>
	/// <param name="pDevice">デバイス</param>
	/// <param name="pFilePath">hlslファイルのパス</param>
	/// <param name="pEntry">関数名</param>
	HRESULT Init(ID3D11Device* pDevice, const char* pFilePath, const char* pEntry = "CSMain");
	void Uninit(void);
	void Set(ID3D11DeviceContext* pContext);	// 計算パイプラインへ設定

	ID3D11ComputeShader* GetShader(void) const { return m_pShader.Get(); }	// シェーダーの取得

private:

	ComPtr<ID3D11ComputeShader> m_pShader;	// コンピュートシェーダー
};
