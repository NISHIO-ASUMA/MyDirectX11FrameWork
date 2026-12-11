//=========================================================
//
// 物理の接触を受け取る処理 [ physics_contact_listener.h ]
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
#include <mutex>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Body/BodyID.h>

//*********************************************************
// 接触の受け取りクラスを定義
// Jolt の別スレッドから呼ばれるので、ここでは記録だけする
//*********************************************************
class CPhysicsContactListener final : public JPH::ContactListener
{
public:

	//*************************
	// 接触の記録
	//*************************
	struct EVENT
	{
		enum TYPE
		{
			TYPE_ADDED,		// 触れ始めた
			TYPE_REMOVED,	// 離れた
			TYPE_MAX
		};

		TYPE type;			// 種類
		JPH::BodyID body1;	// 剛体1
		JPH::BodyID body2;	// 剛体2
		bool isSensor;		// どちらかがトリガーか ( 離れた時は不明 )
	};

	void OnContactAdded(const JPH::Body& inBody1, const JPH::Body& inBody2, const JPH::ContactManifold& inManifold, JPH::ContactSettings& ioSettings) override;
	void OnContactRemoved(const JPH::SubShapeIDPair& inSubShapePair) override;

	/// <summary>
	/// 貯まった記録を取り出す ( メインスレッドで呼ぶ )
	/// </summary>
	/// <param name="outEvents">取り出し先 ( 中身は入れ替わる )</param>
	void PopEvents(std::vector<EVENT>& outEvents);

private:

	std::mutex m_mutex;				// 別スレッド対策
	std::vector<EVENT> m_events;	// 貯まった記録
};
