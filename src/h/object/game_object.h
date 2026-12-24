//=========================================================
//
// ゲームのオブジェクトに関する処理 [ game_object.h ]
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
#include <memory>
#include <vector>
#include <unordered_map>
#include <typeindex>
#include <type_traits>
#include <utility>
#include <algorithm>
#include "component/component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CObjectManager;	// オブジェクト管理クラス

//*********************************************************
// ゲームのオブジェクトクラスを定義
//*********************************************************
class CGameObject
{
	// 管理クラスからのみ生成できるようにする
	friend class CObjectManager;

public:

	//*************************
	// 描画番号
	//*************************
	enum PRIORITY
	{
		PRIORITY_NONE = 0,		// 無し
		PRIORITY_MESH,			// メッシュ
		PRIORITY_POLYGON3D,		// 3Dポリゴン
		PRIORITY_MODEL,			// モデル
		PRIORITY_SHADOW,		// 影
		PRIORITY_CHARACTER,		// キャラクター
		PRIORITY_BILLBOARD,		// ビルボード
		PRIORITY_EFFECT,		// エフェクト
		PRIORITY_UI,			// 2DUI
		PRIORITY_PAUSE,			// ポーズ
		PRIORITY_MAX
	};

	virtual ~CGameObject();

	// コピー禁止
	CGameObject(const CGameObject&) = delete;
	CGameObject& operator=(const CGameObject&) = delete;

	virtual void Uninit(void);
	void PreUpdateComponent(void);
	void UpdateComponent(void);
	void PostUpdateComponent(void);
	void DrawComponent(void);
	void UpdateSlowComponent(float fRate);	// 時間を遅くしている間の、途中の見た目にする ( 次の更新までの割合 )

	// 当たり判定の通知を全コンポーネントへ流す
	void NotifyCollisionEnter(CGameObject* pOther);
	void NotifyCollisionStay(CGameObject* pOther);
	void NotifyCollisionExit(CGameObject* pOther);
	void NotifyTriggerEnter(CGameObject* pOther);
	void NotifyTriggerStay(CGameObject* pOther);
	void NotifyTriggerExit(CGameObject* pOther);

	void SetDeath(void) { m_isDeath = true; }					// 死亡フラグを立てる
	bool IsDeath(void) const { return m_isDeath; }				// 死亡しているか
	void SetActive(bool isActive) { m_isActive = isActive; }	// 更新するかの設定
	bool IsActive(void) const { return m_isActive; }			// 更新するか
	void SetHitStop(int nFrame) { m_nHitStop = (std::max)(m_nHitStop, nFrame); }	// 少しの間止める ( 次のフレームから。描画はする )
	bool IsHitStop(void) const { return m_isHitStop; }			// ヒットストップ中か

	/// <summary>
	/// このオブジェクトだけ、少しの間ゆっくり動かす ( 世界全体が遅い間は数えない )
	/// </summary>
	/// <param name="nFrame">遅くする時間 ( フレーム数 )</param>
	/// <param name="fRate">時間の速さ ( 1 で普通 )</param>
	void SetSlow(int nFrame, float fRate);

	PRIORITY GetPriority(void) const { return m_priority; }		// 描画番号の取得
	void SetViewNo(int nViewNo) { m_nViewNo = nViewNo; }		// どの画面に描くか ( 0 は普通の画面 / 1 以上は CModelViewComponent の番号 )
	int GetViewNo(void) const { return m_nViewNo; }				// どの画面に描くかの取得

