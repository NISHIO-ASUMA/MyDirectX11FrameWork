//=========================================================
//
// GPUパーティクルのエミッターコンポーネント [ gpu_particle_emitter_component.h ]
// Author : Asuma Nishio
//
// NOTE : 粒を出す・動かすのをコンピュートシェーダーで行う ( 数万～数十万個向け )
//        設定は CPU 版と同じ Particle::Desc を使う ( エフェクトのパーティクルはこちらが基本 )
//        使えないもの : pModelName ( モデル )・isSort ( 並べ替え )。加算で使うのがおすすめ
//        粒の数は GPU の中だけにあるので、CPU からは数えない
//        最大数を超えて出すと、古い粒から上書きする
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <array>
#include "component/component.h"
#include "component/particle_desc.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// GPUパーティクルのエミッターコンポーネントクラスを定義
//*********************************************************
class CGPUParticleEmitterComponent : public CComponent
{
public:

	using Desc = Particle::Desc;	// 設定 ( CPU 版と同じ )

	/// <summary>
	/// 生成処理
	/// </summary>
	/// <param name="desc">エミッターの設定</param>
	CGPUParticleEmitterComponent(const Desc& desc);
	~CGPUParticleEmitterComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void Play(void);								// 出し始める ( 出し続ける時間・始めの数もやり直す )
	void Stop(void) { m_isEmitting = false; }		// 出すのを止める ( 出ている粒はそのまま )
	void Clear(void);								// 出ている粒を全部消す
	void Burst(int nNum);							// 次の更新で一度に出す
	void SetRate(float fRate) { m_desc.fRate = fRate; }	// 1フレームに出す数の設定
	void SetDesc(const Desc& desc);					// 設定をまとめて変える ( 最大数が変わると出ている粒は消える )

	bool IsEmitting(void) const { return m_isEmitting; }	// 出している最中か
	bool IsAlive(void) const;								// 出している最中か、粒が残っているかもしれないか
	int GetMaxParticle(void) const { return m_desc.nMaxParticle; }	// 最大数
	int GetEmitNum(void) const { return m_nEmitNum; }		// このフレームに出した数
	const Desc& GetDesc(void) const { return m_desc; }		// 設定の取得

private:

	//*************************
	// 粒1つ ( particle_gpu_cs.hlsl と合わせる )
	//*************************
	struct GPU_PARTICLE
	{
		float aPos[3];		// 位置
		float fLife;		// 残りの寿命
		float aMove[3];		// 速度
		float fMaxLife;		// 最初の寿命
		float fSize;		// 始まりの大きさ
		float fRot;			// 回転
		float fSpin;		// 1フレームの回転
		UINT nFrame;		// 連番画像のマス
	};

	//*************************
	// 計算の値 ( particle_gpu_cs.hlsl の b0 と合わせる )
	//*************************
	struct COMPUTE_BUFFER
	{
		float aEmitterPos[4];	// 出す位置
		float aAxisX[4];		// エミッターの向き・拡大率 ( 行列の1行目 )
		float aAxisY[4];		// 2行目
		float aAxisZ[4];		// 3行目
		float aEmitDir[4];		// xyz : 出す向き  w : ばらつき
		float aGravity[4];		// xyz : 重力  w : 1フレームに残す速さ
		float aShapeSize[4];	// xyz : 形の大きさ  w : 形の種類
		float fSpeedMin;		// 速さの最小
		float fSpeedMax;		// 速さの最大
		float fSizeMin;			// 大きさの最小
		float fSizeMax;			// 大きさの最大
		float fSpinMin;			// 回転の最小
		float fSpinMax;			// 回転の最大
		float fLifeMin;			// 寿命の最小
		float fLifeMax;			// 寿命の最大
		UINT nEmitStart;		// 書き込み始める番号
		UINT nEmitCount;		// 出す数
		UINT nMaxParticle;		// 配列の大きさ
		UINT nSeed;				// 乱数の種
		UINT nRandomRot;		// 始めの回転をばらばらにするか
		UINT nNumFrame;			// 連番画像のマスの数
		UINT nRandomFrame;		// マスをランダムに選ぶか
		UINT nPadding;			// 16バイトに合わせる
	};

	//*************************
	// 描画の値 ( particle_gpu3d.hlsl の b6 と合わせる )
	//*************************
	struct DRAW_BUFFER
	{
		float aRight[4];		// 四角形の右
		float aUp[4];			// 四角形の上
		D3DXCOLOR startCol;		// 始まりの色
		D3DXCOLOR endCol;		// 消える時の色
		float aOffset[4];		// 位置に足す
		float fEndScale;		// 消える時の大きさの倍率
		float fAlphaClip;		// 描かない透明度
		UINT nDivX;				// 連番画像の横のマスの数
		UINT nDivY;				// 連番画像の縦のマスの数
		UINT nRandomFrame;		// マスをランダムに選ぶか
		UINT aPadding[3];		// 16バイトに合わせる
		float aEaseTable[64];	// 変わり方の表
	};

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr int NUM_VERTEX = 4;			// 頂点の数
		static constexpr int NUM_EASE = 64;				// 変わり方の表の数
		static constexpr UINT UPDATE_THREAD = 256;		// CSUpdate の1グループの数 ( hlsl の numthreads と合わせる )
		static constexpr UINT EMIT_THREAD = 64;			// CSEmit の1グループの数
		static constexpr UINT COMPUTE_SLOT = 0;			// 計算の値のスロット ( CS の b0 )
		static constexpr UINT UAV_SLOT = 0;				// 粒の配列のスロット ( CS の u0 )
		static constexpr UINT DRAW_SLOT = 6;			// 描画の値のスロット ( b6 )
		static constexpr UINT INSTANCE_SLOT = 1;		// 粒の配列のスロット ( VS の t1 )
	};

	HRESULT CreateParticleBuffer(void);				// 粒の配列を作る ( 中身は全部0 = 出ていない )
	void Dispatch(int nEmit, const D3DXMATRIX& mtxEmitter);	// GPU で動かして出す
	void MakeEaseTable(void);						// 変わり方の表を作る

	ComPtr<ID3D11Buffer> m_pVtxBuffer;					// 頂点バッファ ( 大きさ1の四角形 )
	ComPtr<ID3D11Buffer> m_pComputeBuffer;				// 計算の値の定数バッファ
	ComPtr<ID3D11Buffer> m_pDrawBuffer;					// 描画の値の定数バッファ
	ComPtr<ID3D11Buffer> m_pParticleBuffer;				// 粒の配列
	ComPtr<ID3D11UnorderedAccessView> m_pParticleUAV;	// 粒の配列を計算で読み書きするビュー
	ComPtr<ID3D11ShaderResourceView> m_pParticleSRV;	// 粒の配列を描画で読むビュー
	CTransformComponent* m_pTransform;					// 持ち主の空間情報
	Desc m_desc;										// エミッターの設定
	std::array<float, Config::NUM_EASE> m_aEaseTable;	// 変わり方の表
	D3DXVECTOR3 m_emitterPos;							// 今のエミッターの位置
	float m_fRateCount;									// 出す数の端数をためる
	int m_nTime;										// 出し始めてからのフレーム数
	int m_nPendingBurst;								// 次の更新で一度に出す数
	int m_nHead;										// 次に書き込む番号
	int m_nEmitNum;										// このフレームに出した数
	int m_nIdleTime;									// 最後に出してからのフレーム数
	UINT m_nSeed;										// 乱数の種
	int m_nTexIdx;										// テクスチャ番号
	bool m_isEmitting;									// 出している最中か
};
