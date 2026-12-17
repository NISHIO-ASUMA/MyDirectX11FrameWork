//=========================================================
//
// GPUパーティクルの描画シェーダー [ particle_gpu3d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : particle_gpu_cs.hlsl で動かした粒の配列をそのまま読んで描く
//        寿命が0の粒は画面の外へ出して描かない
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 粒1つ ( particle_gpu_cs.hlsl と合わせる )
//*********************************************************
struct GPU_PARTICLE
{
    float3 Pos; // 位置
    float Life; // 残りの寿命
    float3 Move; // 速度
    float MaxLife; // 最初の寿命
    float Size; // 始まりの大きさ
    float Rot; // 回転
    float Spin; // 1フレームの回転
    uint Frame; // 連番画像のマス ( ランダムの時 )
};

StructuredBuffer<GPU_PARTICLE> g_Particles : register(t1); // 粒の配列 ( 読むだけ )

//*********************************************************
// 描画の値
//*********************************************************
cbuffer GPUParticleDraw : register(b6)
{
    float4 DrawRight; // 四角形の右
    float4 DrawUp; // 四角形の上
    float4 StartColor; // 始まりの色
    float4 EndColor; // 消える時の色
    float4 DrawOffset; // xyz : 位置に足す ( エミッターに付いていく時 )
    float EndScale; // 消える時の大きさの倍率
    float DrawAlphaClip; // これ以下の透明度は描かない
    uint DivX; // 連番画像の横のマスの数
    uint DivY; // 連番画像の縦のマスの数
    uint DrawRandomFrame; // マスをランダムに選ぶか
    uint3 DrawPadding; // 16バイトに合わせる
    float4 EaseTable[16]; // 変わり方の表 ( 64個 )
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
// 変わり方の表を読む ( 間はなめらかにつなぐ )
//=========================================================
float EaseValue(float rate)
{
    float f = saturate(rate) * 63.0f;
    uint i = min((uint) f, 62u);
    uint j = i + 1;
    float a = EaseTable[i >> 2][i & 3];
    float b = EaseTable[j >> 2][j & 3];
    return lerp(a, b, f - i);
}

//=========================================================
// 頂点シェーダー
//=========================================================
PS_INPUT VSMain(VS_INPUT input)
{
    PS_INPUT output;

    GPU_PARTICLE particle = g_Particles[input.instanceID];

    // 出ていない粒は画面の外へ ( 三角形がつぶれて描かれない )
    if (particle.Life <= 0.0f)
    {
        output.pos = float4(0.0f, 0.0f, -1.0f, 1.0f);
        output.col = float4(0.0f, 0.0f, 0.0f, 0.0f);
        output.tex = float2(0.0f, 0.0f);
        return output;
    }

    // 寿命の進み ( 0 → 1 ) と変わり方
    float rate = 1.0f - particle.Life / particle.MaxLife;
    float ease = EaseValue(rate);

    // 四角形の角を大きさ・回転で動かす
    float size = particle.Size * (1.0f + (EndScale - 1.0f) * ease);
    float2 corner = input.pos.xy * size;
    float fSin, fCos;
    sincos(particle.Rot, fSin, fCos);
    corner = float2(corner.x * fCos - corner.y * fSin, corner.x * fSin + corner.y * fCos);

    // カメラの方へ向けて置く
    float3 world = particle.Pos + DrawOffset.xyz + DrawRight.xyz * corner.x + DrawUp.xyz * corner.y;

    float4 pos = float4(world, 1.0f);
    pos = mul(pos, View);
    pos = mul(pos, Projection);
    output.pos = pos;

    // 色
    output.col = input.col * lerp(StartColor, EndColor, ease);

    // 連番画像のマス
    uint numFrame = DivX * DivY;
    uint frame = DrawRandomFrame ? particle.Frame : min((uint) (rate * numFrame), numFrame - 1);
    float2 cell = float2(1.0f / DivX, 1.0f / DivY);
    output.tex = input.tex * cell + float2(frame % DivX, frame / DivX) * cell;

    return output;
}

//=========================================================
// ピクセルシェーダー
//=========================================================
float4 PSMain(PS_INPUT input) : SV_TARGET
{
    float4 col = input.col * g_Texture.Sample(g_Sampler, input.tex);

    // 透明に近い所は描かない
    clip(col.a - DrawAlphaClip);

    return col;
}
