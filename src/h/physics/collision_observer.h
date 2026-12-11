//=========================================================
//
// 当たり判定の通知処理 [ collision_observer.h ]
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
#include "physics/physics_contact_listener.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CGameObject;

//*********************************************************
// 当たり判定の通知クラスを定義
// 接触の記録から Enter / Exit を作り、オブジェクトへ通知する
//*********************************************************
class CCollisionObserver
{
public:

	CCollisionObserver();
	~CCollisionObserver();

	// コピー禁止
	CCollisionObserver(const CCollisionObserver&) = delete;
	CCollisionObserver& operator=(const CCollisionObserver&) = delete;

	void Register(const JPH::BodyID& bodyID, CGameObject* pObject);	// 通知先の登録
	void Unregister(const JPH::BodyID& bodyID);						// 通知先の解除

	/// <summary>
	/// 記録を処理して通知する ( 物理の更新の後に呼ぶ )
	/// </summary>
	void Dispatch(CPhysicsContactListener& listener);

	void Clear(void);	// 全部消す

private:

	//*************************
	// 触れている組
	//*************************
	struct PAIR
	{
		JPH::BodyID body1;	// 剛体1
		JPH::BodyID body2;	// 剛体2
		int nCount;			// 触れている部分の数
		bool isTrigger;		// トリガーの組か
		bool isNew;			// このフレームで触れ始めたか
	};

	//*************************
	// 通知の種類
	//*************************
	enum NOTIFY
	{
		NOTIFY_ENTER,	// 触れ始めた
		NOTIFY_STAY,	// 触れ続けている
		NOTIFY_EXIT,	// 離れた
		NOTIFY_MAX
	};

	static JPH::uint64 MakeKey(const JPH::BodyID& body1, const JPH::BodyID& body2);
	CGameObject* FindObject(const JPH::BodyID& bodyID) const;
	void Notify(const PAIR& pair, NOTIFY notify) const;

	std::unordered_map<JPH::uint32, CGameObject*> m_mapObjects;	// 剛体 → オブジェクト
	std::unordered_map<JPH::uint64, PAIR> m_mapPairs;				// 触れている組
	std::vector<CPhysicsContactListener::EVENT> m_events;			// 処理中の記録
	std::vector<PAIR> m_stayPairs;									// Stay を送る組
};
