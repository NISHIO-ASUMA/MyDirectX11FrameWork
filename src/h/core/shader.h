//=========================================================
//
// シェーダー処理 [ shader.h ]
// Author : Asuma Nishio
//
// NOTE : hlslファイルを実行時にコンパイルして
//        頂点シェーダーとピクセルシェーダーを生成する
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// シェーダークラスを定義
//*********************************************************
class CShader
{
public:

	CShader();
	~CShader();

	// コピー禁止
	CShader(const CShader&) = delete;
	CShader& operator=(const CShader&) = delete;

	/// <summary>
	/// シェーダーの読み込み
	/// </summary>
	/// <param name="pDevice">デバイス</param>
	/// <param name="pFilePath">hlslファイルのパス</param>
	/// <param name="pVSEntry">頂点シェーダーの関数名</param>
	/// <param name="pPSEntry">ピクセルシェーダーの関数名</param>
	HRESULT Init(ID3D11Device* pDevice, const char* pFilePath, const char* pVSEntry = "VSMain", const char* pPSEntry = "PSMain");
	void Uninit(void);
	void Set(ID3D11DeviceContext* pContext);	// 描画パイプラインへ設定

	ID3D11VertexShader* GetVertexShader(void) const { return m_pVertexShader.Get(); }	// 頂点シェーダーの取得
	ID3D11PixelShader* GetPixelShader(void) const { return m_pPixelShader.Get(); }		// ピクセルシェーダーの取得
	ID3D11InputLayout* GetInputLayout(void) const { return m_pInputLayout.Get(); }		// 入力レイアウトの取得
	ID3DBlob* GetVSBlob(void) const { return m_pVSBlob.Get(); }							// 頂点シェーダーのバイナリの取得

	/// <summary>
	/// hlsl のコンパイル ( コンピュートシェーダーなどからも使う )
	/// </summary>
	/// <param name="pFilePath">hlslファイルのパス</param>
	/// <param name="pEntry">関数名</param>
	/// <param name="pTarget">シェーダーのバージョン ( vs_5_0 / ps_5_0 / cs_5_0 など )</param>
	/// <param name="ppBlob">成功時のバイナリ</param>
	static HRESULT Compile(const char* pFilePath, const char* pEntry, const char* pTarget, ID3DBlob** ppBlob);

private:

	HRESULT CreateInputLayout(ID3D11Device* pDevice);

	ComPtr<ID3D11VertexShader> m_pVertexShader;	// 頂点シェーダー
	ComPtr<ID3D11PixelShader> m_pPixelShader;	// ピクセルシェーダー
	ComPtr<ID3D11InputLayout> m_pInputLayout;	// 入力レイアウト
	ComPtr<ID3DBlob> m_pVSBlob;					// 頂点シェーダーのバイナリ
};
