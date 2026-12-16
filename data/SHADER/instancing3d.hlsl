//=========================================================
//
// インスタンシング3D描画シェーダー [ instancing3d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : 同じモデルをまとめて描く
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 1体ごとのデータ
//*********************************************************
struct INSTANCE_DATA
{
    matrix World; // ワールド行列
    float4 Color; // モデル全体に掛ける色
};

StructuredBuffer<INSTANCE_DATA> g_Instances : register(t1); // 1体ごとのデータの配列

// 配列の開始位置 ( SV_InstanceID は描画ごとに0からなので )
cbuffer InstanceOffsetBuffer : register(b4)
{
    uint InstanceOffset; // 開始位置
    uint3 Padding; // 16バイトに合わせる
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
    uint instanceID : SV_InstanceID; // 何体目か
};

// 頂点シェーダーの出力
struct PS_INPUT
{
    float4 pos : SV_POSITION; // 変換後の座標
    float3 nor : NORMAL; // ワールド空間の法線
    float4 col : COLOR; // 頂点カラー × 1体ごとの色
    float2 tex : TEXCOORD0; // テクスチャ座標
};

//=========================================================
// 頂点シェーダー
//=========================================================
PS_INPUT VSMain(VS_INPUT input)
{
    PS_INPUT output;

    // 自分の番号のデータを読む
    INSTANCE_DATA instance = g_Instances[InstanceOffset + input.instanceID];

	// 座標変換
    float4 pos = float4(input.pos, 1.0f);
    pos = mul(pos, instance.World);
    pos = mul(pos, View);
    pos = mul(pos, Projection);
    output.pos = pos;

	// 法線をワールド空間へ
    output.nor = normalize(mul(float4(input.nor, 0.0f), instance.World).xyz);

	// 1体ごとの色を掛けて渡す
    output.col = input.col * instance.Color;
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
		// 面がライトの方を向いているほど明るい
        float fDot = saturate(dot(nor, -LightDir[nCnt].xyz));
        light += LightDiffuse[nCnt].rgb * fDot;
    }

	// 明るさは1を超えないようにする
    col.rgb *= saturate(light);

	// 自己発光はライトに関係なく足す
    col.rgb = saturate(col.rgb + MatEmissive.rgb);

    return col;
}