//=========================================================
//
// コンポーネントの基底クラス [ component.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// 前方宣言
//*********************************************************
class CGameObject;	// ゲームオブジェクト

//*********************************************************
// コンポーネントクラスを定義
//*********************************************************
class CComponent
{
public:

	//*************************
	// 優先順位 
	//*************************
	enum PRIORITY
	{
		PRIORITY_NONE = 0,		// 無し
		PRIORITY_PRETRANSFORM,	// 空間情報の更新の前の処理
		PRIORITY_TRANSFORM,		// 空間情報
		PRIORITY_POSTTRANSFORM,	// 空間情報の更新の後の処理
		PRIORITY_PRECOLLISION,	// 当たり判定の前の処理
		PRIORITY_COLLISION,		// 当たり判定処理
		PRIORITY_POSTCOLLISION,	// 当たり判定の後の処理
		PRIORITY_MAX
	};

	CComponent();
	virtual ~CComponent();

	// コピー禁止
	CComponent(const CComponent&) = delete;
	CComponent& operator=(const CComponent&) = delete;

	virtual HRESULT Init(void) = 0;
	virtual void Uninit(void) = 0;
	virtual void PreUpdate(void) {};
	virtual void Update(void) = 0;
	virtual void PostUpdate(void) {};
	virtual void Draw(void) {};

	/// <summary>
	/// 時間を遅くしていて動かさないフレームに、次の更新までの途中の見た目にする ( 見た目だけ。中の時間は進めない )
	/// </summary>
	/// <param name="fRate">次の更新までの割合 ( 0 で今、1 で次 )</param>
	virtual void UpdateSlow(float /*fRate*/) {}

	// 当たり判定の通知 ( 必要なコンポーネントだけ上書きする )
	virtual void OnCollisionEnter(CGameObject* /*pOther*/) {}	// 触れ始めた
	virtual void OnCollisionStay(CGameObject* /*pOther*/) {}	// 触れ続けている
	virtual void OnCollisionExit(CGameObject* /*pOther*/) {}	// 離れた
	virtual void OnTriggerEnter(CGameObject* /*pOther*/) {}		// トリガーに入った
	virtual void OnTriggerStay(CGameObject* /*pOther*/) {}		// トリガーの中にいる
	virtual void OnTriggerExit(CGameObject* /*pOther*/) {}		// トリガーから出た

	/// <summary>
	/// 持ち主の取得
	/// </summary>
	CGameObject* GetOwner(void) const { return m_pOwner; }

	/// <summary>
	/// 持ち主の設定
	/// </summary>
	void SetOwner(CGameObject* pOwner) { m_pOwner = pOwner; }

	/// <summary>
	/// 優先順位の設定
	/// </summary>
	void SetPriority(const PRIORITY priority) { m_priority = priority; }

	/// <summary>
	/// 優先順位の取得
	/// </summary>
	PRIORITY GetPriority(void) const { return m_priority; }

private:

	CGameObject* m_pOwner;	// 持ち主へのポインタ
	PRIORITY m_priority;	// 優先順位
};
