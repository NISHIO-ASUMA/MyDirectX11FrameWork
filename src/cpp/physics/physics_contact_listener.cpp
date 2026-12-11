//=========================================================
//
// 物理の接触を受け取る処理 [ physics_contact_listener.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "physics/physics_contact_listener.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <Jolt/Physics/Body/Body.h>

//=========================================================
// 触れ始めた
//=========================================================
void CPhysicsContactListener::OnContactAdded(const JPH::Body& inBody1, const JPH::Body& inBody2, const JPH::ContactManifold& /*inManifold*/, JPH::ContactSettings& /*ioSettings*/)
{
	EVENT event;
	event.type = EVENT::TYPE_ADDED;
	event.body1 = inBody1.GetID();
	event.body2 = inBody2.GetID();
	event.isSensor = inBody1.IsSensor() || inBody2.IsSensor();

	std::lock_guard<std::mutex> lock(m_mutex);
	m_events.push_back(event);
}
//=========================================================
// 離れた
//=========================================================
void CPhysicsContactListener::OnContactRemoved(const JPH::SubShapeIDPair& inSubShapePair)
{
	EVENT event;
	event.type = EVENT::TYPE_REMOVED;
	event.body1 = inSubShapePair.GetBody1ID();
	event.body2 = inSubShapePair.GetBody2ID();
	event.isSensor = false;

	std::lock_guard<std::mutex> lock(m_mutex);
	m_events.push_back(event);
}
//=========================================================
// 貯まった記録を取り出す
//=========================================================
void CPhysicsContactListener::PopEvents(std::vector<EVENT>& outEvents)
{
	outEvents.clear();

	std::lock_guard<std::mutex> lock(m_mutex);
	outEvents.swap(m_events);
}
