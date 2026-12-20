//=========================================================
//
// エフェクトのファクトリー [ effect_factory.h ]
// Author : Asuma Nishio
//
// NOTE : 寿命とアニメーションを組み合わせたエフェクトを作る
//        簡単な物は引数だけで、細かく決めたい時は Desc を渡す
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"
#include "core/renderer.h"
#include "utility/tween.h"
#include "component/particle_desc.h"
#include "component/blur_component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;
class CCharacterGlowComponent;
class CAfterImageComponent;

//*********************************************************
// ファクトリー空間定義
//*********************************************************
namespace EffectFactory
{
	//*************************
	// 攻撃の予兆の閃光の設定
	//*************************
	struct FlashDesc
	{
		D3DXCOLOR col = D3DXCOLOR(1.0f, 0.55f, 0.1f, 1.0f);		// 線の色
		D3DXCOLOR coreCol = D3DXCOLOR(1.0f, 0.95f, 0.85f, 1.0f);	// 線の芯と中心の光の色 ( 白っぽくすると熱く見える )
		int nLife = 18;												// 出ている時間 ( フレーム数 )
		float fLineLength = 0.0f;									// 線の長さ ( 画面のピクセル数。0 で画面の幅いっぱい )
		float fLineWidth = 64.0f;									// 線の太さ ( ぼかしも含めたピクセル数 )
		float fFlareSize = 160.0f;									// 中心の光の大きさ ( ピクセル数 )
		float fEndWidth = 0.15f;									// 消える時の線の太さ ( 始まりを1とした倍率 )
		float fAngle = 0.0f;										// 十字の傾き ( 画面の上 )
		bool isHorizontal = true;									// 横の線を出すか
		bool isVertical = true;										// 縦の線を出すか
		CTransformComponent* pFollow = nullptr;						// 付いていく相手 ( nullptr でその場 )
	};

	//*************************
	// ポリゴンエフェクトの設定
	//*************************
	struct PolygonDesc
	{
		D3DXVECTOR2 size = D3DXVECTOR2(30.0f, 30.0f);		// 大きさ
		D3DXCOLOR col = COLOR_WHITE;						// 色 ( 透明度は始まりの値 )
		const char* pTexName = nullptr;						// テクスチャのファイル名 ( nullptr で無し )
		CRenderer::BLEND blend = CRenderer::BLEND_ADD;		// 重ね方
		int nLife = 30;										// 寿命 ( フレーム数 )
		float fEndScale = 0.0f;								// 消える時の大きさ ( 始まりを1とした倍率 )
		float fEndAlpha = 0.0f;								// 消える時の透明度
		float fSpin = 0.0f;									// 寿命の間に回る角度 ( 画面の上 )
		D3DXVECTOR3 move = VECTOR3_NULL;					// 1フレームの移動量
		Tween::EASE ease = Tween::EASE_OUT_QUAD;			// 大きさ・透明度の変わり方
		bool isLockY = false;								// 縦向きのまま横だけカメラを向くか
	};

	//*************************
	// 連番画像エフェクトの設定
	//*************************
	struct SpriteDesc
	{
		D3DXVECTOR2 size = D3DXVECTOR2(50.0f, 50.0f);		// 大きさ
		D3DXCOLOR col = COLOR_WHITE;						// 色
		const char* pTexName = nullptr;						// テクスチャのファイル名
		CRenderer::BLEND blend = CRenderer::BLEND_ADD;		// 重ね方
		int nDivX = 1;										// 横のマスの数
		int nDivY = 1;										// 縦のマスの数
		int nNumFrame = 0;									// 使うコマの数 ( 0 で全部のマス )
		int nInterval = 4;									// 1コマを表示するフレーム数
		int nLife = 0;										// 0 : 1回再生して消える / 1以上 : くり返してこのフレーム数で消える
		bool isLockY = false;								// 縦向きのまま横だけカメラを向くか
	};

	//*************************
	// モデルエフェクトの設定
	//*************************
	struct ModelDesc
	{
		const char* pModelName = nullptr;					// モデルのファイル名
		D3DXVECTOR3 rot = VECTOR3_NULL;						// 向き
		D3DXCOLOR col = COLOR_WHITE;						// 色 ( 透明度は始まりの値 )
		int nLife = 30;										// 寿命 ( フレーム数 )
		D3DXVECTOR3 startScale = INITSCALE;					// 始まりの拡大率
		D3DXVECTOR3 endScale = INITSCALE;					// 消える時の拡大率
		float fEndAlpha = 0.0f;								// 消える時の透明度
		D3DXVECTOR3 spin = VECTOR3_NULL;					// 寿命の間に回る角度
		D3DXVECTOR3 move = VECTOR3_NULL;					// 1フレームの移動量
		Tween::EASE ease = Tween::EASE_OUT_QUAD;			// 拡大率・透明度の変わり方
	};

