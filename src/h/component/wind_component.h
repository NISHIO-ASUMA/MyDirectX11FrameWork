//=========================================================
//
// 風の線のコンポーネント [ wind_component.h ]
// Author : Asuma Nishio
//
// NOTE : 相手が速く動いている間、体のまわりに風の線を流す
//        線は波打つ細い帯で、いつもカメラの方を向く
//        頂点はワールドの位置なので、持ち主は原点に置く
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
#include "component/mesh_component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// 風の線のコンポーネントクラスを定義
//*********************************************************
class CWindComponent : public CMeshComponent
{
public:

	//*************************
	// 風の設定
	//*************************
	struct Desc
	{
		// 出し方
		int nMaxLine = 16;			// 同時に出せる線の数
		float fRate = 0.5f;			// 1フレームに出す数 ( 一番速い時 )
		float fMinSpeed = 2.0f;		// これより速く動くと出始める ( 1フレームに進む距離 )
		float fMaxSpeed = 3.2f;		// これより速いと一番多く出る

		// 出す場所 ( 相手から見た位置 )
		float fSideMin = 12.0f;		// 横の距離の最小
		float fSideMax = 34.0f;		// 横の距離の最大
		float fHeightMin = 6.0f;	// 高さの最小
		float fHeightMax = 76.0f;	// 高さの最大
		float fAhead = 45.0f;		// どれだけ前から流し始めるか

		// 線の形
		float fLengthMin = 70.0f;	// 長さの最小
		float fLengthMax = 125.0f;	// 長さの最大
		float fWidthMin = 2.2f;		// 太さの最小
		float fWidthMax = 4.0f;		// 太さの最大
		float fWave = 5.0f;			// 波打つ大きさ ( 0 でまっすぐ )
		int nDiv = 14;				// 線の分割数 ( 多いほどなめらかに曲がる )

		// 時間と色
		int nLifeMin = 18;			// 寿命の最小
		int nLifeMax = 28;			// 寿命の最大
		float fFollow = 0.35f;		// 相手に付いていく割合 ( 0 でその場に残る / 1 でずっと横にいる )
		D3DXCOLOR col = D3DXCOLOR(0.82f, 0.94f, 1.0f, 0.75f);	// 色
	};

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="wind">風の設定</param>
	/// <param name="desc">メッシュ共通の設定</param>
	CWindComponent(const Desc& wind, const Mesh::Desc& desc);
	~CWindComponent() override;

	void Update(void) override;

	void SetTarget(CTransformComponent* pTarget);				// 風をまとう相手の設定
	void SetEmit(bool isEmit) { m_isEmit = isEmit; }			// 新しい線を出すか ( 出ている線はそのまま消える )
	void SetWindDesc(const Desc& wind) { m_wind = wind; }		// 風の設定を変える

	bool IsEmit(void) const { return m_isEmit; }				// 新しい線を出す設定か
	int GetNumLine(void) const { return static_cast<int>(m_lines.size()); }	// 出ている線の数
	const Desc& GetWindDesc(void) const { return m_wind; }		// 風の設定の取得

protected:

	void BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx) override;

private:

	//*************************
	// 線1本
	//*************************
	struct Line
	{
		D3DXVECTOR3 pos;	// 流れ始める位置
		D3DXVECTOR3 dir;	// 進んでいる向き ( この反対へ流れる )
		D3DXVECTOR3 side;	// 横の向き ( 体から離れる方 )
		float fLength;		// 長さ
		float fWidth;		// 太さ
		float fWave;		// 波打つ大きさ
		float fWaveNum;		// 波の数
		float fPhase;		// 波の始まりのずれ
		int nTime;			// 出てからの時間
		int nLife;			// 寿命
	};

	void AddLine(const D3DXVECTOR3& pos);									// 線を1本出す
	D3DXVECTOR3 GetLinePos(const Line& line, float fDist) const;			// 線の上の位置 ( 流れ始めた所からの距離 )
	float RandomRange(float fMin, float fMax);								// 範囲の中の乱数

	Desc m_wind;						// 風の設定
	std::vector<Line> m_lines;			// 出ている線
	std::mt19937 m_random;				// 乱数
	CTransformComponent* m_pTarget;		// 風をまとう相手
	D3DXVECTOR3 m_posOld;				// 1フレーム前の相手の位置
	D3DXVECTOR3 m_dir;					// 相手の進んでいる向き
	float m_fSpeed;						// 相手の速さ ( 急に変わらないようにした値 )
	float m_fRateCount;					// 出す数の端数をためる
	bool m_isEmit;						// 新しい線を出すか
};
