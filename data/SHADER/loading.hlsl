//=========================================================
//
// ロード画面シェーダー [ loading.hlsl ]
// Author : Asuma Nishio
//
// NOTE : 画面全体の四角形に、ロード画面の部品をまとめて描く
//        ・背景を流れる光の線
//        ・tips の画像と、その枠
//        ・波打つ NOW LOADING の文字
//        ・回るアイコン
//        ・進み具合のバー
//        位置と大きさは全部ピクセル ( 1280×720 の画面 ) で書いている
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// 配置 ( ピクセル )
//*********************************************************
static const float2 TIPS_POS = float2(240.0f, 90.0f); // tips の画像の左上
static const float2 TIPS_SIZE = float2(800.0f, 400.0f); // tips の画像の大きさ
static const float2 TEXT_POS = float2(882.0f, 570.0f); // NOW LOADING の左上
static const float2 TEXT_SIZE = float2(286.0f, 39.0f); // NOW LOADING の大きさ
static const float TEXT_NUM = 11.0f; // 文字数 ( 空白も数える )
static const float2 ICON_POS = float2(1196.0f, 590.0f); // 回るアイコンの中心
static const float ICON_RADIUS = 15.0f; // 回るアイコンの半径
static const float2 BAR_POS = float2(64.0f, 640.0f); // バーの左端
static const float BAR_LENGTH = 1152.0f; // バーの長さ

//*********************************************************
// ロード画面の値 ( CLoadingScreen が毎フレーム入れる )
//*********************************************************
cbuffer LoadingBuffer : register(b10)
{
    float4 LineColor; // 光の線の色
    float4 BackColor; // 背景の色
    float ScreenAlpha; // 部品全体の濃さ ( 0 で背景だけになる )
    float TipsAlpha; // tips の画像の濃さ ( 画像を切り替える時に使う )
    float Progress; // 進み具合 ( 0～1 )
    float Time; // 表示を始めてからの秒数
    float TipsShow; // tips を出すか ( 0 で枠ごと出さない )
    float3 LoadingPadding; // 16バイトに合わせる
};

//*********************************************************
// テクスチャ ( g_Texture には tips の画像が入る )
//*********************************************************
Texture2D g_TextTexture : register(t1); // NOW LOADING の文字 ( 黒い背景に白い文字 )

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
// 四角形の中なら 1、外なら 0 を返す ( uv は四角形の中で 0～1 )
//=========================================================
float InBox(float2 uv)
{
    float2 inside = step(0.0f, uv) * step(uv, 1.0f);
    return inside.x * inside.y;
}

//=========================================================
// 背景を流れる光の線1本の明るさ
//=========================================================
float FlowLine(float2 pixel, float offset, float speed, float width)
{
    // 斬撃と同じ右上がり25度の向き
    float2 dir = float2(0.9063f, -0.4226f);
    float2 normalDir = float2(0.4226f, 0.9063f);

    float2 pos = pixel - SCREEN_SIZE * 0.5f;
    float dist = abs(dot(pos, normalDir) - offset);

    // 光る所が線の上を流れて、端まで行ったら始めに戻る
    float flow = frac(dot(pos, dir) / 1800.0f - Time * speed + offset * 0.37f);
    float bright = flow * flow * flow * smoothstep(1.0f, 0.97f, flow);

    return exp(-dist / width) * bright;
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
    float2 pixel = input.tex * SCREEN_SIZE;

    // 背景の上に足していく部品の色
    float3 parts = float3(0.0f, 0.0f, 0.0f);

    //----------------------
    // 背景を流れる光の線
    //----------------------
    float flow = FlowLine(pixel, -330.0f, 0.22f, 1.5f) * 0.6f;
    flow += FlowLine(pixel, -290.0f, 0.35f, 1.0f) * 0.4f;
    flow += FlowLine(pixel, 250.0f, 0.28f, 1.5f) * 0.6f;
    flow += FlowLine(pixel, 480.0f, 0.18f, 2.5f) * 0.5f;
    parts += LineColor.rgb * flow;

    //----------------------
    // tips の画像
    //----------------------
    float2 tipsTex = (pixel - TIPS_POS) / TIPS_SIZE;
    float inTips = InBox(tipsTex) * TipsShow;
    float3 tips = g_Texture.Sample(g_Sampler, tipsTex).rgb;

    // 画像の中では背景の線を消して、文字を読みやすくする
    parts = lerp(parts, tips * TipsAlpha, inTips);

    // 枠の線 ( 光る所が枠の上をゆっくり流れる )
    float2 boxDist = abs(pixel - TIPS_POS - TIPS_SIZE * 0.5f) - TIPS_SIZE * 0.5f;
    float frame = smoothstep(1.5f, 0.5f, abs(max(boxDist.x, boxDist.y))) * TipsShow;
    float frameFlow = 0.5f + 0.5f * sin((pixel.x + pixel.y) * 0.006f - Time * 2.5f);
    parts += LineColor.rgb * frame * (0.2f + 0.7f * frameFlow * frameFlow);

    //----------------------
    // NOW LOADING の文字
    //----------------------
    float2 textTex = (pixel - TEXT_POS) / TEXT_SIZE;

    // 何文字目か。文字ごとに少しずつ遅らせて上下に動かすと波になる
    float letter = floor(textTex.x * TEXT_NUM);
    float wave = sin(Time * 5.0f - letter * 0.55f);
    textTex.y += wave * 0.12f;

    // 上がっている文字ほど明るい
    float letterMask = g_TextTexture.Sample(g_Sampler, textTex).r * InBox(textTex);
    parts += lerp(LineColor.rgb, float3(1.0f, 1.0f, 1.0f), 0.5f + 0.5f * wave) * letterMask * (0.8f + 0.2f * wave);

    //----------------------
    // 回るアイコン ( 尾を引く輪 )
    //----------------------
    float2 iconPos = pixel - ICON_POS;
    float iconLength = length(iconPos);
    float ring = smoothstep(1.8f, 0.6f, abs(iconLength - ICON_RADIUS));

    // 角度を 0～1 にして、時間で回す
    float angle = frac(atan2(iconPos.y, iconPos.x + 0.0001f) / 6.2832f - Time * 0.9f);
    parts += lerp(LineColor.rgb, float3(1.0f, 1.0f, 1.0f), angle * angle) * ring * (0.1f + 0.9f * angle * angle);

    //----------------------
    // 進み具合のバー
    //----------------------
    float barX = pixel.x - BAR_POS.x;
    float barY = abs(pixel.y - BAR_POS.y);
    float tip = BAR_LENGTH * Progress;
    float inBar = step(0.0f, barX) * step(barX, BAR_LENGTH);
    float inFill = step(0.0f, barX) * step(barX, tip);

    // 下地の暗い線と、進んだ所までの明るい線
    parts += LineColor.rgb * inBar * smoothstep(1.5f, 0.5f, barY) * 0.15f;
    parts += LineColor.rgb * inFill * (smoothstep(2.0f, 1.0f, barY) + exp(-barY / 4.0f) * 0.35f);

    // バーの先頭の光 ( 横に長い )
    float2 tipPos = float2((barX - tip) / 26.0f, barY / 3.5f);
    parts += (LineColor.rgb + 0.5f) * exp(-dot(tipPos, tipPos)) * step(0.001f, Progress);

    return float4(saturate(BackColor.rgb + parts * ScreenAlpha), 1.0f);
}
