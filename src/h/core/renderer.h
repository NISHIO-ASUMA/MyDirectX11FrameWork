//=========================================================
//
// レンダリング処理 [ renderer.h ]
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
class CShader;
class CComputeShader;

//*********************************************************
// 基本レンダラークラスを定義
//*********************************************************
class CRenderer final
{
public:

	//*************************
	// ブレンドの種類
	//*************************
	enum BLEND
	{
		BLEND_NONE = 0,	// 無し
		BLEND_ALPHA,	// 半透明
		BLEND_ADD,		// 加算合成
		BLEND_SUB,		// 減算合成
		BLEND_MAX
	};

	//*************************
	// 深度ステンシルの種類
	//*************************
	enum DEPTH
	{
		DEPTH_ENABLE = 0,	// 深度テスト有り・書き込み有り
		DEPTH_NOWRITE,		// 深度テスト有り・書き込み無し
		DEPTH_DISABLE,		// 深度テスト無し
		DEPTH_MAX
	};

	//*************************
	// ラスタライザーの種類
	//*************************
	enum RASTERIZER
	{
		RASTER_CULL_BACK = 0,	// 裏面を描かない
		RASTER_CULL_NONE,		// 両面描く
		RASTER_WIREFRAME,		// ワイヤーフレーム
		RASTER_MAX
	};

	//*************************
	// サンプラーの種類
	//*************************
	enum SAMPLER
	{
		SAMPLER_LINEAR_WRAP = 0,	// 線形補間・繰り返し
		SAMPLER_LINEAR_CLAMP,		// 線形補間・端を引き延ばし
		SAMPLER_POINT_WRAP,			// 補間無し・繰り返し
		SAMPLER_MAX
	};

	//*************************
	// 画面と同じ大きさの描画先テクスチャ
	//*************************
	struct ScreenTarget
	{
		ComPtr<ID3D11Texture2D> pTexture;		// テクスチャ
		ComPtr<ID3D11RenderTargetView> pRTV;	// 描き込む時のビュー
		ComPtr<ID3D11ShaderResourceView> pSRV;	// 読む時のビュー
	};

	//*************************
	// 好きな大きさの描画先テクスチャ ( 奥行き付き。3D のモデルを 2D に映す時に使う )
	//*************************
	struct ViewTarget
	{
		ComPtr<ID3D11Texture2D> pTexture;		// テクスチャ
		ComPtr<ID3D11RenderTargetView> pRTV;	// 描き込む時のビュー
		ComPtr<ID3D11ShaderResourceView> pSRV;	// 読む時のビュー
		ComPtr<ID3D11DepthStencilView> pDSV;	// 奥行き
		UINT nWidth = 0;						// 幅
		UINT nHeight = 0;						// 高さ
	};

	CRenderer();
	~CRenderer();

	// コピーコンストラクタ
	CRenderer(const CRenderer&) = delete;
	CRenderer& operator=(const CRenderer&) = delete;

	HRESULT Init(HWND hWnd, BOOL bWindow);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	void BeginRender(void);		// 描画開始 ( 画面クリア )
	void EndRender(void);		// 描画終了 ( 画面の入れ替え )

