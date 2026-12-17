//=========================================================
//
// アニメーションの共通処理 [ tween.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードファイル
//*********************************************************
#include "utility/tween.h"
#include <cmath>

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	constexpr float BACK = 1.70158f;				// Back の行き過ぎる量
	constexpr float BACK_INOUT = BACK * 1.525f;	// InOutBack の行き過ぎる量
	constexpr float ELASTIC = (2.0f * D3DX_PI) / 3.0f;			// Elastic の揺れの細かさ
	constexpr float ELASTIC_INOUT = (2.0f * D3DX_PI) / 4.5f;	// InOutElastic の揺れの細かさ

	// 跳ねながら着く
	float OutBounce(float t)
	{
		constexpr float N = 7.5625f;
		constexpr float D = 2.75f;

		if (t < 1.0f / D) return N * t * t;
		if (t < 2.0f / D) { t -= 1.5f / D;   return N * t * t + 0.75f; }
		if (t < 2.5f / D) { t -= 2.25f / D;  return N * t * t + 0.9375f; }
		t -= 2.625f / D;
		return N * t * t + 0.984375f;
	}
}

//=========================================================
// イージングの計算
//=========================================================
float Tween::Ease(EASE ease, float t)
{
	// 始まりと終わりはぴったり合わせる ( 計算の誤差で少しずれないように )
	if (t <= 0.0f) return 0.0f;
	if (t >= 1.0f) return 1.0f;

	switch (ease)
	{
	case EASE_IN_SINE:		return 1.0f - cosf(t * D3DX_PI * 0.5f);
	case EASE_OUT_SINE:		return sinf(t * D3DX_PI * 0.5f);
	case EASE_INOUT_SINE:	return -(cosf(D3DX_PI * t) - 1.0f) * 0.5f;

	case EASE_IN_QUAD:		return t * t;
	case EASE_OUT_QUAD:		return 1.0f - (1.0f - t) * (1.0f - t);
	case EASE_INOUT_QUAD:	return (t < 0.5f) ? 2.0f * t * t : 1.0f - powf(-2.0f * t + 2.0f, 2.0f) * 0.5f;

	case EASE_IN_CUBIC:		return t * t * t;
	case EASE_OUT_CUBIC:	return 1.0f - powf(1.0f - t, 3.0f);
	case EASE_INOUT_CUBIC:	return (t < 0.5f) ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f;

	case EASE_IN_BACK:		return (BACK + 1.0f) * t * t * t - BACK * t * t;
	case EASE_OUT_BACK:		return 1.0f + (BACK + 1.0f) * powf(t - 1.0f, 3.0f) + BACK * powf(t - 1.0f, 2.0f);
	case EASE_INOUT_BACK:
		return (t < 0.5f)
			? (powf(2.0f * t, 2.0f) * ((BACK_INOUT + 1.0f) * 2.0f * t - BACK_INOUT)) * 0.5f
			: (powf(2.0f * t - 2.0f, 2.0f) * ((BACK_INOUT + 1.0f) * (t * 2.0f - 2.0f) + BACK_INOUT) + 2.0f) * 0.5f;

	case EASE_IN_ELASTIC:	return -powf(2.0f, 10.0f * t - 10.0f) * sinf((t * 10.0f - 10.75f) * ELASTIC);
	case EASE_OUT_ELASTIC:	return powf(2.0f, -10.0f * t) * sinf((t * 10.0f - 0.75f) * ELASTIC) + 1.0f;
	case EASE_INOUT_ELASTIC:
		return (t < 0.5f)
			? -(powf(2.0f, 20.0f * t - 10.0f) * sinf((20.0f * t - 11.125f) * ELASTIC_INOUT)) * 0.5f
			: (powf(2.0f, -20.0f * t + 10.0f) * sinf((20.0f * t - 11.125f) * ELASTIC_INOUT)) * 0.5f + 1.0f;

	case EASE_IN_BOUNCE:	return 1.0f - OutBounce(1.0f - t);
	case EASE_OUT_BOUNCE:	return OutBounce(t);
	case EASE_INOUT_BOUNCE:
		return (t < 0.5f) ? (1.0f - OutBounce(1.0f - 2.0f * t)) * 0.5f : (1.0f + OutBounce(2.0f * t - 1.0f)) * 0.5f;

	case EASE_LINEAR:
	default:
		return t;
	}
}
