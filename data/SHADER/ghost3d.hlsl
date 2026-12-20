//=========================================================
//
// 光るモデルの描画シェーダー [ ghost3d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : キャラクターが光る演出・残像用。テクスチャもライトも使わない1色
//        面がカメラから見て横を向いている所 ( 輪郭 ) ほど明るくする ( リムライト )
//        面を法線の向きに少し膨らませるので、元のモデルに重ねてもちらつかない
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 1体ごとのデータ ( C++ の CGhostRenderer::GHOST_DATA と合わせる )
//*********************************************************
struct GHOST_DATA
{
    matrix World; // ワールド行列
    float4 Color; // 色 ( 透明度は強さ )
    float4 Param; // x:膨らませる量 y:輪郭の光の細さ z:真ん中の明るさ w:使わない
};

StructuredBuffer<GHOST_DATA> g_Ghosts : register(t1); // 1体ごとのデータの配列

// 配列の開始位置 ( SV_InstanceID は描画ごとに0からなので )
cbuffer GhostOffsetBuffer : register(b4)
{
    uint GhostOffset; // 開始位置
    uint3 GhostPadding; // 16バイトに合わせる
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
    float3 norV : NORMAL; // カメラから見た法線
    float3 posV : TEXCOORD0; // カメラから見た位置
    nointerpolation float4 col : COLOR; // 色
    nointerpolation float2 param : TEXCOORD1; // x:輪郭の光の細さ y:真ん中の明るさ
};

//=========================================================
// 頂点シェーダー
//=========================================================
PS_INPUT VSMain(VS_INPUT input)
{
    PS_INPUT output;

    uint index = GhostOffset + input.instanceID;
    GHOST_DATA ghost = g_Ghosts[index];

    // ワールド空間の法線
    float3 nor = normalize(mul(float4(input.nor, 0.0f), ghost.World).xyz);

    // 法線の向きに少し膨らませる
    float4 pos = mul(float4(input.pos, 1.0f), ghost.World);
    pos.xyz += nor * ghost.Param.x;

    // カメラから見た位置・法線
    float4 posV = mul(pos, View);
    output.posV = posV.xyz;
    output.norV = mul(float4(nor, 0.0f), View).xyz;

    output.pos = mul(posV, Projection);
    output.col = ghost.Color;
    output.param = ghost.Param.yz;

    return output;
}

//=========================================================
// ピクセルシェーダー
//=========================================================
float4 PSMain(PS_INPUT input) : SV_TARGET
{
    // 面がカメラの方を向いているほど 1、横を向いているほど 0
    float3 nor = normalize(input.norV);
    float3 toCamera = normalize(-input.posV);
    float facing = saturate(dot(nor, toCamera));

    // 輪郭ほど明るく ( 真ん中も少しだけ光らせる )
    float rim = pow(max(1.0f - facing, 0.0001f), max(input.param.x, 0.01f));
    float bright = lerp(input.param.y, 1.0f, rim);

    // 加算なので透明度を強さとして使う
    return float4(input.col.rgb * bright, input.col.a);
}
