//=========================================================
//
// パーティクル描画シェーダー [ particle3d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : 1つのエミッターの粒をまとめて描く ( ライトの影響を受けない )
//        四角形を粒ごとの位置・大きさ・回転でカメラの方へ向ける
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 粒1つのデータ
//*********************************************************
struct PARTICLE_DATA
{
    float3 Pos; // 位置
    float Rot; // 画面の上での回転
    float4 Color; // 色
    float4 UV; // xy:左上 zw:大きさ
    float2 Size; // 大きさ
    float2 Padding; // 16バイトに合わせる
};

StructuredBuffer<PARTICLE_DATA> g_Particles : register(t1); // 粒の配列

//*********************************************************
// パーティクルの値
//*********************************************************
cbuffer ParticleBuffer : register(b6)
{
    float4 CameraRight; // 四角形の右 ( xyz )
    float4 CameraUp; // 四角形の上 ( xyz )
    float ParticleAlphaClip; // これ以下の透明度のピクセルは描かない
    float3 ParticlePadding; // 16バイトに合わせる
};

//*********************************************************
// 入出力構造体
//*********************************************************

// 頂点シェーダーの入力
struct VS_INPUT
{
    float3 pos : POSITION; // 座標 ( 大きさ1の四角形 )
    float3 nor : NORMAL; // 法線
    float4 col : COLOR; // 頂点カラー
    float2 tex : TEXCOORD0; // テクスチャ座標
    uint instanceID : SV_InstanceID; // 何個目の粒か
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

    // 自分の粒のデータ
    PARTICLE_DATA particle = g_Particles[input.instanceID];

    // 四角形の角を大きさ・回転で動かす
    float2 corner = input.pos.xy * particle.Size;
    float fSin, fCos;
    sincos(particle.Rot, fSin, fCos);
    corner = float2(corner.x * fCos - corner.y * fSin, corner.x * fSin + corner.y * fCos);

    // カメラの方へ向けて置く
    float3 world = particle.Pos + CameraRight.xyz * corner.x + CameraUp.xyz * corner.y;

    // 座標変換
    float4 pos = float4(world, 1.0f);
    pos = mul(pos, View);
    pos = mul(pos, Projection);
    output.pos = pos;

    // 色と UV
    output.col = input.col * particle.Color;
    output.tex = input.tex * particle.UV.zw + particle.UV.xy;

    return output;
}

//=========================================================
// ピクセルシェーダー
//=========================================================
float4 PSMain(PS_INPUT input) : SV_TARGET
{
    float4 col = input.col * g_Texture.Sample(g_Sampler, input.tex);

    // 透明に近い所は描かない
    clip(col.a - ParticleAlphaClip);

    return col;
}
