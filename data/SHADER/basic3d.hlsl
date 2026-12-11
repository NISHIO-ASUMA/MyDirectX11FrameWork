//=========================================================
//
// 基本3D描画シェーダー [ basic3d.hlsl ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "common.hlsli"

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

	// 法線をワールド空間へ
    output.nor = normalize(mul(float4(input.nor, 0.0f), World).xyz);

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

	// 明るさは1を超えないようにする ( DX9と同じ )
	col.rgb *= saturate(light);

	// 自己発光はライトに関係なく足す
	col.rgb = saturate(col.rgb + MatEmissive.rgb);

	return col;
}
