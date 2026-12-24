//=========================================================
//
// オブジェクト管理処理 [ object_manager.h ]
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
#include <array>
#include <list>
#include <memory>
#include "object/game_object.h"

//*********************************************************
// オブジェクト管理クラスを定義
//*********************************************************
class CObjectManager final
{
public:

	/// <summary>
	/// オブジェクトの生成
	/// </summary>
	/// <param name="priority">描画番号</param>
	/// <returns>生成したオブジェクトのポインタ</returns>
	CGameObject* CreateObject(CGameObject::PRIORITY priority = CGameObject::PRIORITY_NONE);

	void Uninit(void);
	void Update(void);

	/// <summary>
	/// 決めた範囲の描画番号だけ更新する ( ポーズ中に、ポーズ画面だけ動かす時に使う )
	/// </summary>
	/// <param name="nStart">最初の描画番号 ( これを含む )</param>
	/// <param name="nEnd">最後の描画番号 ( これを含まない )</param>
	void Update(int nStart, int nEnd);

	/// <summary>
	/// 時間を遅くしている間に、エフェクトより前のオブジェクトを途中の見た目にする
	/// </summary>
	/// <param name="fRate">次の更新までの割合 ( 0 で今、1 で次 )</param>
	void UpdateSlow(float fRate);

	void Draw(void);

	/// <summary>
	/// 決めた範囲の描画番号だけ描画する
	/// </summary>
	/// <param name="nStart">最初の描画番号 ( これを含む )</param>
	/// <param name="nEnd">最後の描画番号 ( これを含まない )</param>
	/// <param name="nViewNo">この画面に描くオブジェクトだけ ( 0 は普通の画面 )</param>
	void Draw(int nStart, int nEnd, int nViewNo = 0);

	static CObjectManager* GetInstance(void);

private:

	CObjectManager();
	~CObjectManager();

	// コピー禁止
	CObjectManager(const CObjectManager&) = delete;
	CObjectManager& operator=(const CObjectManager&) = delete;

	void RemoveDeathObject(void);

private:

	using ObjectList = std::list<std::unique_ptr<CGameObject>>;

	std::array<ObjectList, CGameObject::PRIORITY_MAX> m_ObjectList;	// 描画番号ごとのオブジェクトリスト
};
