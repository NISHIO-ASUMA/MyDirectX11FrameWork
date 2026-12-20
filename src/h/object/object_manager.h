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
	void Draw(void);

	/// <summary>
	/// 決めた範囲の描画番号だけ描画する
	/// </summary>
	/// <param name="nStart">最初の描画番号 ( これを含む )</param>
	/// <param name="nEnd">最後の描画番号 ( これを含まない )</param>
	void Draw(int nStart, int nEnd);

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