	void SetBackBuffColor(const D3DXCOLOR& col) { m_BackBuffColor = col; }	// 画面クリア色の設定
	void SetBlendState(BLEND blend);										// ブレンドの切り替え
	void SetDepthState(DEPTH depth);										// 深度ステンシルの切り替え
	void SetRasterizerState(RASTERIZER raster);								// ラスタライザーの切り替え
	void SetSamplerState(SAMPLER sampler, UINT nSlot = 0);					// サンプラーの切り替え
	void OnWireFrame(void);													// ワイヤーフレーム開始
	void OffWireFrame(void);												// ワイヤーフレーム終了
	void SetMaterial(const D3DXCOLOR& diffuse, const D3DXCOLOR& emissive = D3DXCOLOR(0.0f, 0.0f, 0.0f, 0.0f));	// マテリアルの設定
	HRESULT CreateScreenTarget(ScreenTarget& outTarget);					// 画面と同じ大きさの描画先テクスチャを作る
	HRESULT CreateViewTarget(UINT nWidth, UINT nHeight, ViewTarget& outTarget);	// 好きな大きさの描画先テクスチャを作る
	void BeginView(const ViewTarget& target, const D3DXCOLOR& clearCol);	// 描画先をこのテクスチャにして、消してから描き始める
	void DrawFullScreen(ID3D11ShaderResourceView* pSRV, CShader* pShader = nullptr);	// テクスチャを画面全体に描く ( シェーダー無しで写すだけ )
	void ResetMaterial(void) { SetMaterial(COLOR_WHITE); }					// マテリアルを白に戻す

	ID3D11Device* GetDevice(void) const { return m_pDevice.Get(); }				// デバイスの取得
	ID3D11DeviceContext* GetDeviceContext(void) const { return m_pContext.Get(); }	// デバイスコンテキストの取得
	IDXGISwapChain1* GetSwapChain(void) const { return m_pSwapChain.Get(); }		// スワップチェーンの取得
	D3D_FEATURE_LEVEL GetFeatureLevel(void) const { return m_FeatureLevel; }		// 機能レベルの取得
	CShader* GetShader3D(void) const { return m_pShader3D.get(); }					// 3D描画用シェーダーの取得
	CShader* GetShader2D(void) const { return m_pShader2D.get(); }					// 2D描画用シェーダーの取得
	CShader* GetShaderEffect(void) const { return m_pShaderEffect.get(); }			// エフェクト描画用シェーダーの取得
	CShader* GetShaderParticle(void) const { return m_pShaderParticle.get(); }		// パーティクル描画用シェーダーの取得
	CShader* GetShaderGPUParticle(void) const { return m_pShaderGPUParticle.get(); }	// GPUパーティクル描画用シェーダーの取得
	CComputeShader* GetComputeParticleEmit(void) const { return m_pComputeParticleEmit.get(); }		// GPUパーティクルを出す計算シェーダーの取得
	CComputeShader* GetComputeParticleUpdate(void) const { return m_pComputeParticleUpdate.get(); }	// GPUパーティクルを動かす計算シェーダーの取得
	ID3D11ShaderResourceView* GetWhiteTexture(void) const { return m_pWhiteTexture.Get(); }	// 白テクスチャの取得
	CShader* GetShaderScreen(void) const { return m_pShaderScreen.get(); }				// 画面全体に写すシェーダーの取得
	CShader* GetShaderMeshEffect(void) const { return m_pShaderMeshEffect.get(); }		// 光るメッシュ用シェーダーの取得
	CShader* GetShaderFieldWave(void) const { return m_pShaderFieldWave.get(); }		// 波打つ地面用シェーダーの取得
	CShader* GetShaderModelView(void) const { return m_pShaderModelView.get(); }		// モデルを映した画像を 2D に描くシェーダーの取得
	CShader* GetShaderCharacterPanel(void) const { return m_pShaderCharacterPanel.get(); }	// キャラクターパネルのシェーダーの取得
	ID3D11ShaderResourceView* GetSceneTexture(void) const { return m_sceneTarget.pSRV.Get(); }	// 3D を描いた画面の取得
	ID3D11RenderTargetView* GetBackBuffer(void) const { return m_pRenderTargetView.Get(); }	// バックバッファの取得
	ID3D11DepthStencilView* GetDepthStencil(void) const { return m_pDepthStencilView.Get(); }	// 深度ステンシルの取得

private:

