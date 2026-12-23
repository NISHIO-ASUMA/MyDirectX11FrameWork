//=========================================================
//
// 画面全体の演出シェーダー [ screen_effect.hlsl ]
// Author : Asuma Nishio
//
// NOTE : 3D を描いた画面をバックバッファへ写す時に、色と線を足す ( UI には掛からない )
//        1. 画面の色を薄くして、決めた色に寄せて、少し暗くする
//        2. 中心から外へ向かう光の線 ( スピードライン ) を足す
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 演出の値 ( CScreenEffectRenderer が毎フレーム入れる )
//*********************************************************
cbuffer ScreenEffectBuffer : register(b12)
{
    float4 TintColor; // 寄せる色
    float4 LineColor; // スピードラインの色
    float2 Center; // スピードラインの中心 ( 画面の 0～1 )
    float ColorRate; // 色を変える強さ ( 0～1 )
    float LineRate; // スピードラインの強さ ( 0～1 )
    float Gray; // 色を薄くする割合 ( 0～1 )
    float Dark; // 暗くする割合 ( 0～1 )
    float LineNum; // スピードラインの数 ( 1周を分ける数。整数 )
    float LineSeed; // 線の並びを決める値 ( 変えると線がちらつく )
};

//*********************************************************
// 入出力構造体
//*********************************************************

// 頂点シェーダーの入力 ( 法線・色は使わない )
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
// 0～1 のばらばらな値 ( 同じ値を入れると同じ答えになる )
//=========================================================
float Random(float2 value)
{
    return frac(sin(dot(value, float2(12.9898f, 78.233f))) * 43758.5453f);
}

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
    float3 col = g_Texture.Sample(g_Sampler, input.tex).rgb;

    //----------------------
    // 1. 画面の色
    //----------------------
    float bright = dot(col, float3(0.3f, 0.59f, 0.11f));

    // 色を薄くしてから、決めた色を掛ける
    float3 graded = lerp(col, bright.xxx, Gray) * TintColor.rgb;

    // 暗くする ( 明るい所は暗くしないので、火花や光が目立つ )
    graded *= 1.0f - Dark * (1.0f - smoothstep(0.55f, 0.95f, bright));

    // 明るい所は元の色も残す
    graded = lerp(graded, col, smoothstep(0.6f, 1.0f, bright) * 0.7f);
    col = lerp(col, graded, ColorRate);

    //----------------------
    // 2. スピードライン
    //----------------------
    // 中心からの向きと距離 ( 横長の画面でも円になるように直す )
    float2 pos = (input.tex - Center) * float2(SCREEN_SIZE.x / SCREEN_SIZE.y, 1.0f);
    float len = length(pos);
    float angle = (atan2(pos.y, pos.x + 0.00001f) / 6.2832f + 0.5f) * LineNum;

    // 1周を細かく分けて、選ばれた所だけに線を出す
    float id = floor(angle);
    float isLine = step(0.62f, Random(float2(id, LineSeed)));

    // 線の真ん中ほど明るい。始まる距離と太さは線ごとに変える
    float width = lerp(0.12f, 0.5f, Random(float2(id, LineSeed + 7.0f)));
    float side = abs(frac(angle) - 0.5f);
    float start = lerp(0.28f, 0.62f, Random(float2(id, LineSeed + 13.0f)));
    float shape = smoothstep(width, 0.0f, side) * smoothstep(start, start + 0.4f, len);

    col += LineColor.rgb * shape * isLine * LineRate;

    return float4(saturate(col), 1.0f);
}
