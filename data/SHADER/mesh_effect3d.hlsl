//=========================================================
//
// 光るメッシュの描画シェーダー [ mesh_effect3d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : 衝撃波・光の柱・軌跡などのメッシュ用 ( ライトの影響を受けない )
//        UV を流す・端をぼかす・明るさの倍率
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 光るメッシュの値
//*********************************************************
cbuffer MeshEffectBuffer : register(b8)
{
    float4 MeshColor; // 全体に掛ける色
    float4 EdgeFade; // 端をぼかす幅 ( x:U の0側 y:U の1側 z:V の0側 w:V の1側。0 で無し )
    float2 UVOffset; // UV のずれ ( 流した量 )
    float2 TexRepeat; // テクスチャの繰り返し回数 ( 端の位置を 0～1 に戻す )
    float Intensity; // 明るさの倍率
    float MeshAlphaClip; // これ以下の透明度のピクセルは描かない
    float2 MeshPadding; // 16バイトに合わせる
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
    float2 tex : TEXCOORD0; // テクスチャ座標 ( 流す前 )
};

//*********************************************************
// 端のぼかし ( 幅 0 なら 1 のまま )
//*********************************************************
float EdgeRate(float fDist, float fWidth)
{
    float fRate = 1.0f;
    if (fWidth > 0.0f)
    {
        fRate = saturate(fDist / fWidth);
        fRate = fRate * fRate * (3.0f - 2.0f * fRate);
    }
    return fRate;
}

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
    output.col = input.col * MeshColor;
    output.tex = input.tex;

    return output;
}

//=========================================================
// ピクセルシェーダー
//=========================================================
float4 PSMain(PS_INPUT input) : SV_TARGET
{
    // UV を流して読む
    float4 col = input.col * g_Texture.Sample(g_Sampler, input.tex + UVOffset);

    // 端のぼかし ( 繰り返す前の 0～1 の位置で見る )
    float2 edge = input.tex / TexRepeat;
    float fFade = EdgeRate(edge.x, EdgeFade.x) * EdgeRate(1.0f - edge.x, EdgeFade.y)
                * EdgeRate(edge.y, EdgeFade.z) * EdgeRate(1.0f - edge.y, EdgeFade.w);
    col.a *= fFade;

    // 明るさ
    col.rgb *= Intensity;

    // αテスト
    clip(col.a - MeshAlphaClip);

    return col;
}
