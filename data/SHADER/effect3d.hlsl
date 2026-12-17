//=========================================================
//
// エフェクト描画シェーダー [ effect3d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : ビルボードなどのエフェクト用 ( ライトの影響を受けない )
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// エフェクトの値
//*********************************************************
cbuffer EffectBuffer : register(b5)
{
    float4 EffectColor; // 全体に掛ける色
    float4 EffectUV; // xy:左上 zw:大きさ ( 連番画像の1コマなど )
    float AlphaClip; // これ以下の透明度のピクセルは描かない
    float3 EffectPadding; // 16バイトに合わせる
};

//*********************************************************
// 入出力構造体
//*********************************************************

// 頂点シェーダーの入力
struct VS_INPUT
{
    float3 pos : POSITION; // 座標
    float3 nor : NORMAL; // 法線
    float4 col : COLOR; // 頂点カラー
    float2 tex : TEXCOORD0; // テクスチャ座標
};

// 頂点シェーダーの出力
struct PS_INPUT
{
    float4 pos : SV_POSITION; // 変換後の座標
    float4 col : COLOR; // 色
    float2 tex : TEXCOORD0; // テクスチャ座標
};

//=========================================================
// 頂点シェーダー
//=========================================================
PS_INPUT VSMain(VS_INPUT input)
{
    PS_INPUT output;

    // 座標変換
    float4 pos = float4(input.pos, 1.0f);
    pos = mul(pos, World);
    pos = mul(pos, View);
    pos = mul(pos, Projection);
    output.pos = pos;

    // 色と UV
    output.col = input.col * EffectColor;
    output.tex = input.tex * EffectUV.zw + EffectUV.xy;

    return output;
}

//=========================================================
// ピクセルシェーダー
//=========================================================
float4 PSMain(PS_INPUT input) : SV_TARGET
{
    float4 col = input.col * g_Texture.Sample(g_Sampler, input.tex);

    // αテストの作成
    clip(col.a - AlphaClip);

    return col;
}
