//=========================================================
//
// メッシュ共通の設定 [ mesh_config.h ]
// Author : Asuma Nishio
//
// NOTE : フィールド・シリンダー・リングなど
//        メッシュの形のコンポーネントで共通に使う設定をまとめる
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/renderer.h"

//*********************************************************
// メッシュ設定の名前空間
//*********************************************************
namespace Mesh
{
	//*************************
	// 分割数
	//*************************
	constexpr int MIN_DIV = 1;		// 分割数の最小
	constexpr int MAX_DIV = 512;	// 分割数の最大
	constexpr int DEFAULT_DIV = 16;	// 分割数の初期値

	//*************************
	// 定数バッファのスロット
	//*************************
	constexpr UINT WORLD_SLOT = 1;	// ワールド行列
	constexpr UINT EFFECT_SLOT = 8;	// 光るメッシュの値
	constexpr UINT WAVE_SLOT = 9;	// 地面の波の値
	constexpr int MAX_WAVE = 16;	// 地面の波の最大数 ( field_wave3d.hlsl と合わせる )

	//*************************
	// 見える面
	//*************************
	enum FACE
	{
		FACE_OUTSIDE = 0,	// 表 ( 外側・上側 ) から見える
		FACE_INSIDE,		// 裏 ( 内側・下側 ) から見える
		FACE_BOTH,			// 両面見える
		FACE_MAX
	};

	//*************************
	// メッシュ共通の設定
	//*************************
	struct Desc
	{
		D3DXCOLOR col = COLOR_WHITE;							// 色
		D3DXCOLOR emissive = COLOR_NULL;						// 自己発光色 ( ライトに関係なく足す )
		std::string texName;									// テクスチャのファイル名 ( 空なら白 )
		D3DXVECTOR2 texRepeat = D3DXVECTOR2(1.0f, 1.0f);		// テクスチャの繰り返し回数 ( 横・縦 )
		FACE face = FACE_OUTSIDE;								// 見える面
		CRenderer::BLEND blend = CRenderer::BLEND_ALPHA;		// ブレンド
		CRenderer::DEPTH depth = CRenderer::DEPTH_ENABLE;		// 深度
		bool isVertexColor = false;								// 頂点の色を使うか ( 軌跡など。false なら白 )

		// 光るメッシュ ( isGlow の時だけ使う )
		bool isGlow = false;									// ライト無しの光るシェーダーで描くか
		D3DXVECTOR2 uvScroll = VECTOR2_NULL;					// 1フレームに流す UV
		D3DXVECTOR4 edgeFade = VECTOR4_NULL;					// 端をぼかす幅 ( 0～1。x:U の0側 y:U の1側 z:V の0側 w:V の1側 )
		float fIntensity = 1.0f;								// 明るさの倍率
		float fAlphaClip = 0.0f;								// これ以下の透明度は描かない
	};

	//*************************
	// フィールド ( 地面 ) の形
	//*************************
	struct FieldParam
	{
		int nDivX = DEFAULT_DIV;								// 横の分割数
		int nDivZ = DEFAULT_DIV;								// 奥の分割数
		D3DXVECTOR2 blockSize = D3DXVECTOR2(100.0f, 100.0f);	// 1マスの大きさ ( 横・奥 )
	};

	//*************************
	// 丘・くぼみ ( 地面の起伏 )
	//*************************
	struct HillParam
	{
		D3DXVECTOR2 center = VECTOR2_NULL;	// 中心 ( 地面の中心からの XZ )
		float fRadius = 100.0f;				// 半径
		float fHeight = 50.0f;				// 高さ ( マイナスでくぼみ )
	};

	//*************************
	// ノイズの起伏
	//*************************
	struct NoiseParam
	{
		float fAmplitude = 0.0f;	// 高さの幅 ( 0 で無し )
		float fScale = 0.01f;		// 細かさ ( 大きいほど細かい )
		int nOctave = 3;			// 重ねる回数 ( 多いほどゴツゴツ )
		unsigned int nSeed = 0;		// 乱数の種
	};

	//*************************
	// 地面の波 ( たたきつけなど )
	//*************************
	struct WaveParam
	{
		float fHeight = 30.0f;		// 波の高さ
		float fSpeed = 8.0f;		// 広がる速さ ( 1フレーム )
		float fWaveLength = 80.0f;	// 波1つの長さ
		int nNumWave = 3;			// 続く波の数
		int nLife = 90;				// 消えるまでの時間 ( フレーム数 )
	};

	//*************************
	// 軌跡の形 ( 剣の軌跡など )
	//*************************
	struct TrailParam
	{
		int nMaxPoint = 16;										// 残す位置の数 ( 1フレームに1つ )
		int nDiv = 4;											// 位置と位置の間の分割数 ( 曲線でなめらかにする )
		D3DXCOLOR headCol = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);	// 新しい所の色
		D3DXCOLOR tailCol = D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.0f);	// 古い所の色
		float fTailWidth = 0.3f;								// 古い所の幅の倍率 ( 先の方へ細くなる )
	};

	//*************************
	// シリンダー ( 筒 ) の形
	//*************************
	struct CylinderParam
	{
		int nDivRound = DEFAULT_DIV;	// 周りの分割数
		int nDivHeight = 1;				// 縦の分割数
		float fRadius = 100.0f;			// 半径
		float fHeight = 100.0f;			// 高さ ( 下が原点 )
	};

	//*************************
	// リング ( 輪 ) の形
	//*************************
	struct RingParam
	{
		int nDivRound = DEFAULT_DIV;	// 周りの分割数
		int nDivWidth = 1;				// 幅の分割数
		float fInnerRadius = 50.0f;		// 内側の半径
		float fOuterRadius = 100.0f;	// 外側の半径
	};

	/// <summary>
	/// 分割数を範囲内に収める
	/// </summary>
	inline int ClampDiv(int nDiv) { return std::clamp(nDiv, MIN_DIV, MAX_DIV); }
}
