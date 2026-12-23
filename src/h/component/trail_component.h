//=========================================================
//
// 軌跡のコンポーネント [ trail_component.h ]
// Author : Asuma Nishio
//
// NOTE : 相手 ( 武器のパーツなど ) の根元と先の位置を毎フレーム記録して帯でつなぐ
//        頂点はワールドの位置なので、持ち主は原点・回転なしにしておく
//        UV : 横は新しい所が0・古い所が1 / 縦は先が0・根元が1
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/mesh_component.h"

//*********************************************************
// 軌跡のコンポーネントクラスを定義
//*********************************************************
class CTrailComponent : public CMeshComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="trail">軌跡の形</param>
	/// <param name="desc">メッシュ共通の設定</param>
	CTrailComponent(const Mesh::TrailParam& trail = Mesh::TrailParam(), const Mesh::Desc& desc = Mesh::Desc());
	~CTrailComponent() override;

	void Update(void) override;

	/// <summary>
	/// 追いかける相手の設定
	/// </summary>
	/// <param name="pTarget">相手の空間情報</param>
	/// <param name="base">根元 ( 相手から見た位置 )</param>
	/// <param name="tip">先 ( 相手から見た位置 )</param>
	void SetTarget(CTransformComponent* pTarget, const D3DXVECTOR3& base, const D3DXVECTOR3& tip);

	void Start(int nFrame = 0);		// 記録を始める ( フレーム数。0 で Stop までずっと )
	void Stop(void);				// 記録をやめる ( 残っている所はだんだん消える )
	void Clear(void);				// 全部消す
	void SetStopObject(const CGameObject* pObject) { m_pStopObject = pObject; }	// これがヒットストップ中は一緒に止まる
	void SetDeathOnEnd(bool isDeath) { m_isDeathOnEnd = isDeath; }	// 消え終わったら持ち主を消すか

	/// <summary>
	/// 決めた相手と一緒に止まる設定の軌跡を、全部やめる ( 攻撃の途中でよろけた時など )
	/// </summary>
	/// <param name="pObject">SetStopObject で決めた相手</param>
	static void StopAll(const CGameObject* pObject);

	bool IsEmit(void) const { return m_isEmit; }							// 記録中か
	bool IsAlive(void) const { return m_isEmit || !m_points.empty(); }		// まだ見えているか
	int GetNumPoint(void) const { return static_cast<int>(m_points.size()); }	// 残っている位置の数

protected:

	void BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx) override;

private:

	//*************************
	// 記録した位置
	//*************************
	struct Point
	{
		D3DXVECTOR3 base;	// 根元
		D3DXVECTOR3 tip;	// 先
	};

	void AddPoint(void);	// 今の相手の位置を記録

	static std::vector<CTrailComponent*> m_trails;	// 今ある軌跡の一覧

	Mesh::TrailParam m_trail;				// 軌跡の形
	std::vector<Point> m_points;			// 記録した位置 ( 0 が一番新しい )
	CTransformComponent* m_pTarget;			// 追いかける相手
	const CGameObject* m_pStopObject;		// 一緒に止まる相手
	D3DXVECTOR3 m_base;						// 根元 ( 相手から見た位置 )
	D3DXVECTOR3 m_tip;						// 先 ( 相手から見た位置 )
	int m_nEmitTime;						// 残りの記録時間 ( 0 でずっと )
	bool m_isEmit;							// 記録中か
	bool m_isDeathOnEnd;					// 消え終わったら持ち主を消すか
};
