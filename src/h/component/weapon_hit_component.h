//=========================================================
//
// 武器の当たり判定のコンポーネント [ weapon_hit_component.h ]
// Author : Asuma Nishio
//
// NOTE : 刃の通った所にレイを飛ばして、当たった相手を SetOnHit の関数で知らせる
//        相手には剛体が必要 ( グループは Desc の mask で決める )
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <functional>
#include "component/component.h"
#include "physics/physics_layer.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CGameObject;
class CTransformComponent;

//*********************************************************
// 武器の当たり判定のコンポーネントクラスを定義
//*********************************************************
class CWeaponHitComponent : public CComponent
{
public:

	//*************************
	// 設定
	//*************************
	struct Desc
	{
		int nPartIdx = -1;										// 武器のパーツ番号 ( -1 で持ち主そのもの )
		D3DXVECTOR3 base = VECTOR3_NULL;						// 刃の根元 ( パーツから見た位置 )
		D3DXVECTOR3 tip = D3DXVECTOR3(0.0f, 1.0f, 0.0f);		// 刃の先
		float fMinSpeed = 5.0f;									// 刃の先がこれより遅い時は当てない ( 構えなど )
		PhysicsGroup::Type mask = PhysicsGroup::GROUP_ENEMY;	// 当てる相手
		int nHitStop = 2;										// 当たった時に自分と相手を止める時間 ( 0 で無し )
	};

	//*************************
	// 当たった情報
	//*************************
	struct HIT
	{
		CGameObject* pObject = nullptr;		// 当たった相手
		D3DXVECTOR3 pos = VECTOR3_NULL;		// 当たった位置
		D3DXVECTOR3 dir = VECTOR3_NULL;		// 刃の動いた向き
	};

	CWeaponHitComponent();
	explicit CWeaponHitComponent(const Desc& desc);
	~CWeaponHitComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	/// <summary>
	/// 判定を始める
	/// </summary>
	/// <param name="nFrame">判定する時間 ( フレーム数 )</param>
	/// <param name="nHitInterval">同じ相手にまた当たるまでの時間 ( 0 で1回だけ。連続攻撃の時に使う )</param>
	void Start(int nFrame, int nHitInterval = 0);
	void Stop(void) { m_nTime = 0; }											// 判定をやめる

	void SetDesc(const Desc& desc);												// 設定の変更 ( 武器を替えた時など )
	void SetOnHit(std::function<void(const HIT&)> onHit) { m_onHit = onHit; }	// 当たった時に呼ぶ関数

	/// <summary>
	/// 当てていい相手かを調べる関数を決める ( 回避の無敵など。false を返すと当たらなかったことになる )
	/// </summary>
	/// <param name="onCheck">調べる関数 ( 無しなら全員に当たる )</param>
	void SetOnCheck(std::function<bool(CGameObject*)> onCheck) { m_onCheck = onCheck; }

	bool IsActive(void) const { return m_nTime > 0; }		// 判定中か
	const Desc& GetDesc(void) const { return m_desc; }		// 設定の取得

private:

	//*************************
	// もう当たった相手
	//*************************
	struct HitTarget
	{
		CGameObject* pObject;	// 相手 ( 比べるだけに使う )
		int nCool;				// また当たるまでの残り
	};

	bool CanHit(const CGameObject* pObject) const;	// まだ当てていない相手か
	void FindWeapon(void);							// 武器の空間情報を探す

	Desc m_desc;								// 設定
	std::function<void(const HIT&)> m_onHit;	// 当たった時に呼ぶ関数
	std::function<bool(CGameObject*)> m_onCheck;	// 当てていい相手かを調べる関数
	std::vector<HitTarget> m_targets;			// もう当たった相手
	CTransformComponent* m_pWeapon;				// 武器の空間情報
	D3DXVECTOR3 m_lastBase;						// 前のフレームの根元
	D3DXVECTOR3 m_lastTip;						// 前のフレームの先
	int m_nTime;								// 残りの判定時間
	int m_nHitInterval;							// また当たるまでの時間
	bool m_isFirst;								// 始めのフレームか
};
