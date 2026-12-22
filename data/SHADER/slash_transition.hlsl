//=========================================================
//
// 斬撃の画面切り替えシェーダー [ slash_transition.hlsl ]
// Author : Asuma Nishio
//
// NOTE : 画面全体の四角形に描く。流れは次の2段階
//        1. 斬る : 光の線が画面を端から端まで走る
//        2. 割る : 線を境に画面が2つに分かれて、すき間が広がる
//        閉じる時は「今の画面が割れて、背景の色が出てくる」
//        開く時は「背景の色が割れて、次の画面が出てくる」
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 切り替えの値 ( CFade が毎フレーム入れる )
//*********************************************************
cbuffer SlashBuffer : register(b10)
{
    float4 LineColor; // 光の線の色
    float4 BackColor; // 割れた後に見える背景の色
    float2 LineDir; // 線の向き ( 長さ1 )
    float CutRate; // 斬る段階の進み具合 ( 0～1 )
    float OpenRate; // 割る段階の進み具合 ( 0～1 )
    float LineWidth; // 線の太さ ( 画面の高さを1とした長さ )
    float SlideLength; // 割れた画面が線に沿ってずれる長さ
    float IsOpen; // 0 : 画面を閉じる / 1 : 画面を開く
    float SlashPadding; // 16バイトに合わせる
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
    // 画面の中心を原点、高さを1にした座標にする ( 横長でも線の角度が変わらない )
    float2 aspect = float2(SCREEN_SIZE.x / SCREEN_SIZE.y, 1.0f);
    float2 pos = (input.tex - 0.5f) * aspect;

    // 線に垂直な向き
    float2 normalDir = float2(-LineDir.y, LineDir.x);

    // 線に沿った位置と、線からの距離
    float along = dot(pos, LineDir);
    float dist = dot(pos, normalDir);

    // 線の中心から画面の角までの長さ ( 沿った向き・垂直な向き )
    float halfAlong = 0.5f * (aspect.x * abs(LineDir.x) + aspect.y * abs(LineDir.y));
    float halfDist = 0.5f * (aspect.x * abs(normalDir.x) + aspect.y * abs(normalDir.y));

    // すき間の広さ ( OpenRate が 1 で画面全部がすき間になる。角が残らないように少し広め )
    float gap = OpenRate * halfDist * 1.02f;

    // 線のどちら側か
    float side = (dist >= 0.0f) ? 1.0f : -1.0f;

    // 今の画面の色 ( 閉じる時は、離れた分だけ戻した所を読むので動いて見える )
    float2 move = side * (normalDir * gap + LineDir * OpenRate * SlideLength) * (1.0f - IsOpen);
    float2 screenTex = (pos - move) / aspect + 0.5f;
    float3 screen = g_Texture.Sample(g_Sampler, screenTex).rgb;

    // すき間の中は 1 ( 境目は少しだけぼかしてギザギザを消す )
    float inGap = smoothstep(-0.0015f, 0.0015f, gap - abs(dist));
    inGap *= (OpenRate > 0.0f) ? 1.0f : 0.0f;

    // 閉じる時はすき間に背景、開く時はすき間に次の画面を出す
    float backRate = lerp(inGap, 1.0f - inGap, IsOpen);
    float3 col = lerp(screen, BackColor.rgb, backRate);

    // 光の線の先頭 ( 先頭より後ろだけ光る )
    float tip = lerp(-halfAlong, halfAlong * 1.2f, CutRate);
    float behind = tip - along;
    float isPassed = smoothstep(0.0f, 0.03f, behind);

    // 線は割れた画面のふちに付いていく。割れるほど細く・暗くなる
    float edge = abs(abs(dist) - gap);
    float fade = (1.0f - OpenRate) * (1.0f - OpenRate);
    float width = LineWidth * lerp(0.35f, 1.0f, fade);
    float coreDist = edge / (width * 0.25f);
    float core = exp(-coreDist * coreDist); // 真ん中の白い芯
    float glow = exp(-edge / width); // まわりの光

    // 先頭の近くほど明るい ( 走っているように見える )
    float head = exp(-max(behind, 0.0f) * 5.0f) * (1.0f - OpenRate);
    float power = isPassed * fade * (0.7f + head * 1.5f);

    // まだ斬っていない時は光らせない
    power *= (CutRate > 0.0f) ? 1.0f : 0.0f;

    col += LineColor.rgb * glow * power * LineColor.a;
    col += core * power * LineColor.a;

    return float4(saturate(col), 1.0f);
}