	/// <summary>
	/// ポリゴンエフェクトを生成する ( 寿命の間に大きさ・透明度が変わって消える )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="size">大きさ</param>
	/// <param name="col">色</param>
	/// <param name="nLife">寿命</param>
	/// <param name="pTexName">テクスチャのファイル名 ( nullptr で無し )</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreatePolygonEffect(const D3DXVECTOR3& pos, const D3DXVECTOR2& size, const D3DXCOLOR& col, int nLife, const char* pTexName = nullptr);

	/// <summary>
	/// ポリゴンエフェクトを生成する ( 細かく決める )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="desc">設定</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreatePolygonEffect(const D3DXVECTOR3& pos, const PolygonDesc& desc);

	/// <summary>
	/// 連番画像エフェクトを生成する ( 1回再生して消える )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="size">大きさ</param>
	/// <param name="pTexName">テクスチャのファイル名</param>
	/// <param name="nDivX">横のマスの数</param>
	/// <param name="nDivY">縦のマスの数</param>
	/// <param name="nInterval">1コマを表示するフレーム数</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateSpriteEffect(const D3DXVECTOR3& pos, const D3DXVECTOR2& size, const char* pTexName, int nDivX, int nDivY, int nInterval = 4);

	/// <summary>
	/// 連番画像エフェクトを生成する ( 細かく決める )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="desc">設定</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateSpriteEffect(const D3DXVECTOR3& pos, const SpriteDesc& desc);

	/// <summary>
	/// モデルエフェクトを生成する ( 寿命の間に大きくなりながら消える )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="pModelName">モデルのファイル名</param>
	/// <param name="nLife">寿命</param>
	/// <param name="fEndScale">消える時の拡大率</param>
	/// <param name="col">色</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateModelEffect(const D3DXVECTOR3& pos, const char* pModelName, int nLife, float fEndScale = 2.0f, const D3DXCOLOR& col = COLOR_WHITE);

	/// <summary>
	/// モデルエフェクトを生成する ( 細かく決める )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="desc">設定</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateModelEffect(const D3DXVECTOR3& pos, const ModelDesc& desc);

	/// <summary>
	/// パーティクルのエミッターを生成する ( 基本は GPU で計算する )
	/// モデル・並べ替えを使う設定の時だけ CPU で計算する
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="desc">エミッターの設定</param>
	/// <param name="rot">向き ( 出す向きが回る )</param>
	/// <returns>生成したオブジェクト ( CGPUParticleEmitterComponent か CParticleEmitterComponent が付く )</returns>
	CGameObject* CreateParticleEmitter(const D3DXVECTOR3& pos, const Particle::Desc& desc, const D3DXVECTOR3& rot = VECTOR3_NULL);

	/// <summary>
	/// CPU で計算するパーティクルのエミッターを生成する ( 粒の数を数えたい時など )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="desc">エミッターの設定</param>
	/// <param name="rot">向き ( 出す向きが回る )</param>
	/// <returns>生成したオブジェクト ( CParticleEmitterComponent が付く )</returns>
	CGameObject* CreateCPUParticleEmitter(const D3DXVECTOR3& pos, const Particle::Desc& desc, const D3DXVECTOR3& rot = VECTOR3_NULL);

	/// <summary>
	/// 粒が全方向へはじけるパーティクルを生成する ( GPU。全部消えたらオブジェクトも消える )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="nNum">粒の数</param>
	/// <param name="col">色</param>
	/// <param name="fSpeed">速さの最大</param>
	/// <param name="pTexName">テクスチャのファイル名 ( nullptr で無し )</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateParticleBurst(const D3DXVECTOR3& pos, int nNum, const D3DXCOLOR& col, float fSpeed = 3.0f, const char* pTexName = nullptr);

	/// <summary>
	/// モデルの破片が飛び散るパーティクルを生成する ( CPU。全部消えたらオブジェクトも消える )
	/// </summary>
	/// <param name="pos">位置</param>
	/// <param name="pModelName">モデルのファイル名</param>
	/// <param name="nNum">破片の数</param>
	/// <param name="fSpeed">速さの最大</param>
	/// <param name="fScale">拡大率の最大</param>
	/// <param name="col">色</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateModelParticleBurst(const D3DXVECTOR3& pos, const char* pModelName, int nNum, float fSpeed = 4.0f, float fScale = 1.0f, const D3DXCOLOR& col = COLOR_WHITE);

