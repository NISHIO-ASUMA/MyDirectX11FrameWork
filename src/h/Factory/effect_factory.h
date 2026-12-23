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
#include "component/screen_effect_component.h"
#include "component/mesh_config.h"
#include "component/shockwave_component.h"
#include "camera/camera_shake_system.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;
class CCharacterGlowComponent;
class CAfterImageComponent;
class CTrailComponent;
class CLoadList;

//*********************************************************
// ファクトリー空間定義
//*********************************************************
namespace EffectFactory
{
	//*************************
	// 軌跡の設定
	//*************************
	struct TrailDesc
	{
		Mesh::TrailParam trail;									// 残す数・色・細くなり方
		const char* pTexName = "Effect/effect_trail.png";		// テクスチャ ( UV の縦は先0・根元1 )
		CRenderer::BLEND blend = CRenderer::BLEND_ADD;			// ブレンド
		float fIntensity = 1.5f;								// 明るさの倍率
		bool isDeathOnEnd = true;								// 消え終わったらオブジェクトも消すか
	};

	//*************************
	// 衝撃波の設定
	//*************************
	struct ShockwaveDesc
	{
		CShockwaveComponent::Desc wave;							// 広がり方・色・寿命
		int nDivRound = 64;										// 周りの分割数
		const char* pTexName = "Effect/effect_shockwave.png";	// テクスチャ ( UV の縦は外側0・内側1 )
		bool isFollowGround = true;								// 地面の起伏・波に沿わせるか
		float fGroundOffset = 2.0f;								// 地面からの高さ
		CRenderer::BLEND blend = CRenderer::BLEND_ADD;			// ブレンド
		bool isGlow = true;										// ライト無しの光るシェーダーで描くか
		float fIntensity = 1.5f;								// 明るさの倍率 ( 光るシェーダーの時 )
	};

	//*************************
	// ヒットエフェクトの設定 ( 斬った線 + 火花 + 相手の光 + 揺れ )
	//*************************
	struct HitDesc
	{
		D3DXCOLOR col = D3DXCOLOR(1.0f, 0.6f, 0.2f, 1.0f);		// 線と火花の色
		float fLineLength = 700.0f;								// 斬った線の長さ ( 画面のピクセル数 )
		float fLineWidth = 50.0f;								// 斬った線の太さ
		float fFlareSize = 200.0f;								// 中心の光の大きさ
		int nLife = 12;											// 線と光の出ている時間
		int nSpark = 60;										// 刃の向きへ飛ぶ火花の数 ( 0 で無し )
		float fSparkSpeed = 7.0f;								// 火花の速さ
		float fSparkSpread = 0.7f;								// 火花の広がり ( ラジアン )
		int nScatter = 50;										// まわりへ散る軽い火花の数 ( 0 で無し )
		float fScatterSpeed = 3.0f;								// 軽い火花の速さ
		int nGlowFrame = 6;										// 相手が光る時間 ( 0 で無し )
		D3DXCOLOR glowCol = D3DXCOLOR(1.0f, 0.8f, 0.6f, 1.0f);	// 相手の光の色
		float fShake = 0.8f;									// カメラの揺れ ( 0 で無し )
	};

	//*************************
	// パリィのエフェクトの設定 ( 時間は全部フレーム数 )
	//*************************
	struct ParryDesc
	{
		HitDesc hit;												// 弾いた所の光と火花

		CBlurComponent::Desc blur;									// 一瞬だけかけるブラー ( 中心は弾いた位置 )

		D3DXCOLOR glowCol = D3DXCOLOR(1.0f, 0.35f, 0.7f, 1.0f);		// 体の光の色
		int nGlowFrame = 30;										// 体が光る時間 ( 0 で無し )

		D3DXCOLOR imageCol = D3DXCOLOR(1.0f, 0.35f, 0.7f, 0.8f);	// 残像の色
		int nImageFrame = 30;										// 残像を写し続ける時間 ( 0 で無し )
		int nImageInterval = 2;										// 残像を写す間隔 ( 小さいほど多い )
		int nImageLife = 20;										// 残像が消えるまでの時間

