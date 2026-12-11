//=========================================================
//
// プリコンパイルヘッダー [ pch.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// Windows関連
//*********************************************************
#ifndef NOMINMAX
#define NOMINMAX					// min / max マクロを無効化 
#endif
#include <windows.h>
#include <mmsystem.h>				// timeGetTime / timeBeginPeriod
#include <tchar.h>					// TEXT() / _stprintf_s ( MultiByte・Unicode 両対応 )

//*********************************************************
// DirectX11関連
//*********************************************************
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <wrl/client.h>

//*********************************************************
// 入力関連
//*********************************************************
#define DIRECTINPUT_VERSION (0x0800)
#include <dinput.h>
#include <Xinput.h>

//*********************************************************
// 標準ライブラリ
//*********************************************************
#include <assert.h>
#include <stdlib.h>
#include <cstdio>
#include <time.h>
#include <crtdbg.h>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <list>
#include <unordered_map>
#include <algorithm>

//*********************************************************
// ライブラリのリンク宣言
//*********************************************************
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"d3dcompiler.lib")
#pragma comment(lib,"dxguid.lib")
#pragma comment(lib,"winmm.lib")
#pragma comment(lib,"dinput8.lib")
#pragma comment(lib,"xinput.lib")

//*********************************************************
// COMスマートポインタ ( Release忘れ防止 )
//*********************************************************
using Microsoft::WRL::ComPtr;

//*********************************************************
// D3DX互換数学ライブラリ ( D3DXVECTOR3 → XMFLOAT3 ラッパー )
//*********************************************************
#include "math/convertmath.h"
#include "utility/jolt_converter.h"

//*********************************************************
// システムマクロ定義
//*********************************************************
#define SCREEN_WIDTH (1280)								// ゲーム画面の幅
#define SCREEN_HEIGHT (720)								// ゲーム画面の高さ
#define CLASS_NAME TEXT("WindowClass")					// ウインドウクラスの名前
#define WINDOW_NAME TEXT("DirectX11フレームワーク")		// ウインドウの名前

//*********************************************************
// クリア変数マクロ定義
//*********************************************************
#define VECTOR2_NULL (D3DXVECTOR2(0.0f, 0.0f))				// VECTOR2座標初期化
#define VECTOR3_NULL (D3DXVECTOR3(0.0f, 0.0f, 0.0f))		// VECTOR3座標初期化
#define VECTOR4_NULL (D3DXVECTOR4(0.0f, 0.0f, 0.0f, 0.0f))	// VECTOR4座標初期化
#define INITSCALE (D3DXVECTOR3(1.0f, 1.0f, 1.0f))			// 初期拡大率
#define CENTERPOS (D3DXVECTOR3(640.0f, 360.0f, 0.0f))		// 画面の中心座標
#define QUATERNION_NULL (D3DXQUATERNION(0.0f, 0.0f, 0.0f, 1.0f))	// クォータニオン初期化
#define HALFWIDTH (SCREEN_WIDTH * 0.5f)						// スクリーンの横幅の半分
#define HALFHEIGHT (SCREEN_HEIGHT * 0.5f)					// スクリーンの高さの半分
#define HALF (0.5f)											// 半分の値
#define BASEVERTEX (4)										// 基準頂点数
#define MAX_WORD (256)										// 最大文字列数

//*********************************************************
// カラーマクロ定義
//*********************************************************
#define COLOR_NULL	 (D3DXCOLOR(0.0f, 0.0f, 0.0f, 0.0f))		// 完全透明
#define COLOR_CLEAR  (D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.0f))		// 色初期化
#define COLOR_HALFVALUE (D3DXCOLOR(0.5f, 0.5f, 0.5f, 0.5f))		// 半透明の色

#define COLOR_BLACK  (D3DXCOLOR(0.0f, 0.0f, 0.0f, 1.0f))		// 黒
#define COLOR_WHITE  (D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f))		// 白
#define COLOR_RED	 (D3DXCOLOR(1.0f, 0.0f, 0.0f, 1.0f))		// 赤
#define COLOR_GREEN  (D3DXCOLOR(0.0f, 1.0f, 0.0f, 1.0f))		// 緑
#define COLOR_YERROW (D3DXCOLOR(1.0f, 1.0f, 0.0f, 1.0f))		// 黄色
#define COLOR_BLUE	 (D3DXCOLOR(0.0f, 0.0f, 1.0f, 1.0f))		// 青
#define COLOR_PURPLE (D3DXCOLOR(1.0f, 0.0f, 1.0f, 1.0f))		// 紫
#define COLOR_GLAY	 (D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.4f))		// グレー

//*********************************************************
// 頂点構造体
//*********************************************************
struct VERTEX_3D
{
	D3DXVECTOR3 pos;	// 座標
	D3DXVECTOR3 nor;	// 法線
	D3DXCOLOR col;		// 頂点カラー
	D3DXVECTOR2 tex;	// テクスチャ座標
};
static_assert(sizeof(VERTEX_3D) == 48, "VERTEX_3D のサイズがシェーダーと合いません");
