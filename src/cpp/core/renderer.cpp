//=========================================================
//
// レンダリング処理 [ renderer.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/renderer.h"

//*********************************************************
// 使用インクルードファイル
//*********************************************************
#include "object/object_manager.h"
#include "core/blur_renderer.h"
#include "core/screen_effect_renderer.h"
#include "core/ghost_renderer.h"
#include "core/shader.h"
#include "component/model_view_component.h"
#include "core/compute_shader.h"
#include "core/manager.h"
#include "core/camera.h"
#include "core/light.h"
#include "core/input.h"
#include "scene/fade.h"
#include "core/debugproc.h"
#include "physics/physics_debug_renderer.h"
#include "core/instancing_renderer.h"
#include "utility/profiler.h"

//*********************************************************
// 定数名前空間宣言
//*********************************************************
namespace RENDERERINFO
{
	constexpr UINT MaterialSlot = 3;	// マテリアルの定数バッファのスロット
}

//=========================================================
// コンストラクタ
//=========================================================
CRenderer::CRenderer() : m_pDevice(nullptr),
m_pContext(nullptr),
m_pSwapChain(nullptr),
m_pRenderTargetView(nullptr),
m_pDepthStencilView(nullptr),
m_FeatureLevel(D3D_FEATURE_LEVEL_11_0),
m_Viewport{},
m_BackBuffColor(D3DCOLOR_RGBA(0, 0, 0, 255)),
m_pShader3D(nullptr),
m_pShader2D(nullptr),
m_pShaderEffect(nullptr),
m_pShaderParticle(nullptr),
m_pShaderGPUParticle(nullptr),
m_pComputeParticleEmit(nullptr),
m_pComputeParticleUpdate(nullptr),
m_pBlendState{},
m_pDepthState{},
m_pRasterizerState{},
m_pSamplerState{},
m_pWhiteTexture(nullptr),
m_pMaterialBuffer(nullptr),
m_pScreenVtxBuffer(nullptr),
m_pShaderScreen(nullptr),
m_pShaderMeshEffect(nullptr),
m_pShaderFieldWave(nullptr),
m_sceneTarget(),
m_CurrentRaster(RASTER_CULL_BACK),
m_isWireFrame(false)
{

}
//=========================================================
// デストラクタ
//=========================================================
CRenderer::~CRenderer()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CRenderer::Init(HWND hWnd, BOOL /*bWindow*/)
{
	// デバイス・デバイスコンテキストの生成
	if (FAILED(CreateDevice())) return E_FAIL;

	// スワップチェーンの生成
	if (FAILED(CreateSwapChain(hWnd))) return E_FAIL;

	// レンダーターゲットビューの生成
	if (FAILED(CreateRenderTarget())) return E_FAIL;

	// 深度ステンシルの生成
	if (FAILED(CreateDepthStencil())) return E_FAIL;

	// 各種ステートの生成
	if (FAILED(CreateBlendStates())) return E_FAIL;
	if (FAILED(CreateDepthStates())) return E_FAIL;
	if (FAILED(CreateRasterizerStates())) return E_FAIL;
	if (FAILED(CreateSamplerStates())) return E_FAIL;

	// 白テクスチャの生成
	if (FAILED(CreateWhiteTexture())) return E_FAIL;

	// マテリアルの定数バッファの生成
	if (FAILED(CreateMaterialBuffer())) return E_FAIL;

	// 3D を描く画面と、画面全体の四角形の生成
	if (FAILED(CreateScreenTarget(m_sceneTarget))) return E_FAIL;
	if (FAILED(CreateScreenQuad())) return E_FAIL;

	// ビューポートの設定
	m_Viewport.TopLeftX = 0.0f;
	m_Viewport.TopLeftY = 0.0f;
	m_Viewport.Width = static_cast<float>(SCREEN_WIDTH);
	m_Viewport.Height = static_cast<float>(SCREEN_HEIGHT);
	m_Viewport.MinDepth = 0.0f;
	m_Viewport.MaxDepth = 1.0f;

	// 3D描画用シェーダーの読み込み
	m_pShader3D = std::make_unique<CShader>();
	if (FAILED(m_pShader3D->Init(m_pDevice.Get(), "data/SHADER/basic3d.hlsl"))) return E_FAIL;

	// 2D描画用シェーダーの読み込み
	m_pShader2D = std::make_unique<CShader>();
	if (FAILED(m_pShader2D->Init(m_pDevice.Get(), "data/SHADER/basic2d.hlsl"))) return E_FAIL;

	// エフェクト描画用シェーダーの読み込み
	m_pShaderEffect = std::make_unique<CShader>();
	if (FAILED(m_pShaderEffect->Init(m_pDevice.Get(), "data/SHADER/effect3d.hlsl"))) return E_FAIL;

	// パーティクル描画用シェーダーの読み込み
	m_pShaderParticle = std::make_unique<CShader>();
	if (FAILED(m_pShaderParticle->Init(m_pDevice.Get(), "data/SHADER/particle3d.hlsl"))) return E_FAIL;

	// GPUパーティクル用シェーダーの読み込み ( 描画・出す・動かす )
	m_pShaderGPUParticle = std::make_unique<CShader>();
	if (FAILED(m_pShaderGPUParticle->Init(m_pDevice.Get(), "data/SHADER/particle_gpu3d.hlsl"))) return E_FAIL;

	m_pComputeParticleEmit = std::make_unique<CComputeShader>();
	if (FAILED(m_pComputeParticleEmit->Init(m_pDevice.Get(), "data/SHADER/particle_gpu_cs.hlsl", "CSEmit"))) return E_FAIL;

	m_pComputeParticleUpdate = std::make_unique<CComputeShader>();
	if (FAILED(m_pComputeParticleUpdate->Init(m_pDevice.Get(), "data/SHADER/particle_gpu_cs.hlsl", "CSUpdate"))) return E_FAIL;

	// 画面全体に写すシェーダーの読み込み
	m_pShaderScreen = std::make_unique<CShader>();
	if (FAILED(m_pShaderScreen->Init(m_pDevice.Get(), "data/SHADER/screen.hlsl"))) return E_FAIL;

	// 光るメッシュ用シェーダーの読み込み
	m_pShaderMeshEffect = std::make_unique<CShader>();
	if (FAILED(m_pShaderMeshEffect->Init(m_pDevice.Get(), "data/SHADER/mesh_effect3d.hlsl"))) return E_FAIL;

	// 波打つ地面用シェーダーの読み込み
	m_pShaderFieldWave = std::make_unique<CShader>();
	if (FAILED(m_pShaderFieldWave->Init(m_pDevice.Get(), "data/SHADER/field_wave3d.hlsl"))) return E_FAIL;

	// モデルを映した画像を 2D に描くシェーダーの読み込み
	m_pShaderModelView = std::make_unique<CShader>();
	if (FAILED(m_pShaderModelView->Init(m_pDevice.Get(), "data/SHADER/model_view2d.hlsl"))) return E_FAIL;

	// キャラクターパネルのシェーダーの読み込み
	m_pShaderCharacterPanel = std::make_unique<CShader>();
	if (FAILED(m_pShaderCharacterPanel->Init(m_pDevice.Get(), "data/SHADER/character_panel2d.hlsl"))) return E_FAIL;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CRenderer::Uninit(void)
{
	// パイプラインに設定中のリソースを全て外してから破棄する
	if (m_pContext)
	{
		m_pContext->ClearState();
		m_pContext->Flush();
	}

	// シェーダーの破棄
	if (m_pShader3D)
	{
		m_pShader3D->Uninit();
		m_pShader3D.reset();
	}

	if (m_pShader2D)
	{
		m_pShader2D->Uninit();
		m_pShader2D.reset();
	}

	if (m_pShaderEffect)
	{
		m_pShaderEffect->Uninit();
		m_pShaderEffect.reset();
	}

	if (m_pShaderParticle)
	{
		m_pShaderParticle->Uninit();
		m_pShaderParticle.reset();
	}

	if (m_pShaderGPUParticle)
	{
		m_pShaderGPUParticle->Uninit();
		m_pShaderGPUParticle.reset();
	}

	m_pComputeParticleEmit.reset();
	m_pComputeParticleUpdate.reset();

	if (m_pShaderScreen)
	{
		m_pShaderScreen->Uninit();
		m_pShaderScreen.reset();
	}
	if (m_pShaderMeshEffect)
	{
		m_pShaderMeshEffect->Uninit();
		m_pShaderMeshEffect.reset();
	}
	if (m_pShaderFieldWave)
	{
		m_pShaderFieldWave->Uninit();
		m_pShaderFieldWave.reset();
	}
	if (m_pShaderModelView)
	{
		m_pShaderModelView->Uninit();
		m_pShaderModelView.reset();
	}
	if (m_pShaderCharacterPanel)
	{
		m_pShaderCharacterPanel->Uninit();
		m_pShaderCharacterPanel.reset();
	}

	// 3D を描く画面・画面全体の四角形の破棄
	m_sceneTarget = ScreenTarget();
	m_pScreenVtxBuffer.Reset();

	// 白テクスチャの破棄
	m_pWhiteTexture.Reset();

	// マテリアルの定数バッファの破棄
	m_pMaterialBuffer.Reset();

	// 各種ステートの破棄
	for (auto& pState : m_pSamplerState) pState.Reset();
	for (auto& pState : m_pRasterizerState) pState.Reset();
	for (auto& pState : m_pDepthState) pState.Reset();
	for (auto& pState : m_pBlendState) pState.Reset();

	// ビューの破棄
	m_pDepthStencilView.Reset();
	m_pRenderTargetView.Reset();

	// スワップチェーンの破棄
	m_pSwapChain.Reset();

	// デバイスコンテキスト・デバイスの破棄
	m_pContext.Reset();
	m_pDevice.Reset();
}
//=========================================================
// 更新処理
//=========================================================
void CRenderer::Update(void)
{
	// 全オブジェクトの更新処理
	CObjectManager::GetInstance()->Update();

	// ワイヤーフレームの切り替え ( F3でON / F4でOFF )
	CInputKeyboard* pKeyboard = CManager::GetInstance()->GetInputKeyboard();
	if (pKeyboard)
	{
		if (pKeyboard->GetTrigger(DIK_F3))
		{
			OnWireFrame();
		}
		else if (pKeyboard->GetTrigger(DIK_F4))
		{
			OffWireFrame();
		}
	}
}
//=========================================================
// 描画処理
//=========================================================
void CRenderer::Draw(void)
{
	// インスタンシングの描いた数を数え直す
	CInstancingRenderer::GetInstance()->BeginFrame();

	// 2D に映すモデルを、先に専用のテクスチャへ描いておく
	CModelViewComponent::DrawAllView();

	// 描画開始
	BeginRender();

	// カメラをセット
	CManager::GetInstance()->GetCamera()->SetCamera(m_pContext.Get());

	// ライトをセット
	CManager::GetInstance()->GetLight()->SetLight(m_pContext.Get());

	// 3D描画用シェーダーをセット
	m_pShader3D->Set(m_pContext.Get());

	// 3D のオブジェクトを描く画面へ描画 ( インスタンシングも描画番号ごとにここで描く )
	{
		CProfiler::CScope scope("オブジェクト描画");
		CObjectManager::GetInstance()->Draw(0, CGameObject::PRIORITY_UI);
	}

	// 光るモデル ( キャラクターの光・残像 ) を 3D の上に重ねる
	CGhostRenderer::GetInstance()->Draw();

	// 当たり判定の形を描画 ( オブジェクトの描画中にためた線 )
	CPhysicsDebugRenderer::GetInstance()->Draw();

	// 3D を描いた画面をバックバッファへ写す
	{
		CProfiler::CScope scope("画面へ写す");
		DrawSceneToBackBuffer();
	}

	// UI はバックバッファへ直接描く
	{
		CProfiler::CScope scope("UI描画");
		CObjectManager::GetInstance()->Draw(CGameObject::PRIORITY_UI, CGameObject::PRIORITY_MAX);
	}

	// シーンの描画処理
	CScene* pScene = CManager::GetInstance()->GetSceneRaw();
	if (pScene) pScene->Draw();

	// フェードは一番最後に描画
	CFade* pFade = CManager::GetInstance()->GetFade();
	if (pFade) pFade->Draw();

	// デバッグ表示
	CDebugproc::GetInstance()->Draw(0, 0);

	// 描画終了 ( 垂直同期の待ちも含む )
	{
		CProfiler::CScope scope("Present");
		EndRender();
	}
}
//=========================================================
// 描画開始処理
//=========================================================
void CRenderer::BeginRender(void)
{
	// 描画先は 3D を描く画面 ( 最後にバックバッファへ写す )
	ID3D11RenderTargetView* pRTV = m_sceneTarget.pRTV.Get();
	m_pContext->OMSetRenderTargets(1, &pRTV, m_pDepthStencilView.Get());

	// ビューポートの設定
	m_pContext->RSSetViewports(1, &m_Viewport);

	// 画面クリアと深度ステンシルのクリア
	m_pContext->ClearRenderTargetView(pRTV, m_BackBuffColor);
	m_pContext->ClearDepthStencilView(m_pDepthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

	SetDefaultState();
}
//=========================================================
// 標準のステート・テクスチャ・マテリアルにする
//=========================================================
void CRenderer::SetDefaultState(void)
{
	// 標準のステート
	SetBlendState(BLEND_ALPHA);
	SetDepthState(DEPTH_ENABLE);
	SetRasterizerState(RASTER_CULL_BACK);
	SetSamplerState(SAMPLER_LINEAR_WRAP, 0);

	// 標準のテクスチャ ( 白 )
	ID3D11ShaderResourceView* pWhite = m_pWhiteTexture.Get();
	m_pContext->PSSetShaderResources(0, 1, &pWhite);

	// 標準のマテリアル ( 白 )
	ID3D11Buffer* pMaterial = m_pMaterialBuffer.Get();
	m_pContext->PSSetConstantBuffers(RENDERERINFO::MaterialSlot, 1, &pMaterial);
	ResetMaterial();
}
//=========================================================
// 描画終了処理
//=========================================================
void CRenderer::EndRender(void)
{
	// バックバッファとフロントバッファの入れ替え
	HRESULT hr = m_pSwapChain->Present(1, 0);

	// デバイスロストの検知
	if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
	{
		MessageBox(nullptr, TEXT("描画デバイスが失われました。終了します。"), TEXT("エラー"), MB_OK | MB_ICONERROR);
		PostQuitMessage(0);
	}
}
//=========================================================
// デバイス・デバイスコンテキストの生成
//=========================================================
HRESULT CRenderer::CreateDevice(void)
{
	// 使用したい機能レベル
	const D3D_FEATURE_LEVEL featureLevels[] =
	{
		D3D_FEATURE_LEVEL_11_1,
		D3D_FEATURE_LEVEL_11_0,
	};

	// 描画処理をハードウェア(GPU)で行う 
	const D3D_DRIVER_TYPE driverTypes[] =
	{
		D3D_DRIVER_TYPE_HARDWARE,
		D3D_DRIVER_TYPE_WARP,
	};

	// BGRA対応
	const UINT baseFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

	for (D3D_DRIVER_TYPE driverType : driverTypes)
	{
		UINT flags = baseFlags;

#ifdef _DEBUG
		// デバッグレイヤー有効
		flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif // _DEBUG

		HRESULT hr = D3D11CreateDevice(
			nullptr,						// 使うGPU
			driverType,						// ドライバーの種類
			nullptr,						// ソフトウェアラスタライザ
			flags,							// 生成フラグ
			featureLevels,					// 機能レベルの候補
			_countof(featureLevels),		// 候補の数
			D3D11_SDK_VERSION,				// 必ずこれを指定
			&m_pDevice,						// 生成されたデバイス
			&m_FeatureLevel,				// 選ばれた機能レベル
			&m_pContext);					// 生成されたデバイスコンテキスト

#ifdef _DEBUG
		// デバッグレイヤーが入っていないPCもあるので、無しで再挑戦
		if (FAILED(hr))
		{
			OutputDebugString(TEXT("[CRenderer] デバッグレイヤー無しでデバイスを生成します\n"));

			hr = D3D11CreateDevice(nullptr, driverType, nullptr, baseFlags,
				featureLevels, _countof(featureLevels), D3D11_SDK_VERSION,
				&m_pDevice, &m_FeatureLevel, &m_pContext);
		}
#endif // _DEBUG

		// 生成できたら終了
		if (SUCCEEDED(hr)) return S_OK;
	}

	MessageBox(nullptr, TEXT("Direct3D11デバイスの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
	return E_FAIL;
}
//=========================================================
// スワップチェーンの生成
//=========================================================
HRESULT CRenderer::CreateSwapChain(HWND hWnd)
{
	// デバイスからDXGIファクトリーを辿って取得
	ComPtr<IDXGIDevice> pDxgiDevice;
	if (FAILED(m_pDevice.As(&pDxgiDevice))) return E_FAIL;

	ComPtr<IDXGIAdapter> pAdapter;
	if (FAILED(pDxgiDevice->GetAdapter(&pAdapter))) return E_FAIL;

	ComPtr<IDXGIFactory2> pFactory;
	if (FAILED(pAdapter->GetParent(IID_PPV_ARGS(&pFactory)))) return E_FAIL;

	// スワップチェーンの設定
	DXGI_SWAP_CHAIN_DESC1 desc = {};
	desc.Width = SCREEN_WIDTH;								// バックバッファの幅
	desc.Height = SCREEN_HEIGHT;							// バックバッファの高さ
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;				// バックバッファの形式
	desc.Stereo = FALSE;									// 立体視しない
	desc.SampleDesc.Count = 1;								// マルチサンプル無し
	desc.SampleDesc.Quality = 0;
	desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;		// 描画先として使う
	desc.BufferCount = 2;									// バックバッファの数
	desc.Scaling = DXGI_SCALING_STRETCH;					// ウィンドウサイズに合わせて引き伸ばす
	desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;		// フリップモデル
	desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	desc.Flags = 0;

	// スワップチェーンの生成
	HRESULT hr = pFactory->CreateSwapChainForHwnd(m_pDevice.Get(), hWnd, &desc, nullptr, nullptr, &m_pSwapChain);

	// 古いOS向け
	if (FAILED(hr))
	{
		desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
		hr = pFactory->CreateSwapChainForHwnd(m_pDevice.Get(), hWnd, &desc, nullptr, nullptr, &m_pSwapChain);
	}

	if (FAILED(hr))
	{
		MessageBox(hWnd, TEXT("スワップチェーンの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
		return E_FAIL;
	}

	// Alt+Enter の排他フルスクリーンを無効化
	pFactory->MakeWindowAssociation(hWnd, DXGI_MWA_NO_ALT_ENTER);

	return S_OK;
}
//=========================================================
// レンダーターゲットビューの生成
//=========================================================
HRESULT CRenderer::CreateRenderTarget(void)
{
	// バックバッファを取得
	ComPtr<ID3D11Texture2D> pBackBuffer;
	if (FAILED(m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer)))) return E_FAIL;

	// バックバッファへ描画するためのビューを生成
	if (FAILED(m_pDevice->CreateRenderTargetView(pBackBuffer.Get(), nullptr, &m_pRenderTargetView)))
	{
		MessageBox(nullptr, TEXT("レンダーターゲットビューの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
		return E_FAIL;
	}

	return S_OK;
}
//=========================================================
// 深度ステンシルの生成
//=========================================================
HRESULT CRenderer::CreateDepthStencil(void)
{
	// 深度ステンシル用テクスチャの設定
	D3D11_TEXTURE2D_DESC texDesc = {};
	texDesc.Width = SCREEN_WIDTH;							// バックバッファと同じ幅
	texDesc.Height = SCREEN_HEIGHT;							// バックバッファと同じ高さ
	texDesc.MipLevels = 1;
	texDesc.ArraySize = 1;
	texDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;			// 深度24bit・ステンシル8bit
	texDesc.SampleDesc.Count = 1;
	texDesc.SampleDesc.Quality = 0;
	texDesc.Usage = D3D11_USAGE_DEFAULT;
	texDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;			// 深度ステンシルとして使う
	texDesc.CPUAccessFlags = 0;
	texDesc.MiscFlags = 0;

	// 深度ステンシル用テクスチャの生成
	ComPtr<ID3D11Texture2D> pDepthTexture;
	if (FAILED(m_pDevice->CreateTexture2D(&texDesc, nullptr, &pDepthTexture))) return E_FAIL;

	// 深度ステンシルビューの生成
	if (FAILED(m_pDevice->CreateDepthStencilView(pDepthTexture.Get(), nullptr, &m_pDepthStencilView)))
	{
		MessageBox(nullptr, TEXT("深度ステンシルビューの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
		return E_FAIL;
	}

	return S_OK;
}
//=========================================================
// ブレンドの切り替え
//=========================================================
void CRenderer::SetBlendState(BLEND blend)
{
	if (blend < BLEND_NONE || blend >= BLEND_MAX) return;

	const float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	m_pContext->OMSetBlendState(m_pBlendState[blend].Get(), blendFactor, 0xffffffff);
}
//=========================================================
// ブレンドステートの生成
//=========================================================
HRESULT CRenderer::CreateBlendStates(void)
{
	// 種類ごとの設定
	struct BlendSetting
	{
		BOOL enable;
		D3D11_BLEND src;
		D3D11_BLEND dest;
		D3D11_BLEND_OP op;
	};

	const BlendSetting settings[BLEND_MAX] =
	{
		{ FALSE, D3D11_BLEND_ONE,		D3D11_BLEND_ZERO,			D3D11_BLEND_OP_ADD },			// 無し
		{ TRUE,  D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA,	D3D11_BLEND_OP_ADD },			// 半透明
		{ TRUE,  D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_ONE,			D3D11_BLEND_OP_ADD },			// 加算
		{ TRUE,  D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_ONE,			D3D11_BLEND_OP_REV_SUBTRACT },	// 減算
	};

	for (int nCnt = 0; nCnt < BLEND_MAX; nCnt++)
	{
		D3D11_BLEND_DESC desc = {};
		desc.AlphaToCoverageEnable = FALSE;
		desc.IndependentBlendEnable = FALSE;

		D3D11_RENDER_TARGET_BLEND_DESC& rt = desc.RenderTarget[0];
		rt.BlendEnable = settings[nCnt].enable;
		rt.SrcBlend = settings[nCnt].src;
		rt.DestBlend = settings[nCnt].dest;
		rt.BlendOp = settings[nCnt].op;
		rt.SrcBlendAlpha = D3D11_BLEND_ONE;
		rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
		rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
		rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

		if (FAILED(m_pDevice->CreateBlendState(&desc, &m_pBlendState[nCnt])))
		{
			MessageBox(nullptr, TEXT("ブレンドステートの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
			return E_FAIL;
		}
	}

	return S_OK;
}
//=========================================================
// 深度ステンシルの切り替え
//=========================================================
void CRenderer::SetDepthState(DEPTH depth)
{
	if (depth < DEPTH_ENABLE || depth >= DEPTH_MAX) return;

	m_pContext->OMSetDepthStencilState(m_pDepthState[depth].Get(), 0);
}
//=========================================================
// ラスタライザーの切り替え
//=========================================================
void CRenderer::SetRasterizerState(RASTERIZER raster)
{
	if (raster < RASTER_CULL_BACK || raster >= RASTER_MAX) return;

	// ワイヤーフレーム中は戻すために記録だけしておく
	m_CurrentRaster = raster;
	if (m_isWireFrame) raster = RASTER_WIREFRAME;

	m_pContext->RSSetState(m_pRasterizerState[raster].Get());
}
//=========================================================
// サンプラーの切り替え
//=========================================================
void CRenderer::SetSamplerState(SAMPLER sampler, UINT nSlot)
{
	if (sampler < SAMPLER_LINEAR_WRAP || sampler >= SAMPLER_MAX) return;

	ID3D11SamplerState* pSampler = m_pSamplerState[sampler].Get();
	m_pContext->PSSetSamplers(nSlot, 1, &pSampler);
}
//=========================================================
// ワイヤーフレーム開始
//=========================================================
void CRenderer::OnWireFrame(void)
{
	m_isWireFrame = true;
	m_pContext->RSSetState(m_pRasterizerState[RASTER_WIREFRAME].Get());
}
//=========================================================
// ワイヤーフレーム終了
//=========================================================
void CRenderer::OffWireFrame(void)
{
	m_isWireFrame = false;
	m_pContext->RSSetState(m_pRasterizerState[m_CurrentRaster].Get());
}
//=========================================================
// 深度ステンシルステートの生成
//=========================================================
HRESULT CRenderer::CreateDepthStates(void)
{
	// 種類ごとの設定
	const BOOL depthEnable[DEPTH_MAX] = { TRUE, TRUE, FALSE };
	const D3D11_DEPTH_WRITE_MASK writeMask[DEPTH_MAX] = { D3D11_DEPTH_WRITE_MASK_ALL, D3D11_DEPTH_WRITE_MASK_ZERO, D3D11_DEPTH_WRITE_MASK_ZERO };

	for (int nCnt = 0; nCnt < DEPTH_MAX; nCnt++)
	{
		D3D11_DEPTH_STENCIL_DESC desc = {};
		desc.DepthEnable = depthEnable[nCnt];
		desc.DepthWriteMask = writeMask[nCnt];
		desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

		// ステンシルは使わない
		desc.StencilEnable = FALSE;
		desc.StencilReadMask = D3D11_DEFAULT_STENCIL_READ_MASK;
		desc.StencilWriteMask = D3D11_DEFAULT_STENCIL_WRITE_MASK;
		desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
		desc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
		desc.BackFace = desc.FrontFace;

		if (FAILED(m_pDevice->CreateDepthStencilState(&desc, &m_pDepthState[nCnt])))
		{
			MessageBox(nullptr, TEXT("深度ステンシルステートの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
			return E_FAIL;
		}
	}

	return S_OK;
}
//=========================================================
// ラスタライザーステートの生成
//=========================================================
HRESULT CRenderer::CreateRasterizerStates(void)
{
	// 種類ごとの設定 ( 塗りつぶし, カリング )
	const D3D11_FILL_MODE fillModes[RASTER_MAX] = { D3D11_FILL_SOLID, D3D11_FILL_SOLID, D3D11_FILL_WIREFRAME };
	const D3D11_CULL_MODE cullModes[RASTER_MAX] = { D3D11_CULL_BACK, D3D11_CULL_NONE, D3D11_CULL_NONE };

	for (int nCnt = 0; nCnt < RASTER_MAX; nCnt++)
	{
		D3D11_RASTERIZER_DESC desc = {};
		desc.FillMode = fillModes[nCnt];
		desc.CullMode = cullModes[nCnt];
		desc.FrontCounterClockwise = FALSE;
		desc.DepthClipEnable = TRUE;

		if (FAILED(m_pDevice->CreateRasterizerState(&desc, &m_pRasterizerState[nCnt])))
		{
			MessageBox(nullptr, TEXT("ラスタライザーステートの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
			return E_FAIL;
		}
	}

	return S_OK;
}
//=========================================================
// サンプラーステートの生成
//=========================================================
HRESULT CRenderer::CreateSamplerStates(void)
{
	// 種類ごとの設定
	const D3D11_FILTER filters[SAMPLER_MAX] = { D3D11_FILTER_MIN_MAG_MIP_LINEAR, D3D11_FILTER_MIN_MAG_MIP_LINEAR, D3D11_FILTER_MIN_MAG_MIP_POINT };
	const D3D11_TEXTURE_ADDRESS_MODE address[SAMPLER_MAX] = { D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_WRAP };

	for (int nCnt = 0; nCnt < SAMPLER_MAX; nCnt++)
	{
		D3D11_SAMPLER_DESC desc = {};
		desc.Filter = filters[nCnt];
		desc.AddressU = address[nCnt];
		desc.AddressV = address[nCnt];
		desc.AddressW = address[nCnt];
		desc.MipLODBias = 0.0f;
		desc.MaxAnisotropy = 1;
		desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
		desc.MinLOD = 0.0f;
		desc.MaxLOD = D3D11_FLOAT32_MAX;

		if (FAILED(m_pDevice->CreateSamplerState(&desc, &m_pSamplerState[nCnt])))
		{
			MessageBox(nullptr, TEXT("サンプラーステートの生成に失敗しました"), TEXT("エラー"), MB_OK | MB_ICONERROR);
			return E_FAIL;
		}
	}

	return S_OK;
}
//=========================================================
// 白テクスチャの生成 
//=========================================================
HRESULT CRenderer::CreateWhiteTexture(void)
{
	// テクスチャ無しでも色とテクスチャで同じ処理ができるように白を用意する
	const UINT white = 0xffffffff;

	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = 1;
	desc.Height = 1;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = &white;
	initData.SysMemPitch = sizeof(white);

	ComPtr<ID3D11Texture2D> pTexture;
	if (FAILED(m_pDevice->CreateTexture2D(&desc, &initData, &pTexture))) return E_FAIL;
	if (FAILED(m_pDevice->CreateShaderResourceView(pTexture.Get(), nullptr, &m_pWhiteTexture))) return E_FAIL;

	return S_OK;
}
//=========================================================
// マテリアルの設定
//=========================================================
void CRenderer::SetMaterial(const D3DXCOLOR& diffuse, const D3DXCOLOR& emissive)
{
	MaterialBuffer buffer;
	buffer.Diffuse = diffuse;
	buffer.Emissive = emissive;

	m_pContext->UpdateSubresource(m_pMaterialBuffer.Get(), 0, nullptr, &buffer, 0, 0);
}
//=========================================================
// マテリアルの定数バッファの生成
//=========================================================
HRESULT CRenderer::CreateMaterialBuffer(void)
{
	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(MaterialBuffer);
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

	return m_pDevice->CreateBuffer(&desc, nullptr, &m_pMaterialBuffer);
}
//=========================================================
// 画面と同じ大きさの描画先テクスチャを作る
//=========================================================
HRESULT CRenderer::CreateScreenTarget(ScreenTarget& outTarget)
{
	outTarget = ScreenTarget();

	// 描き込めて、シェーダーで読めるテクスチャ ( バックバッファと同じ形式 )
	D3D11_TEXTURE2D_DESC texDesc = {};
	texDesc.Width = SCREEN_WIDTH;
	texDesc.Height = SCREEN_HEIGHT;
	texDesc.MipLevels = 1;
	texDesc.ArraySize = 1;
	texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	texDesc.SampleDesc.Count = 1;
	texDesc.Usage = D3D11_USAGE_DEFAULT;
	texDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	if (FAILED(m_pDevice->CreateTexture2D(&texDesc, nullptr, &outTarget.pTexture))) return E_FAIL;

	if (FAILED(m_pDevice->CreateRenderTargetView(outTarget.pTexture.Get(), nullptr, &outTarget.pRTV))) return E_FAIL;
	if (FAILED(m_pDevice->CreateShaderResourceView(outTarget.pTexture.Get(), nullptr, &outTarget.pSRV))) return E_FAIL;

	return S_OK;
}
//=========================================================
// 画面全体の四角形を作る ( 座標は -1～1 の画面座標そのまま )
//=========================================================
HRESULT CRenderer::CreateScreenQuad(void)
{
	VERTEX_3D aVtx[4] = {};
	aVtx[0].pos = D3DXVECTOR3(-1.0f, 1.0f, 0.0f);
	aVtx[1].pos = D3DXVECTOR3(1.0f, 1.0f, 0.0f);
	aVtx[2].pos = D3DXVECTOR3(-1.0f, -1.0f, 0.0f);
	aVtx[3].pos = D3DXVECTOR3(1.0f, -1.0f, 0.0f);
	aVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
	aVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
	aVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
	aVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);
	for (auto& vtx : aVtx)
	{
		vtx.nor = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
		vtx.col = COLOR_WHITE;
	}

	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(aVtx);
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = aVtx;
	return m_pDevice->CreateBuffer(&desc, &initData, &m_pScreenVtxBuffer);
}
//=========================================================
// 好きな大きさの描画先テクスチャを作る
//=========================================================
HRESULT CRenderer::CreateViewTarget(UINT nWidth, UINT nHeight, ViewTarget& outTarget)
{
	outTarget = ViewTarget();
	if (nWidth == 0 || nHeight == 0) return E_FAIL;

	// 色を描くテクスチャ ( 背景を透明にしたいので、透明度を持つ形式 )
	D3D11_TEXTURE2D_DESC texDesc = {};
	texDesc.Width = nWidth;
	texDesc.Height = nHeight;
	texDesc.MipLevels = 1;
	texDesc.ArraySize = 1;
	texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	texDesc.SampleDesc.Count = 1;
	texDesc.Usage = D3D11_USAGE_DEFAULT;
	texDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	if (FAILED(m_pDevice->CreateTexture2D(&texDesc, nullptr, &outTarget.pTexture))) return E_FAIL;
	if (FAILED(m_pDevice->CreateRenderTargetView(outTarget.pTexture.Get(), nullptr, &outTarget.pRTV))) return E_FAIL;
	if (FAILED(m_pDevice->CreateShaderResourceView(outTarget.pTexture.Get(), nullptr, &outTarget.pSRV))) return E_FAIL;

	// 奥行き ( 色のテクスチャと同じ大きさでないと一緒に使えない )
	texDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	texDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	ComPtr<ID3D11Texture2D> pDepthTexture;
	if (FAILED(m_pDevice->CreateTexture2D(&texDesc, nullptr, &pDepthTexture))) return E_FAIL;
	if (FAILED(m_pDevice->CreateDepthStencilView(pDepthTexture.Get(), nullptr, &outTarget.pDSV))) return E_FAIL;

	outTarget.nWidth = nWidth;
	outTarget.nHeight = nHeight;

	return S_OK;
}
//=========================================================
// 描画先をこのテクスチャにして、消してから描き始める
//=========================================================
void CRenderer::BeginView(const ViewTarget& target, const D3DXCOLOR& clearCol)
{
	// 標準の状態にする ( 前のフレームで読んでいたテクスチャもここで外れる )
	SetDefaultState();

	// 描画先を変える
	ID3D11RenderTargetView* pRTV = target.pRTV.Get();
	m_pContext->OMSetRenderTargets(1, &pRTV, target.pDSV.Get());

	// 描く範囲もテクスチャの大きさに合わせる
	D3D11_VIEWPORT viewport = {};
	viewport.Width = static_cast<float>(target.nWidth);
	viewport.Height = static_cast<float>(target.nHeight);
	viewport.MaxDepth = 1.0f;
	m_pContext->RSSetViewports(1, &viewport);

	// 色と奥行きを消す
	m_pContext->ClearRenderTargetView(pRTV, clearCol);
	m_pContext->ClearDepthStencilView(target.pDSV.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}
//=========================================================
// テクスチャを画面全体に描く
//=========================================================
void CRenderer::DrawFullScreen(ID3D11ShaderResourceView* pSRV, CShader* pShader)
{
	if (pSRV == nullptr || m_pScreenVtxBuffer.Get() == nullptr) return;

	// シェーダー ( 無ければ写すだけ )
	if (pShader == nullptr) pShader = m_pShaderScreen.get();
	pShader->Set(m_pContext.Get());

	// ワイヤーフレーム中でも画面全体は普通に描く
	m_pContext->RSSetState(m_pRasterizerState[RASTER_CULL_NONE].Get());
	SetDepthState(DEPTH_DISABLE);
	SetSamplerState(SAMPLER_LINEAR_CLAMP, 0);

	m_pContext->PSSetShaderResources(0, 1, &pSRV);

	UINT stride = sizeof(VERTEX_3D);
	UINT offset = 0;
	ID3D11Buffer* pVtxBuffer = m_pScreenVtxBuffer.Get();
	m_pContext->IASetVertexBuffers(0, 1, &pVtxBuffer, &stride, &offset);
	m_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	m_pContext->Draw(4, 0);

	// 描画先に戻す時にぶつからないように外す ( 代わりに白 )
	ID3D11ShaderResourceView* pWhite = m_pWhiteTexture.Get();
	m_pContext->PSSetShaderResources(0, 1, &pWhite);

	// 標準のステートに戻す
	SetRasterizerState(RASTER_CULL_BACK);
	SetDepthState(DEPTH_ENABLE);
	SetSamplerState(SAMPLER_LINEAR_WRAP, 0);
}
//=========================================================
// 3D を描いた画面をバックバッファへ写す
//=========================================================
void CRenderer::DrawSceneToBackBuffer(void)
{
	// ブラーをかける ( かけない時は 3D を描いた画面のまま )
	ID3D11ShaderResourceView* pScreen = CBlurRenderer::GetInstance()->Apply(m_sceneTarget.pSRV.Get());

	// 描画先をバックバッファへ ( 深度は UI 用にそのまま使う )
	ID3D11RenderTargetView* pRTV = m_pRenderTargetView.Get();
	m_pContext->OMSetRenderTargets(1, &pRTV, m_pDepthStencilView.Get());

	// 上書きで写す ( 頼まれていれば、画面の色を変えてスピードラインを足す )
	SetBlendState(BLEND_NONE);
	DrawFullScreen(pScreen, CScreenEffectRenderer::GetInstance()->Prepare());
	SetBlendState(BLEND_ALPHA);
}
