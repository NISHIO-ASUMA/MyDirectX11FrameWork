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

//*********************************************************
// ファクトリー空間定義
//*********************************************************
namespace EffectFactory
{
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
};
