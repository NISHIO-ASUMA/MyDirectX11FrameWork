//=========================================================
//
// パーティクルの設定 [ particle_desc.h ]
// Author : Asuma Nishio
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
#include "utility/tween.h"

//*********************************************************
// パーティクル空間定義
//*********************************************************
namespace Particle
{
	//*************************
	// 粒を出す場所の形
	//*************************
	enum SHAPE
	{
		SHAPE_POINT = 0,	// 1点
		SHAPE_SPHERE,		// 球の中
		SHAPE_BOX,			// 箱の中
		SHAPE_MAX
	};

	//*************************
	// エミッターの設定
	//*************************
	struct Desc
	{
		// 出し方
		int nMaxParticle = 1000;							// 同時に出せる最大数
		float fRate = 1.0f;									// 1フレームに出す数 ( 0.5 なら2フレームに1個 )
		int nBurst = 0;										// 始めに一度に出す数
		int nDuration = 0;									// 出し続けるフレーム数 ( 0 でずっと )
		bool isPlayOnStart = true;							// 付けた時から出し始めるか
		bool isDeathOnEnd = false;							// 出し終わって粒が全部消えたらオブジェクトも消す
		bool isWorldSpace = true;							// true : 出た後はその場に残る / false : エミッターの位置に付いていく

		// 出す場所
		SHAPE shape = SHAPE_POINT;							// 形
		D3DXVECTOR3 shapeSize = VECTOR3_NULL;				// 形の大きさ

		// 動き
		D3DXVECTOR3 dir = D3DXVECTOR3(0.0f, 1.0f, 0.0f);	// 出す向き ( エミッターの向きで回る )
		float fSpread = 0.0f;								// 向きのばらつき ( ラジアン。π で全方向 )
		float fSpeedMin = 1.0f;								// 速さの最小
		float fSpeedMax = 2.0f;								// 速さの最大
		D3DXVECTOR3 gravity = VECTOR3_NULL;					// 1フレームに足す速度
		float fDrag = 0.0f;									// 1フレームの減速 ( 0～1 )

		// 寿命 ( フレーム数 )
		int nLifeMin = 30;									// 最小
		int nLifeMax = 60;									// 最大

		// 見た目
		float fSizeMin = 10.0f;								// 大きさの最小 ( モデルの時は拡大率 )
		float fSizeMax = 20.0f;								// 大きさの最大 ( モデルの時は拡大率 )
		float fEndScale = 0.0f;								// 消える時の大きさ ( 始まりを1とした倍率 )
		D3DXCOLOR startCol = COLOR_WHITE;					// 始まりの色
		D3DXCOLOR endCol = D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.0f);	// 消える時の色
		Tween::EASE ease = Tween::EASE_LINEAR;				// 大きさ・色の変わり方
		float fSpinMin = 0.0f;								// 1フレームの回転の最小 ( 四角形は画面の上、モデルはばらばらの軸 )
		float fSpinMax = 0.0f;								// 1フレームの回転の最大
		bool isRandomRot = true;							// 始めの回転をばらばらにするか

		// モデル
		const char* pModelName = nullptr;					// モデルのファイル名 ( nullptr で四角形。CPU 版だけ )

		// 描き方
		const char* pTexName = nullptr;						// テクスチャのファイル名 ( nullptr で無し )
		int nDivX = 1;										// 連番画像の横のマスの数
		int nDivY = 1;										// 連番画像の縦のマスの数
		bool isRandomFrame = false;							// true : マスをランダムに1つ / false : 寿命に合わせて進める
		CRenderer::BLEND blend = CRenderer::BLEND_ADD;		// 重ね方
		float fAlphaClip = 0.01f;							// これ以下の透明度は描かない
		bool isLockY = false;								// 縦向きのまま横だけカメラを向くか
		bool isSort = false;								// 奥から順に描くか ( 半透明の時だけ。CPU 版だけ )
	};

	/// <summary>
	/// GPU で出せる設定か
	/// </summary>
	inline bool CanUseGPU(const Desc& desc) { return desc.pModelName == nullptr && !desc.isSort; }
}