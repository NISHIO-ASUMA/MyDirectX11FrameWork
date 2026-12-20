//=========================================================
//
// 画面のブラーシェーダー [ blur.hlsl ]
// Author : Asuma Nishio
//
// NOTE : フィードバックエフェクト。今の画面に、前のフレームの画面を拡大して重ねる
//        結果は次のフレームの「前の画面」になるので、残像が少しずつ外へ流れて消えていく
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 前のフレームの画面
//*********************************************************
Texture2D g_PrevTexture : register(t1);

//*********************************************************
// ブラーの値
//*********************************************************
cbuffer BlurBuffer : register(b7)
{
    float2 BlurCenter; // 流れの中心 ( 左上 0,0 / 右下 1,1 )
    float BlurScale; // 前の画面の拡大率
    float BlurAlpha; // 前の画面を残す強さ
};

//*********************************************************
// 入出力構造体
//*********************************************************

// 頂点シェーダーの入力 ( VERTEX_3D と同じ / 法線・色は使わない )
struct VS_INPUT
{
    float3 pos : POSITION; // 座標 ( -1～1 )
    float3 nor : NORMAL; // 法線
    float4 col : COLOR; // 頂点カラー
    float2 tex : TEXCOORD0; // テクスチャ座標
};

// 頂点シェーダーの出力
struct PS_INPUT
{
    float4 pos : SV_POSITION; // 画面座標
    float2 tex : TEXCOORD0; // テクスチャ座標
};

//=========================================================
// 頂点シェーダー
//=========================================================
PS_INPUT VSMain(VS_INPUT input)
{
    PS_INPUT output;
    output.pos = float4(input.pos.xy, 0.0f, 1.0f);
    output.tex = input.tex;
    return output;
}

//=========================================================
// ピクセルシェーダー
//=========================================================
float4 PSMain(PS_INPUT input) : SV_TARGET
{
    // 今の画面
    float3 now = g_Texture.Sample(g_Sampler, input.tex).rgb;

    // 前の画面 ( 中心に近い所を読むと、拡大して見える )
    float2 prevUV = BlurCenter + (input.tex - BlurCenter) / BlurScale;
    float3 prev = g_PrevTexture.Sample(g_Sampler, prevUV).rgb;

    // 前の画面を BlurAlpha の強さで残す
    return float4(lerp(now, prev, BlurAlpha), 1.0f);
}