	/// <summary>
	/// 攻撃の予兆の閃光を生成する ( 十字の光の線と中心の光が、細くなりながら消える )
	/// 画面のピクセル数で大きさを決めるので、遠くても同じ大きさに見える。一番手前に描く
	/// </summary>
	/// <param name="pos">位置 ( 付いていく相手がいる時は相手から見た位置 )</param>
	/// <param name="col">線の色</param>
	/// <param name="pFollow">付いていく相手 ( nullptr でその場 )</param>
	/// <returns>生成したオブジェクト ( 中心の光。線はこの子 )</returns>
	CGameObject* CreateWarningFlash(const D3DXVECTOR3& pos, const D3DXCOLOR& col = D3DXCOLOR(1.0f, 0.55f, 0.1f, 1.0f), CTransformComponent* pFollow = nullptr);

	/// <summary>
	/// 攻撃の予兆の閃光を生成する ( 細かく決める )
	/// </summary>
	/// <param name="pos">位置 ( 付いていく相手がいる時は相手から見た位置 )</param>
	/// <param name="desc">設定</param>
	/// <returns>生成したオブジェクト ( 中心の光。線はこの子 )</returns>
	CGameObject* CreateWarningFlash(const D3DXVECTOR3& pos, const FlashDesc& desc);

	/// <summary>
	/// 画面のブラーをかける ( 決めた時間だけ。始まりはだんだん強く、終わりはだんだん弱く )
	/// UI にはかからない
	/// </summary>
	/// <param name="nLife">かける時間 ( フレーム数。0 で消すまでずっと )</param>
	/// <param name="fAlpha">前の画面を残す強さ ( 0～1 )</param>
	/// <param name="fScale">前の画面の拡大率 ( 1 で残像だけ、大きいほど外へ流れる )</param>
	/// <param name="pFollow">流れの中心にする相手 ( nullptr で画面の真ん中 )</param>
	/// <returns>生成したオブジェクト ( 消すと止まる )</returns>
	CGameObject* CreateScreenBlur(int nLife, float fAlpha = 0.66f, float fScale = 1.01f, CTransformComponent* pFollow = nullptr);

	/// <summary>
	/// 画面のブラーをかける ( 細かく決める )
	/// </summary>
	/// <param name="pos">流れの中心にする位置 ( desc.isUseWorldPos の時。相手がいる時は相手から見た位置 )</param>
	/// <param name="desc">ブラーの設定</param>
	/// <param name="pFollow">付いていく相手 ( いると desc.isUseWorldPos は true になる )</param>
	/// <returns>生成したオブジェクト ( 消すと止まる )</returns>
	CGameObject* CreateScreenBlur(const D3DXVECTOR3& pos, const CBlurComponent::Desc& desc, CTransformComponent* pFollow = nullptr);

	/// <summary>
	/// キャラクターを決めた時間だけ光らせる ( 1色 + 輪郭の光を重ねる。光るコンポーネントが無ければ付ける )
	/// </summary>
	/// <param name="pTarget">光らせるオブジェクト ( モーションがあればパーツ全部 )</param>
	/// <param name="nFrame">光る時間 ( フレーム数。0 で Stop するまでずっと )</param>
	/// <param name="col">色 ( 透明度は強さ )</param>
	/// <param name="nFadeIn">だんだん強くなる時間</param>
	/// <param name="nFadeOut">だんだん弱くなる時間</param>
	/// <returns>光るコンポーネント ( 途中で止める時などに使う )</returns>
	CCharacterGlowComponent* StartCharacterGlow(CGameObject* pTarget, int nFrame, const D3DXCOLOR& col = D3DXCOLOR(1.0f, 0.35f, 0.7f, 1.0f), int nFadeIn = 4, int nFadeOut = 12);

	/// <summary>
	/// キャラクターの残像を決めた時間だけ出す ( 残像のコンポーネントが無ければ付ける )
	/// </summary>
	/// <param name="pTarget">残像を出すオブジェクト ( モーションがあればパーツ全部 )</param>
	/// <param name="nFrame">出す時間 ( フレーム数。0 で Stop するまでずっと )</param>
	/// <param name="col">色 ( 透明度は強さ )</param>
	/// <param name="nInterval">姿を写し取る間隔 ( フレーム数 )</param>
	/// <param name="nLife">写した姿が消えるまでの時間 ( フレーム数 )</param>
	/// <returns>残像のコンポーネント ( 途中で止める時などに使う )</returns>
	CAfterImageComponent* StartAfterImage(CGameObject* pTarget, int nFrame, const D3DXCOLOR& col = D3DXCOLOR(1.0f, 0.35f, 0.7f, 0.8f), int nInterval = 3, int nLife = 18);
};