	/// <summary>
	/// コンポーネントの追加
	/// 同じ型が既にある場合は追加せず、既存のものを返す
	/// 初期化に失敗した場合は nullptr を返す
	/// </summary>
	/// <typeparam name="T">CComponentを継承した型</typeparam>
	/// <param name="args">Tのコンストラクタに渡す引数</param>
	/// <returns>追加したコンポーネントのポインタ</returns>
	template <typename T, typename... Args>
	T* AddComponent(Args&&... args)
	{
		// CComponent を継承していない型はコンパイルエラーにする
		static_assert(std::is_base_of_v<CComponent, T>, "T は CComponent を継承している必要があります");

		// 型ごとのキー
		const std::type_index typeKey(typeid(T));

		// 既に同じ型があればそれを返す
		auto itr = m_mapComponents.find(typeKey);
		if (itr != m_mapComponents.end())
		{
			return static_cast<T*>(itr->second);
		}

		// コンポーネントの生成
		std::unique_ptr<T> pComponent = std::make_unique<T>(std::forward<Args>(args)...);
		T* pResult = pComponent.get();

		// 持ち主を設定
		pResult->SetOwner(this);

		// 初期化
		if (FAILED(pResult->Init()))
		{
			pResult->Uninit();
			return nullptr;
		}

		// 登録
		m_mapComponents.emplace(typeKey, pResult);

		auto insertPos = std::upper_bound(m_vecComponents.begin(), m_vecComponents.end(), pResult->GetPriority(),
			[](CComponent::PRIORITY priority, const std::unique_ptr<CComponent>& pComp) { return priority < pComp->GetPriority(); });

		m_vecComponents.insert(insertPos, std::move(pComponent));

		return pResult;
	}

	/// <summary>
	/// コンポーネントの取得
	/// </summary>
	/// <typeparam name="T">取得したい型</typeparam>
	/// <returns>見つかったらポインタ、無ければ nullptr</returns>
	template <typename T>
	T* GetComponent(void) const
	{
		auto itr = m_mapComponents.find(std::type_index(typeid(T)));
		if (itr == m_mapComponents.end()) return nullptr;

		return static_cast<T*>(itr->second);
	}

	/// <summary>
	/// コンポーネントの取得
	/// </summary>
	/// <typeparam name="T">取得したい型</typeparam>
	/// <param name="pOut">見つかったコンポーネント</param>
	/// <returns>見つかれば true</returns>
	template <typename T>
	bool TryGetComponent(T*& pOut) const
	{
		pOut = GetComponent<T>();
		return pOut != nullptr;
	}

	/// <summary>
	/// コンポーネントを持っているか
	/// </summary>
	/// <typeparam name="T">調べたい型</typeparam>
	/// <returns>持っていれば true</returns>
	template <typename T>
	bool HasComponent(void) const
	{
		return m_mapComponents.find(std::type_index(typeid(T))) != m_mapComponents.end();
	}

	/// <summary>
	/// コンポーネントの削除
	/// </summary>
	/// <typeparam name="T">削除したい型</typeparam>
	template <typename T>
	void RemoveComponent(void)
	{
		// 表から探す
		auto itr = m_mapComponents.find(std::type_index(typeid(T)));
		if (itr == m_mapComponents.end()) return;

		CComponent* pTarget = itr->second;
		m_mapComponents.erase(itr);

		// 本体を探して終了処理してから削除
		auto vecItr = std::find_if(m_vecComponents.begin(), m_vecComponents.end(),
			[pTarget](const std::unique_ptr<CComponent>& pComp) { return pComp.get() == pTarget; });

		if (vecItr != m_vecComponents.end())
		{
			(*vecItr)->Uninit();
			m_vecComponents.erase(vecItr);
		}
	}

protected:

	// 外部で直接生成させない
	explicit CGameObject(PRIORITY priority = PRIORITY_NONE);

private:

	std::vector<std::unique_ptr<CComponent>> m_vecComponents;			// コンポーネント本体
	std::unordered_map<std::type_index, CComponent*> m_mapComponents;	// mapの配列
	PRIORITY m_priority;	// 描画番号
	bool m_isDeath;			// 死亡フラグ
	bool m_isActive;		// 更新するか
	int m_nHitStop;			// 止める残りのフレーム数
	bool m_isHitStop;		// このフレームは止まっているか
	int m_nSlowTime;		// ゆっくり動かす残りの時間
	float m_fSlowRate;		// ゆっくり動かす時の時間の速さ
	float m_fSlowStep;		// たまった時間 ( 1 になったら1回動かす )
	bool m_isSlowSkip;		// ゆっくりにしていて、このフレームは動かさないか
	int m_nViewNo;			// どの画面に描くか
};