	HRESULT CreateDevice(void);
	HRESULT CreateSwapChain(HWND hWnd);
	HRESULT CreateRenderTarget(void);
	HRESULT CreateDepthStencil(void);
	HRESULT CreateBlendStates(void);
	HRESULT CreateDepthStates(void);
	HRESULT CreateRasterizerStates(void);
	HRESULT CreateSamplerStates(void);
	HRESULT CreateWhiteTexture(void);
	HRESULT CreateMaterialBuffer(void);
	HRESULT CreateScreenQuad(void);
	void SetDefaultState(void);			// 標準のステート・テクスチャ・マテリアルにする
	void DrawSceneToBackBuffer(void);	// 3D を描いた画面をバックバッファへ写す

	//*************************
	// マテリアルの定数バッファ
	//*************************
	struct MaterialBuffer
	{
		D3DXCOLOR Diffuse;	// 拡散色
		D3DXCOLOR Emissive;	// 自己発光色
	};

private:
	ComPtr<ID3D11Device> m_pDevice;				// DirectX11のデバイス
	ComPtr<ID3D11DeviceContext> m_pContext;		// デバイスコンテキスト
	ComPtr<IDXGISwapChain1> m_pSwapChain;		// スワップチェーン
	ComPtr<ID3D11RenderTargetView> m_pRenderTargetView;		// レンダーターゲットビュー
	ComPtr<ID3D11DepthStencilView> m_pDepthStencilView;		// 深度ステンシルビュー
	D3D_FEATURE_LEVEL m_FeatureLevel;			// 実際に使われている機能レベル
	D3D11_VIEWPORT m_Viewport;					// ビューポート
	D3DXCOLOR m_BackBuffColor;					// 画面クリア色
	std::unique_ptr<CShader> m_pShader3D;		// 3D描画用シェーダー
	std::unique_ptr<CShader> m_pShader2D;		// 2D描画用シェーダー
	std::unique_ptr<CShader> m_pShaderEffect;	// エフェクト描画用シェーダー
	std::unique_ptr<CShader> m_pShaderParticle;	// パーティクル描画用シェーダー
	std::unique_ptr<CShader> m_pShaderGPUParticle;	// GPUパーティクル描画用シェーダー
	std::unique_ptr<CComputeShader> m_pComputeParticleEmit;		// GPUパーティクルを出す計算シェーダー
	std::unique_ptr<CComputeShader> m_pComputeParticleUpdate;	// GPUパーティクルを動かす計算シェーダー
	std::array<ComPtr<ID3D11BlendState>, BLEND_MAX> m_pBlendState;				// ブレンドステート
	std::array<ComPtr<ID3D11DepthStencilState>, DEPTH_MAX> m_pDepthState;		// 深度ステンシルステート
	std::array<ComPtr<ID3D11RasterizerState>, RASTER_MAX> m_pRasterizerState;	// ラスタライザーステート
	std::array<ComPtr<ID3D11SamplerState>, SAMPLER_MAX> m_pSamplerState;		// サンプラーステート
	ComPtr<ID3D11ShaderResourceView> m_pWhiteTexture;	// 白テクスチャ ( テクスチャ無しの時に使う )
	ComPtr<ID3D11Buffer> m_pMaterialBuffer;				// マテリアルの定数バッファ
	ComPtr<ID3D11Buffer> m_pScreenVtxBuffer;			// 画面全体の四角形の頂点バッファ
	std::unique_ptr<CShader> m_pShaderScreen;			// 画面全体に写すシェーダー
	std::unique_ptr<CShader> m_pShaderMeshEffect;		// 光るメッシュ用シェーダー
	std::unique_ptr<CShader> m_pShaderFieldWave;		// 波打つ地面用シェーダー
	std::unique_ptr<CShader> m_pShaderModelView;		// モデルを映した画像を 2D に描くシェーダー
	std::unique_ptr<CShader> m_pShaderCharacterPanel;	// キャラクターパネルのシェーダー
	ScreenTarget m_sceneTarget;							// 3D を描く画面 ( UI は描かない )
	RASTERIZER m_CurrentRaster;							// 現在のラスタライザー
	bool m_isWireFrame;									// ワイヤーフレーム中か
};
