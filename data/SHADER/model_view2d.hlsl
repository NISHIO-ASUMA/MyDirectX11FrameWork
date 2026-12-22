//=========================================================
//
// モデルを映した画像を 2D に描くシェーダー [ model_view2d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : CModelViewComponent が描いた画像を、2D の四角形に貼る
//        普通の 2D シェーダーとの違いは、ふちの色を直す所だけ
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 入出力構造体
//*********************************************************

// 頂点シェーダーの入力 ( VERTEX_3D と同じ / 法線は使わない )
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
    float4 col : COLOR; // 頂点カラー
    float2 tex : TEXCOORD0; // テクスチャ座標
};

//=========================================================
// 頂点シェーダー ( basic2d.hlsl と同じ )
//=========================================================
PS_INPUT VSMain(VS_INPUT input)
{
    PS_INPUT output;

    // ワールド変換 ( 結果はピクセル座標 )
    float4 pos = mul(float4(input.pos, 1.0f), World);

    // ピクセル座標 → 画面座標 ( 左上 -1,1 / 右下 1,-1 )
    output.pos.x = pos.x / (SCREEN_SIZE.x * 0.5f) - 1.0f;
    output.pos.y = 1.0f - pos.y / (SCREEN_SIZE.y * 0.5f);
    output.pos.z = 0.0f;
    output.pos.w = 1.0f;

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
    float4 tex = g_Texture.Sample(g_Sampler, input.tex);

    // モデルのふちは、透明な背景の黒と混ざって暗くなっている
    // 透明度で割ると元の色に戻るので、黒いふちが出なくなる
    tex.rgb = saturate(tex.rgb / max(tex.a, 0.001f));

    return input.col * tex;
}
