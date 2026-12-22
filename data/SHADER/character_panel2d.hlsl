//=========================================================
//
// キャラクターパネルのシェーダー [ character_panel2d.hlsl ]
// Author : Asuma Nishio
//
// NOTE : 1枚の四角形の中に、奥から順番に重ねて描く
//        1. パネルの色 ( 上から下へのグラデーションと、斜めの細い線 )
//        2. 後ろの大きい文字
//        3. 映したモデル
//        4. 名前を置く暗い帯
//        5. 枠の光の線
//        最後に、平行四辺形の外側を透明にして斜めに切り抜く
//        長さは全部ピクセルで計算している
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

//*********************************************************
// パネルの値 ( CCharacterPanelComponent が毎フレーム入れる )
//*********************************************************
cbuffer PanelBuffer : register(b11)
{
    float4 TopColor; // パネルの上の色
    float4 BottomColor; // パネルの下の色
    float4 LineColor; // 枠と光の色
    float2 PanelSize; // 四角形の大きさ
    float Slant; // 上と下で横にずれる長さ ( 大きいほど斜め )
    float Cut; // 角を切り落とす長さ
    float LineWidth; // 枠の線の太さ
    float NameHeight; // 名前を置く帯の高さ
    float BackAlpha; // 後ろの大きい文字の濃さ
    float Time; // 経った秒数
    float Select; // 選んだ見た目の割合 ( 0 : 選んでいない / 1 : 選んでいる )
    float3 PanelPadding; // 16バイトに合わせる
};

//*********************************************************
// テクスチャ ( g_Texture には映したモデルの画像が入る )
//*********************************************************
Texture2D g_BackTexture : register(t1); // 後ろの大きい文字 ( 黒い背景に白い文字 )

//*********************************************************
// 定数
//*********************************************************
static const float MARGIN = 14.0f; // 枠の外の光がはみ出す分の余白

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
// パネルのふちまでの距離 ( 中はマイナス、外はプラス )
//=========================================================
float GetPanelDistance(float2 pos)
{
    // 高さに合わせて横へずらすと、斜めのパネルをまっすぐな四角形として計算できる
    float2 halfSize = float2(PanelSize.x - Slant, PanelSize.y) * 0.5f - MARGIN;
    float2 straight = float2(pos.x + Slant * pos.y / PanelSize.y, pos.y);

    // 左右のふち ( 斜めの分だけ距離が長く出るので直す ) と、上下のふち
    float sideScale = PanelSize.y / length(float2(PanelSize.y, Slant));
    float dist = max((abs(straight.x) - halfSize.x) * sideScale, abs(straight.y) - halfSize.y);

    // 左上と右下の角を切り落とす
    float corner = (abs(straight.x + straight.y) - (halfSize.x + halfSize.y - Cut)) * 0.7071f;
    return max(dist, corner);
}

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
    // パネルの中心を原点にした位置と、ふちまでの距離
    float2 pos = (input.tex - 0.5f) * PanelSize;
    float dist = GetPanelDistance(pos);

    //----------------------
    // 1. パネルの色
    //----------------------
    float3 col = lerp(TopColor.rgb, BottomColor.rgb, input.tex.y);

    // 斜めの細い線の模様 ( パネルのふちと同じ傾き )
    float slantX = pos.x + Slant * pos.y / PanelSize.y;
    float stripe = abs(frac(slantX / 26.0f) - 0.5f) * 26.0f;
    col += LineColor.rgb * smoothstep(1.2f, 0.2f, stripe) * 0.05f;

    // キャラクターの後ろがぼんやり明るい
    float2 backPos = (pos - float2(0.0f, PanelSize.y * 0.05f)) / (PanelSize * float2(0.45f, 0.4f));
    col += LineColor.rgb * exp(-dot(backPos, backPos) * 2.0f) * 0.22f;

    //----------------------
    // 2. 後ろの大きい文字
    //----------------------
    col += LineColor.rgb * g_BackTexture.Sample(g_Sampler, input.tex).r * BackAlpha;

    //----------------------
    // 3. 映したモデル ( 画像の色にはもう透明度が掛かっているので、そのまま足す )
    //----------------------
    float4 model = g_Texture.Sample(g_Sampler, input.tex);
    col = col * (1.0f - model.a) + model.rgb;

    //----------------------
    // 4. 名前を置く暗い帯
    //----------------------
    float nameTop = PanelSize.y * 0.5f - MARGIN - NameHeight;
    float nameArea = smoothstep(-0.7f, 0.7f, pos.y - nameTop) * step(1.0f, NameHeight);

    // 帯のすぐ上も少しずつ暗くして、モデルとなじませる
    col *= 1.0f - 0.5f * smoothstep(nameTop - 90.0f, nameTop, pos.y) * step(1.0f, NameHeight);
    col = lerp(col, BottomColor.rgb * 0.35f, nameArea * 0.9f);
    col += LineColor.rgb * smoothstep(1.4f, 0.4f, abs(pos.y - nameTop)) * step(1.0f, NameHeight) * 0.6f;

    //----------------------
    // 選んでいるかで明るさを変える
    //----------------------
    // 選んでいない時は暗く、少し色を薄くする
    float gray = dot(col, float3(0.3f, 0.59f, 0.11f));
    col = lerp(lerp(col, gray.xxx, 0.4f) * 0.45f, col, Select);

    // 切り替わる間だけ、斜めの光がパネルの上を通り過ぎる
    float sweepX = lerp(-0.6f, 0.6f, Select) * PanelSize.x;
    float sweep = exp(-abs(slantX - sweepX) / 22.0f) * Select * (1.0f - Select) * 4.0f;
    col += LineColor.rgb * sweep * 0.6f;

    //----------------------
    // 5. 枠の光の線
    //----------------------
    // 光る所が枠の上をゆっくり流れる
    float flow = 0.5f + 0.5f * sin((pos.x * 0.6f + pos.y) * 0.009f - Time * 2.0f);
    float power = (0.55f + 0.75f * flow * flow) * lerp(0.35f, 1.15f, Select);

    float frame = smoothstep(LineWidth * 0.5f + 0.7f, LineWidth * 0.5f - 0.7f, abs(dist + LineWidth * 0.5f));
    float glow = exp(-abs(dist) / 5.0f) * 0.45f;

    // 中は枠の線と光を足す
    float inside = smoothstep(0.7f, -0.7f, dist);
    float3 light = lerp(LineColor.rgb, float3(1.0f, 1.0f, 1.0f), 0.35f * flow) * frame + LineColor.rgb * glow;
    col = saturate(col + light * power);

    // 外は光だけを残して、離れるほど透明にする ( 四角形の端で必ず消えるようにする )
    float outside = glow * power * smoothstep(MARGIN, 0.0f, dist);
    float3 result = lerp(LineColor.rgb, col, inside);
    float alpha = lerp(outside, 1.0f, inside);

    return input.col * float4(result, alpha);
}
