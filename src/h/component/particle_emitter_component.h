//=========================================================
//
// パーティクルのエミッターコンポーネント [ particle_emitter_component.h ]
// Author : Asuma Nishio
//
// NOTE : 持ち主の位置から粒を出して動かし、全部の粒を1回の描画命令で描く
//        普段は GPU 版 ( CGPUParticleEmitterComponent ) を使い、モデル・並べ替え・粒の数が要る時だけこちら
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <random>
#include <vector>
#include "component/component.h"
#include "core/renderer.h"
#include "component/particle_desc.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// パーティクルのエミッターコンポーネントクラスを定義
//*********************************************************
class CParticleEmitterComponent : public CComponent
{
public:

	using Desc = Particle::Desc;	// 設定 ( GPU 版と同じ )

	/// <summary>
	/// 生成処理
	/// </summary>
	/// <param name="desc">エミッターの設定</param>
	CParticleEmitterComponent(const Desc& desc);
	~CParticleEmitterComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void Play(void);								// 出し始める ( 出し続ける時間・始めの数もやり直す )
	void Stop(void) { m_isEmitting = false; }		// 出すのを止める ( 出ている粒はそのまま )
	void Clear(void) { m_particles.clear(); }		// 出ている粒を全部消す
	void Burst(int nNum);							// 次の更新で一度に出す
	void SetRate(float fRate) { m_desc.fRate = fRate; }	// 1フレームに出す数の設定
	void SetDesc(const Desc& desc);					// 設定をまとめて変える

	bool IsEmitting(void) const { return m_isEmitting; }	// 出している最中か
	bool IsAlive(void) const { return m_isEmitting || m_nPendingBurst > 0 || !m_particles.empty(); }	// 出している最中か、粒が残っているか
	int GetNumParticle(void) const { return static_cast<int>(m_particles.size()); }	// 出ている粒の数
	const Desc& GetDesc(void) const { return m_desc; }		// 設定の取得

private:

	//*************************
	// 粒1つ ( CPU で動かす値 )
	//*************************
	struct PARTICLE
	{
		D3DXVECTOR3 pos;	// 位置
		D3DXVECTOR3 move;	// 速度
		D3DXVECTOR3 axis;	// 回転の軸 ( モデルの時 )
		float fSize;		// 始まりの大きさ
		float fRot;			// 回転
		float fSpin;		// 1フレームの回転
		int nLife;			// 残りの寿命
		int nMaxLife;		// 最初の寿命
		int nFrame;			// 連番画像のマス ( ランダムの時 )
	};

	//*************************
	// 粒1つ ( シェーダーへ渡す値。particle3d.hlsl と合わせる )
	//*************************
	struct PARTICLE_DATA
	{
		D3DXVECTOR3 pos;	// 位置
		float fRot;			// 回転
		D3DXCOLOR col;		// 色
		float aUV[4];		// xy:左上 zw:大きさ
		D3DXVECTOR2 size;	// 大きさ
		float aPadding[2];	// 16バイトに合わせる
	};

	//*************************
	// シェーダーへ渡す値 ( particle3d.hlsl の b6 と合わせる )
	//*************************
	struct PARTICLE_BUFFER
	{
		float aRight[4];	// 四角形の右
		float aUp[4];		// 四角形の上
		float fAlphaClip;	// 描かない透明度
		float aPadding[3];	// 16バイトに合わせる
	};

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr int NUM_VERTEX = 4;			// 頂点の数
		static constexpr UINT PARTICLE_SLOT = 6;		// パーティクルの値のスロット ( b6 )
		static constexpr UINT INSTANCE_SLOT = 1;		// 粒の配列のスロット ( t1 )
	};

	HRESULT CreateParticleBuffer(int nNumParticle);	// 粒の配列を作る
	void DrawBillboard(void);						// 四角形で描く
	void DrawModel(void);							// モデルで描く ( CInstancingRenderer へためる )
	void CalcLife(const PARTICLE& particle, float& fRate, float& fEase) const;	// 寿命の進みと変わり方
	void RegisterResource(void);					// テクスチャ・モデルの登録
	void UpdateParticle(void);						// 粒を動かす・消す
	void Emit(const D3DXMATRIX& mtxEmitter);		// 粒を1つ出す
	D3DXVECTOR3 RandomDir(const D3DXVECTOR3& dir);	// 向きをばらつかせる
	D3DXVECTOR3 RandomAxis(void);					// ばらばらの向きの軸
	float Random(float fMin, float fMax);			// 範囲の乱数
	int Random(int nMin, int nMax);					// 範囲の乱数 ( 整数 )

	ComPtr<ID3D11Buffer> m_pVtxBuffer;				// 頂点バッファ ( 大きさ1の四角形 )
	ComPtr<ID3D11Buffer> m_pParticleBuffer;			// パーティクルの値の定数バッファ
	ComPtr<ID3D11Buffer> m_pInstanceBuffer;			// 粒の配列
	ComPtr<ID3D11ShaderResourceView> m_pInstanceSRV;	// 粒の配列をシェーダーで読むビュー
	CTransformComponent* m_pTransform;				// 持ち主の空間情報
	Desc m_desc;									// エミッターの設定
	std::vector<PARTICLE> m_particles;				// 出ている粒
	std::vector<std::pair<float, int>> m_sortList;	// 奥から描く時の並び ( 距離と番号 )
	std::mt19937 m_random;							// 乱数
	D3DXVECTOR3 m_emitterPos;						// 今のエミッターの位置
	float m_fRateCount;								// 出す数の端数をためる
	int m_nCapacity;								// 粒の配列の大きさ
	int m_nTime;									// 出し始めてからのフレーム数
	int m_nPendingBurst;							// 次の更新で一度に出す数
	int m_nTexIdx;									// テクスチャ番号
	int m_nModelIdx;								// モデル番号 ( -1 で四角形 )
	bool m_isEmitting;								// 出している最中か
};
