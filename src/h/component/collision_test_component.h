//=========================================================
//
// 当たり判定の確認用コンポーネント [ collision_test_component.h ]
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
#include "component/component.h"

//*********************************************************
// 当たり判定の確認用コンポーネントクラスを定義
// 通知の回数と剛体の状態をデバッグ表示に出す
//*********************************************************
class CCollisionTestComponent : public CComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="pName">デバッグ表示の名前</param>
	/// <param name="isControl">キー操作を受け付けるか</param>
	CCollisionTestComponent(const char* pName, bool isControl = false);
	~CCollisionTestComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	void OnCollisionEnter(CGameObject* pOther) override;
	void OnCollisionStay(CGameObject* pOther) override;
	void OnCollisionExit(CGameObject* pOther) override;
	void OnTriggerEnter(CGameObject* pOther) override;
	void OnTriggerStay(CGameObject* pOther) override;
	void OnTriggerExit(CGameObject* pOther) override;

private:

	std::string m_name;			// 表示名
	bool m_isControl;			// キー操作を受け付けるか
	int m_nTouch;				// 今触れている数
	int m_nEnter;				// Enter の回数
	int m_nExit;				// Exit の回数
	int m_nTriggerEnter;		// TriggerEnter の回数
	int m_nTriggerExit;			// TriggerExit の回数
	int m_nStay;				// Stay が来た回数
	int m_nTriggerStay;			// TriggerStay が来た回数
};
