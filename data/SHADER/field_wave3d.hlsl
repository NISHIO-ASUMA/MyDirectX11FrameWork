//=========================================================
//
// 波打つ地面の描画シェーダー [ field_wave3d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : 波の高さと法線を頂点シェーダーで計算する
//        WaveHeight の式は CMeshFieldComponent::CalcWave と必ず合わせること
//        色の付け方は basic3d.hlsl と同じ
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 定数
//*********************************************************
#define MAX_WAVE (16)	// 波の最大数 ( C++の Mesh::MAX_WAVE と合わせる )
static const float PI2 = 6.28318530718f;

//*********************************************************
// 波の値
//*********************************************************
struct WAVE
{
    float2 center; // 中心 ( ローカルの XZ )
    float front; // 先頭までの距離
    float range; // 波全体の長さ
    float waveLength; // 波1つの長さ
    float height; // 今の高さ
    float2 padding; // 16バイトに合わせる
};

cbuffer WaveBuffer : register(b9)
{
    int WaveNum; // 波の数
    float WavePadding; // 16バイトに合わせる
    float2 BlockSize; // 1マスの大きさ
    WAVE Waves[MAX_WAVE]; // 波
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
    float3 nor : NORMAL; // ワールド空間の法線
    float4 col : COLOR; // 頂点カラー
    float2 tex : TEXCOORD0; // テクスチャ座標
};

//*********************************************************
// その場所の波の高さ ( 全部の波を足す )
//*********************************************************
float WaveHeight(float2 xz)
{
    float fSum = 0.0f;

    [loop]
    for (int nCnt = 0; nCnt < WaveNum; nCnt++)
    {
        WAVE wave = Waves[nCnt];

        // 先頭からどれだけ後ろか ( 波の外は 0 )
        float fBehind = wave.front - length(xz - wave.center);
        float fInside = (fBehind > 0.0f && fBehind < wave.range) ? 1.0f : 0.0f;

        float fShape = sin(PI2 * fBehind / wave.waveLength);
        float fFront = min(fBehind / (wave.waveLength * 0.25f), 1.0f);
        float fTail = 1.0f - fBehind / wave.range;

        fSum += wave.height * fShape * fFront * fTail * fInside;
    }

    return fSum;
}

//=========================================================
// 頂点シェーダー
//=========================================================
PS_INPUT VSMain(VS_INPUT input)
{
    PS_INPUT output;

    // 波の高さを足す
    float3 local = input.pos;
    local.y += WaveHeight(input.pos.xz);

    // 座標変換
    float4 pos = float4(local, 1.0f);
    pos = mul(pos, World);
    pos = mul(pos, View);
    pos = mul(pos, Projection);
    output.pos = pos;

    // 隣のマスとの高さの差から波の傾きを出す
    float2 slope;
    slope.x = (WaveHeight(input.pos.xz + float2(BlockSize.x, 0.0f)) - WaveHeight(input.pos.xz - float2(BlockSize.x, 0.0f))) / (BlockSize.x * 2.0f);
    slope.y = (WaveHeight(input.pos.xz + float2(0.0f, BlockSize.y)) - WaveHeight(input.pos.xz - float2(0.0f, BlockSize.y))) / (BlockSize.y * 2.0f);

    // 元の起伏の法線に波の傾きを足す ( 裏向きの法線にも対応 )
    float3 nor = input.nor;
    nor.xz -= slope * nor.y;

    // 法線をワールド空間へ
    output.nor = normalize(mul(float4(nor, 0.0f), World).xyz);

    // そのまま渡す
    output.col = input.col;
    output.tex = input.tex;

    return output;
}

//=========================================================
// ピクセルシェーダー
//=========================================================
float4 PSMain(PS_INPUT input) : SV_TARGET
{
    // 頂点カラー × マテリアル × テクスチャ
    float4 col = input.col * MatDiffuse * g_Texture.Sample(g_Sampler, input.tex);

    // ライティング ( 環境光 + 各ライトの明るさ )
    float3 nor = normalize(input.nor);
    float3 light = LightAmbient.rgb;

    [unroll]
    for (int nCnt = 0; nCnt < MAX_LIGHT; nCnt++)
    {
        // 面がライトの方を向いているほど明るい ( 裏側は0 )
        float fDot = saturate(dot(nor, -LightDir[nCnt].xyz));
        light += LightDiffuse[nCnt].rgb * fDot;
    }

    // 明るさは1を超えないようにする
    col.rgb *= saturate(light);

    // 自己発光はライトに関係なく足す
    col.rgb = saturate(col.rgb + MatEmissive.rgb);

    return col;
}
