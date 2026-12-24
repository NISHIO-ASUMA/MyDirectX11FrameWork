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

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"

//=========================================================
// コンストラクタ
//=========================================================
CGameObject::CGameObject(PRIORITY priority) : m_priority(priority),
m_isDeath(false),
m_isActive(true),
m_nHitStop(0),
m_isHitStop(false),
m_nSlowTime(0),
m_fSlowRate(1.0f),
m_fSlowStep(0.0f),
m_isSlowSkip(false),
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
	m_isSlowSkip = false;
	if (m_isHitStop)
	{
		m_nHitStop--;
		return;
	}

	// このオブジェクトだけ遅くしている間は、何フレームかに1回だけ動かす
	if (m_nSlowTime > 0 && !CManager::GetInstance()->IsSlow())
	{
		m_nSlowTime--;
		m_fSlowStep += m_fSlowRate;
		if (m_fSlowStep < 1.0f)
		{
			// 軌跡なども一緒に止まるように、ヒットストップと同じ扱いにする
			m_isSlowSkip = true;
			m_isHitStop = true;
			return;
		}
		m_fSlowStep -= 1.0f;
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
	// 遅くしていて動かさないフレームは、途中の見た目だけ作る
	if (m_isSlowSkip)
	{
		UpdateSlowComponent(m_fSlowStep);
		return;
	}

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

	// 遅くしている間は、動かしたフレームも次までの途中を見せる ( 動く間隔をそろえる )
	if (m_nSlowTime > 0 && !CManager::GetInstance()->IsSlow()) UpdateSlowComponent(m_fSlowStep);
}
//=========================================================
// 時間を遅くしている間の、途中の見た目にする
//=========================================================
void CGameObject::UpdateSlowComponent(float fRate)
{
	if (m_isDeath || !m_isActive) return;

	// 本当のヒットストップ中は止めたままにする
	if (m_isHitStop && !m_isSlowSkip) return;

	for (size_t nCnt = 0; nCnt < m_vecComponents.size(); nCnt++)
	{
		if (m_vecComponents[nCnt])
		{
			m_vecComponents[nCnt]->UpdateSlow(fRate);
		}
	}
}
//=========================================================
// このオブジェクトだけ、少しの間ゆっくり動かす
//=========================================================
void CGameObject::SetSlow(int nFrame, float fRate)
{
	m_nSlowTime = nFrame;
	m_fSlowRate = std::clamp(fRate, 0.0f, 1.0f);
	m_fSlowStep = 0.0f;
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
