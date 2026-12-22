//=========================================================
//
// ゲームのオブジェクトに関する処理 [ game_object.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "object/game_object.h"

//=========================================================
// コンストラクタ
//=========================================================
CGameObject::CGameObject(PRIORITY priority) : m_priority(priority),
m_isDeath(false),
m_isActive(true),
m_nHitStop(0),
m_isHitStop(false),
m_nViewNo(0)
{

}
//=========================================================
// デストラクタ
//=========================================================
CGameObject::~CGameObject()
{
	// 終了処理を呼ばずに破棄された場合の保険
	Uninit();
}
//=========================================================
// 終了処理
//=========================================================
void CGameObject::Uninit(void)
{
	// 追加と逆の順番で終了処理
	for (auto itr = m_vecComponents.rbegin(); itr != m_vecComponents.rend(); ++itr)
	{
		if (*itr)
		{
			(*itr)->Uninit();
		}
	}

	// 表を先に消してから本体を破棄
	m_mapComponents.clear();
	m_vecComponents.clear();

	// 死亡フラグを立てる
	SetDeath();
}
//=========================================================
// コンポーネントの更新前処理
//=========================================================
void CGameObject::PreUpdateComponent(void)
{
	// 死亡・停止中は更新しない
	if (m_isDeath || !m_isActive) return;

	// ヒットストップ ( 止まるかはここで1回だけ決める )
	m_isHitStop = m_nHitStop > 0;
	if (m_isHitStop)
	{
		m_nHitStop--;
		return;
	}

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt])
		{
			m_vecComponents[nCnt]->PreUpdate();
		}
	}
}
//=========================================================
// コンポーネントの更新処理
//=========================================================
void CGameObject::UpdateComponent(void)
{
	// 死亡・停止中は更新しない
	if (m_isDeath || !m_isActive || m_isHitStop) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt])
		{
			m_vecComponents[nCnt]->Update();
		}
	}
}
//=========================================================
// コンポーネントの更新後処理
//=========================================================
void CGameObject::PostUpdateComponent(void)
{
	// 死亡・停止中は更新しない
	if (m_isDeath || !m_isActive || m_isHitStop) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt])
		{
			m_vecComponents[nCnt]->PostUpdate();
		}
	}
}
//=========================================================
// コンポーネントの描画処理
//=========================================================
void CGameObject::DrawComponent(void)
{
	// 死亡している場合は描画しない
	if (m_isDeath) return;

	// 優先順位の順番で描画
	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt])
		{
			m_vecComponents[nCnt]->Draw();
		}
	}
}
//=========================================================
// 触れ始めた通知
//=========================================================
void CGameObject::NotifyCollisionEnter(CGameObject* pOther)
{
	if (m_isDeath) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt]) m_vecComponents[nCnt]->OnCollisionEnter(pOther);
	}
}
//=========================================================
// 離れた通知
//=========================================================
void CGameObject::NotifyCollisionExit(CGameObject* pOther)
{
	if (m_isDeath) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt]) m_vecComponents[nCnt]->OnCollisionExit(pOther);
	}
}
//=========================================================
// トリガーに入った通知
//=========================================================
void CGameObject::NotifyTriggerEnter(CGameObject* pOther)
{
	if (m_isDeath) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt]) m_vecComponents[nCnt]->OnTriggerEnter(pOther);
	}
}
//=========================================================
// トリガーから出た通知
//=========================================================
void CGameObject::NotifyTriggerExit(CGameObject* pOther)
{
	if (m_isDeath) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt]) m_vecComponents[nCnt]->OnTriggerExit(pOther);
	}
}
//=========================================================
// 触れ続けている通知
//=========================================================
void CGameObject::NotifyCollisionStay(CGameObject* pOther)
{
	if (m_isDeath) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt]) m_vecComponents[nCnt]->OnCollisionStay(pOther);
	}
}
//=========================================================
// トリガーの中にいる通知
//=========================================================
void CGameObject::NotifyTriggerStay(CGameObject* pOther)
{
	if (m_isDeath) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt]) m_vecComponents[nCnt]->OnTriggerStay(pOther);
	}
}
