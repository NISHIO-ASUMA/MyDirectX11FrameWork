//=========================================================
//
// 当たり判定の通知処理 [ collision_observer.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "physics/collision_observer.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "object/game_object.h"

//=========================================================
// コンストラクタ
//=========================================================
CCollisionObserver::CCollisionObserver() : m_mapObjects{},
m_mapPairs{},
m_events{},
m_stayPairs{}
{

}
//=========================================================
// デストラクタ
//=========================================================
CCollisionObserver::~CCollisionObserver()
{
	Clear();
}
//=========================================================
// 通知先の登録
//=========================================================
void CCollisionObserver::Register(const JPH::BodyID& bodyID, CGameObject* pObject)
{
	if (bodyID.IsInvalid() || pObject == nullptr) return;

	m_mapObjects[bodyID.GetIndexAndSequenceNumber()] = pObject;
}
//=========================================================
// 通知先の解除
//=========================================================
void CCollisionObserver::Unregister(const JPH::BodyID& bodyID)
{
	if (bodyID.IsInvalid()) return;

	m_mapObjects.erase(bodyID.GetIndexAndSequenceNumber());

	// この剛体が入っている組も消す ( 相手には Exit を送らない )
	for (auto itr = m_mapPairs.begin(); itr != m_mapPairs.end();)
	{
		if (itr->second.body1 == bodyID || itr->second.body2 == bodyID)
		{
			itr = m_mapPairs.erase(itr);
		}
		else
		{
			++itr;
		}
	}
}
//=========================================================
// 記録を処理して通知する
//=========================================================
void CCollisionObserver::Dispatch(CPhysicsContactListener& listener)
{
	listener.PopEvents(m_events);

	for (const auto& event : m_events)
	{
		const JPH::uint64 key = MakeKey(event.body1, event.body2);

		if (event.type == CPhysicsContactListener::EVENT::TYPE_ADDED)
		{
			// 片方でも登録されていない剛体なら扱わない
			if (FindObject(event.body1) == nullptr || FindObject(event.body2) == nullptr) continue;

			auto itr = m_mapPairs.find(key);
			if (itr == m_mapPairs.end())
			{
				// 初めて触れた組
				PAIR pair;
				pair.body1 = event.body1;
				pair.body2 = event.body2;
				pair.nCount = 1;
				pair.isTrigger = event.isSensor;
				pair.isNew = true;

				m_mapPairs.emplace(key, pair);
				Notify(pair, NOTIFY_ENTER);
			}
			else
			{
				// 別の部分でも触れた
				itr->second.nCount++;
			}
		}
		else
		{
			auto itr = m_mapPairs.find(key);
			if (itr == m_mapPairs.end()) continue;

			// 触れている部分が全部離れたら Exit
			itr->second.nCount--;
			if (itr->second.nCount <= 0)
			{
				const PAIR pair = itr->second;
				m_mapPairs.erase(itr);
				Notify(pair, NOTIFY_EXIT);
			}
		}
	}

	m_events.clear();

	// 前のフレームから触れ続けている組に Stay ( 通知中に組が消えても大丈夫なように写してから送る )
	m_stayPairs.clear();
	for (auto& pair : m_mapPairs)
	{
		if (!pair.second.isNew) m_stayPairs.push_back(pair.second);
		pair.second.isNew = false;
	}

	for (const auto& pair : m_stayPairs)
	{
		Notify(pair, NOTIFY_STAY);
	}

	m_stayPairs.clear();
}
//=========================================================
// 全部消す
//=========================================================
void CCollisionObserver::Clear(void)
{
	m_mapObjects.clear();
	m_mapPairs.clear();
	m_events.clear();
	m_stayPairs.clear();
}
//=========================================================
// 組のキーを作る ( 順番が逆でも同じキーにする )
//=========================================================
JPH::uint64 CCollisionObserver::MakeKey(const JPH::BodyID& body1, const JPH::BodyID& body2)
{
	JPH::uint64 id1 = body1.GetIndexAndSequenceNumber();
	JPH::uint64 id2 = body2.GetIndexAndSequenceNumber();
	if (id1 > id2) std::swap(id1, id2);

	return (id1 << 32) | id2;
}
//=========================================================
// 剛体からオブジェクトを探す
//=========================================================
CGameObject* CCollisionObserver::FindObject(const JPH::BodyID& bodyID) const
{
	auto itr = m_mapObjects.find(bodyID.GetIndexAndSequenceNumber());
	if (itr == m_mapObjects.end()) return nullptr;

	return itr->second;
}
//=========================================================
// 両方のオブジェクトへ通知
//=========================================================
void CCollisionObserver::Notify(const PAIR& pair, NOTIFY notify) const
{
	CGameObject* pObject1 = FindObject(pair.body1);
	CGameObject* pObject2 = FindObject(pair.body2);
	if (pObject1 == nullptr || pObject2 == nullptr) return;

	switch (notify)
	{
	case NOTIFY_ENTER:
		if (pair.isTrigger) { pObject1->NotifyTriggerEnter(pObject2); pObject2->NotifyTriggerEnter(pObject1); }
		else				{ pObject1->NotifyCollisionEnter(pObject2); pObject2->NotifyCollisionEnter(pObject1); }
		break;

	case NOTIFY_STAY:
		if (pair.isTrigger) { pObject1->NotifyTriggerStay(pObject2); pObject2->NotifyTriggerStay(pObject1); }
		else				{ pObject1->NotifyCollisionStay(pObject2); pObject2->NotifyCollisionStay(pObject1); }
		break;

	case NOTIFY_EXIT:
		if (pair.isTrigger) { pObject1->NotifyTriggerExit(pObject2); pObject2->NotifyTriggerExit(pObject1); }
		else				{ pObject1->NotifyCollisionExit(pObject2); pObject2->NotifyCollisionExit(pObject1); }
		break;

	default:
		break;
	}
}