		int nBodyFrame = 40;										// 体から光の粒を出す時間 ( 0 で無し )
		D3DXCOLOR bodyCol = D3DXCOLOR(1.0f, 0.82f, 0.25f, 1.0f);	// 体から出る光の粒の色

		int nDustFrame = 50;										// 滑る足元に土ぼこりを出す時間 ( 0 で無し )

		bool isShake = true;										// カメラを振動させるか
		CCameraShakeSystem::Desc shake;								// 振動の設定

		bool isScreen = true;										// 画面の色を変えて、スピードラインを出すか
		CScreenEffectComponent::Desc screen;						// 画面の色とスピードラインの設定

		int nSlowFrame = 20;										// 時間を遅くする時間 ( 0 で無し )
		float fSlowRate = 0.2f;										// 時間の速さ ( 1 で普通 )

		// 最初の値 ( 普通のヒットより強くする )
		ParryDesc()
		{
			hit.fFlareSize = 320.0f;
			hit.nSpark = 200;
			hit.fSparkSpeed = 11.0f;
			hit.nScatter = 180;
			hit.fScatterSpeed = 4.5f;
			hit.fShake = 0.0f;	// 揺れは下の振動でまとめて決める

			// 刀がぶつかった感じの、細かくて強い振動
			shake.fPower = 7.0f;
			shake.nLife = 26;
			shake.fSpeed = 1.9f;
			shake.fHorizontal = 0.9f;
			shake.fVertical = 1.0f;
			shake.ease = Tween::EASE_LINEAR;	// 同じ割合で弱くする ( 強い揺れが長めに残る )

			// すぐ強くなって、だんだん消える
			blur.fAlpha = 0.86f;
			blur.fScale = 1.04f;
			blur.nLife = 50;
			blur.nFadeIn = 1;
			blur.nFadeOut = 38;
			blur.isUseWorldPos = true;
		}
	};

	//*************************
	// たたきつけの設定 ( 波 + 衝撃波 + ブラー + 土ぼこり )
	//*************************
	struct SlamDesc
	{
		bool isWave = true;										// 地面を波打たせるか
		Mesh::WaveParam wave;									// 波の設定
		bool isShockwave = true;								// 衝撃波を出すか
		ShockwaveDesc shockwave;								// 衝撃波の設定
		bool isBlur = true;										// 画面のブラーをかけるか
		CBlurComponent::Desc blur;								// ブラーの設定 ( 中心はたたきつけた位置 )
		int nDust = 150;										// 土ぼこりの数 ( 0 で無し )
		D3DXCOLOR dustCol = D3DXCOLOR(0.8f, 0.7f, 0.55f, 1.0f);	// 土ぼこりの色
		float fDustSpeed = 4.0f;								// 土ぼこりの速さ
		bool isShake = true;									// カメラを揺らすか
		CCameraShakeSystem::Desc shake;							// 揺れの設定 ( 元の位置はたたきつけた位置 )
	};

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

	/// <summary>
	/// 地面を波打たせる ( たたきつけなど。位置の下の地面を探して起こす )
	/// </summary>
	/// <param name="pos">中心 ( ワールド )</param>
	/// <param name="fHeight">波の高さ</param>
	/// <param name="nLife">消えるまでの時間 ( フレーム数 )</param>
	/// <returns>地面が見つからなければ false</returns>
	bool CreateGroundWave(const D3DXVECTOR3& pos, float fHeight = 30.0f, int nLife = 90);

	/// <summary>
	/// 地面を波打たせる
	/// </summary>
	/// <param name="pos">中心 ( ワールド )</param>
	/// <param name="wave">波の設定</param>
	/// <param name="pField">波打たせる地面 ( nullptr なら位置の下の地面を探す )</param>
	/// <returns>地面が見つからなければ false</returns>
	bool CreateGroundWave(const D3DXVECTOR3& pos, const Mesh::WaveParam& wave, CGameObject* pField = nullptr);

