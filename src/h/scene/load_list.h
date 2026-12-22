//=========================================================
//
// 読み込みリスト処理 [ load_list.h ]
// Author : Asuma Nishio
//
// NOTE : シーンで使う物を先に全部書いておいて、1つずつ読み込む
//        1フレームで全部読まないので、ロード画面が動き続ける
//        「読み終わった数 ÷ 全部の数」が本当の進み具合になる
//
//        読んだ物は各管理クラスが覚えているので、
//        シーンの Init で同じ物を使う時はもう読み込まれない
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <functional>
#include <string>
#include <vector>

//*********************************************************
// 読み込みリストクラスを定義
//*********************************************************
class CLoadList final
{
public:

	CLoadList();
	~CLoadList();

	void AddTexture(const char* pFileName);		// テクスチャを足す
	void AddModel(const char* pFileName);		// モデルを足す
	void AddMotion(const char* pFileName);		// モーションを足す ( パーツのモデルも1つずつ足す )

	/// <summary>
	/// 好きな処理を足す ( 上の3つに無い物を読む時に使う )
	/// </summary>
	/// <param name="name">名前 ( 確認用の表示に使う )</param>
	/// <param name="func">読み込む処理</param>
	void AddTask(const std::string& name, std::function<void()> func);

	/// <summary>
	/// 続きを読み込む ( 必ず1つは読んで、時間が残っていれば次も読む )
	/// </summary>
	/// <param name="fLimitTime">使っていい時間 ( ミリ秒 )</param>
	void Update(float fLimitTime);

	void Clear(void);	// リストを空にする

	bool IsEnd(void) const { return m_nNumEnd >= GetNumAll(); }				// 全部読んだか
	int GetNumEnd(void) const { return m_nNumEnd; }							// 読み終わった数
	int GetNumAll(void) const { return static_cast<int>(m_tasks.size()); }	// 全部の数
	const std::string& GetLastName(void) const { return m_lastName; }		// 最後に読んだ物の名前
	float GetRate(void) const;												// 進み具合 ( 0～1 )

private:

	//**********************
	// 読み込む物1つ
	//**********************
	struct TASK
	{
		std::string name;			// 名前
		std::function<void()> func;	// 読み込む処理
	};

	std::vector<TASK> m_tasks;	// 読み込む物の一覧
	std::string m_lastName;		// 最後に読んだ物の名前
	int m_nNumEnd;				// 読み終わった数 ( 次に読む番号と同じ )
};
