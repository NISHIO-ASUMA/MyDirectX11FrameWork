//=========================================================
//
// シェーダー共通定義 [ common.hlsli ]
// Author : Asuma Nishio
//
// NOTE : 全てのシェーダーから #include して使う
//        スロット番号 ( b0, b1 ... ) は C++側と必ず合わせること
//        行列は C++側で転置してから定数バッファに入れること
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#ifndef COMMON_HLSLI
#define COMMON_HLSLI

//*********************************************************
// 定数
//*********************************************************
static const float2 SCREEN_SIZE = float2(1280.0f, 720.0f);

//*********************************************************
// 定数バッファ
//*********************************************************

// カメラ
cbuffer CameraBuffer : register(b0)
{
    matrix View; // ビュー行列
    matrix Projection; // プロジェクション行列
};

// ワールド
cbuffer WorldBuffer : register(b1)
{
    matrix World; // ワールド行列
};

// ライト ( 毎フレーム CLight が更新 )
#define MAX_LIGHT (3)	// ライトの数 ( C++の CLight::NUMLIGHT と合わせる )
cbuffer LightBuffer : register(b2)
{
	float4 LightDir[MAX_LIGHT];		// 向き ( xyz )
	float4 LightDiffuse[MAX_LIGHT];	// 色
	float4 LightAmbient;			// 環境光
};

// マテリアル ( CRenderer::SetMaterial で更新 )
cbuffer MaterialBuffer : register(b3)
{
	float4 MatDiffuse;	// 拡散色
	float4 MatEmissive;	// 自己発光色
};

//*********************************************************
// テクスチャ
//*********************************************************
Texture2D g_Texture : register(t0); // テクスチャ
SamplerState g_Sampler : register(s0); // サンプラー

#endif // COMMON_HLSLI