	/// <summary>
	/// 地面を広がる衝撃波を出す
	/// </summary>
	/// <param name="pos">中心 ( ワールド )</param>
	/// <param name="col">色</param>
	/// <param name="fRadius">広がる半径</param>
	/// <param name="nLife">寿命 ( フレーム数 )</param>
	/// <param name="isFollowGround">地面の起伏・波に沿わせるか</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateShockwave(const D3DXVECTOR3& pos, const D3DXCOLOR& col = D3DXCOLOR(1.0f, 0.8f, 0.5f, 1.0f),
		float fRadius = 200.0f, int nLife = 40, bool isFollowGround = true);

	/// <summary>
	/// 地面を広がる衝撃波を出す
	/// </summary>
	/// <param name="pos">中心 ( ワールド )</param>
	/// <param name="desc">衝撃波の設定</param>
	/// <returns>生成したオブジェクト</returns>
	CGameObject* CreateShockwave(const D3DXVECTOR3& pos, const ShockwaveDesc& desc);

	/// <summary>
	/// 剣の軌跡を出す
	/// </summary>
	/// <param name="pTarget">キャラクター ( モーションがあればパーツから探す )</param>
	/// <param name="nPartIdx">武器のパーツ番号 ( -1 で pTarget そのもの )</param>
	/// <param name="base">刃の根元 ( パーツから見た位置 )</param>
	/// <param name="tip">刃の先 ( パーツから見た位置 )</param>
	/// <param name="nFrame">出す時間 ( フレーム数。0 で Stop までずっと )</param>
	/// <param name="col">色</param>
	/// <returns>軌跡のコンポーネント ( 途中で止める時などに使う )</returns>
	CTrailComponent* StartSwordTrail(CGameObject* pTarget, int nPartIdx, const D3DXVECTOR3& base, const D3DXVECTOR3& tip,
		int nFrame = 0, const D3DXCOLOR& col = D3DXCOLOR(0.6f, 0.85f, 1.0f, 1.0f));

	/// <summary>
	/// 剣の軌跡を出す
	/// </summary>
	/// <param name="pTarget">キャラクター ( モーションがあればパーツから探す )</param>
	/// <param name="nPartIdx">武器のパーツ番号 ( -1 で pTarget そのもの )</param>
	/// <param name="base">刃の根元 ( パーツから見た位置 )</param>
	/// <param name="tip">刃の先 ( パーツから見た位置 )</param>
	/// <param name="nFrame">出す時間 ( フレーム数。0 で Stop までずっと )</param>
	/// <param name="desc">軌跡の設定</param>
	/// <returns>軌跡のコンポーネント</returns>
	CTrailComponent* StartSwordTrail(CGameObject* pTarget, int nPartIdx, const D3DXVECTOR3& base, const D3DXVECTOR3& tip,
		int nFrame, const TrailDesc& desc);

	/// <summary>
	/// 攻撃が当たった時のエフェクトを出す
	/// </summary>
	/// <param name="pos">当たった位置</param>
	/// <param name="dir">刃の動いた向き ( 線の傾きと火花の向きになる )</param>
	/// <param name="pTarget">当たった相手 ( 光らせる。nullptr で光らせない )</param>
	/// <param name="fPower">強さの倍率</param>
	void CreateHitEffect(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pTarget = nullptr, float fPower = 1.0f);

	/// <summary>
	/// 攻撃が当たった時のエフェクトを出す
	/// </summary>
	/// <param name="pos">当たった位置</param>
	/// <param name="dir">刃の動いた向き</param>
	/// <param name="pTarget">当たった相手</param>
	/// <param name="desc">ヒットエフェクトの設定</param>
	void CreateHitEffect(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pTarget, const HitDesc& desc);

	/// <summary>
	/// カメラを揺らす
	/// </summary>
	/// <param name="fPower">揺れの大きさ</param>
	/// <param name="nLife">揺れる時間 ( フレーム数 )</param>
	/// <returns>揺らせなければ false ( 自由カメラ中など )</returns>
	bool CreateCameraShake(float fPower = 6.0f, int nLife = 30);

	/// <summary>
	/// カメラを揺らす
	/// </summary>
	/// <param name="desc">揺れの設定</param>
	/// <returns>揺らせなければ false ( 自由カメラ中など )</returns>
	bool CreateCameraShake(const CCameraShakeSystem::Desc& desc);

	/// <summary>
	/// 地面へのたたきつけ ( 波 + 衝撃波 + ブラー + 土ぼこりをまとめて出す )
	/// </summary>
	/// <param name="pos">たたきつけた位置 ( 高さは地面に合わせる )</param>
	/// <param name="fPower">強さの倍率 ( 波の高さ・衝撃波の広さ・ブラーの強さ・土ぼこりの数に掛ける )</param>
	void CreateGroundSlam(const D3DXVECTOR3& pos, float fPower = 1.0f);

	/// <summary>
	/// 地面へのたたきつけ
	/// </summary>
	/// <param name="pos">たたきつけた位置 ( 高さは地面に合わせる )</param>
	/// <param name="desc">たたきつけの設定</param>
	void CreateGroundSlam(const D3DXVECTOR3& pos, const SlamDesc& desc);

	/// <summary>
	/// 画面の色を変えて、スピードラインを出す
	/// </summary>
	/// <param name="pos">スピードラインの中心</param>
	/// <param name="desc">演出の設定</param>
	/// <returns>生成したオブジェクト ( 時間が来たら自分で消える )</returns>
	CGameObject* CreateScreenEffect(const D3DXVECTOR3& pos, const CScreenEffectComponent::Desc& desc = CScreenEffectComponent::Desc());

	/// <summary>
	/// 体から光の粒を出す ( 相手に付いていき、出た粒はその場に残るので、動くと尾を引く )
	/// </summary>
	/// <param name="pTarget">光の粒を出す相手</param>
	/// <param name="nFrame">出す時間 ( フレーム数 )</param>
	/// <param name="col">粒の色</param>
	/// <returns>生成したオブジェクト ( 粒が全部消えたら自分で消える )</returns>
	CGameObject* CreateBodySpark(CGameObject* pTarget, int nFrame, const D3DXCOLOR& col = D3DXCOLOR(1.0f, 0.82f, 0.25f, 1.0f));

	/// <summary>
	/// 滑る足元に土ぼこりを出す ( 相手に付いていき、出た粒はその場に残る )
	/// </summary>
	/// <param name="pTarget">滑っている相手</param>
	/// <param name="nFrame">出す時間 ( フレーム数 )</param>
	/// <returns>生成したオブジェクト ( 粒が全部消えたら自分で消える )</returns>
	CGameObject* CreateSlideDust(CGameObject* pTarget, int nFrame);

	/// <summary>
	/// パリィで弾いた時のエフェクトを出す ( 火花 + ブラー + 体の光 + 残像 + 足元の土ぼこり + 画面の色 + スピードライン + スローモーション )
	/// </summary>
	/// <param name="pos">弾いた位置</param>
	/// <param name="dir">刃の動いた向き</param>
	/// <param name="pPlayer">弾いた方</param>
	/// <param name="pEnemy">弾かれた方</param>
	/// <param name="desc">パリィのエフェクトの設定</param>
	void CreateParryEffect(const D3DXVECTOR3& pos, const D3DXVECTOR3& dir, CGameObject* pPlayer, CGameObject* pEnemy,
		const ParryDesc& desc = ParryDesc());

	/// <summary>
	/// エフェクトで使うテクスチャを読み込みリストに書く ( エフェクトを使うシーンの SetupLoad から呼ぶ )
	/// </summary>
	/// <param name="list">読み込みリスト</param>
	void SetupLoad(CLoadList& list);
};
