//=========================================================
//
// 読み込みリスト処理 [ load_list.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "scene/load_list.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <chrono>
#include "core/manager.h"
#include "core/texture.h"
#include "manager/model_manager.h"
#include "manager/motion_manager.h"

//=========================================================
// コンストラクタ
//=========================================================
CLoadList::CLoadList() : m_tasks(),
m_lastName(),
m_nNumEnd(0)
{

}
//=========================================================
// デストラクタ
//=========================================================
CLoadList::~CLoadList()
{

}
//=========================================================
// テクスチャを足す
//=========================================================
void CLoadList::AddTexture(const char* pFileName)
{
	if (pFileName == nullptr) return;

	// 読むのは後なので、名前をコピーして覚えておく
	const std::string fileName = pFileName;
	AddTask(fileName, [fileName]()
	{
		CManager::GetInstance()->GetTexture()->Register(fileName.c_str());
	});
}
//=========================================================
// モデルを足す
//=========================================================
void CLoadList::AddModel(const char* pFileName)
{
	if (pFileName == nullptr) return;

	const std::string fileName = pFileName;
	AddTask(fileName, [fileName]()
	{
		CManager::GetInstance()->GetModelManager()->Register(fileName.c_str());
	});
}
//=========================================================
// モーションを足す
//=========================================================
void CLoadList::AddMotion(const char* pFileName)
{
	if (pFileName == nullptr) return;

	// パーツのモデルを先に1つずつ足す ( まとめて読むと長く止まるので分ける )
	for (const std::string& modelPath : CManager::GetInstance()->GetMotionManager()->GetModelPath(pFileName))
	{
		AddModel(modelPath.c_str());
	}

	// 最後にモーション ( モデルはもう読んであるので軽い )
	const std::string fileName = pFileName;
	AddTask(fileName, [fileName]()
	{
		CManager::GetInstance()->GetMotionManager()->Register(fileName.c_str());
	});
}
//=========================================================
// 好きな処理を足す
//=========================================================
void CLoadList::AddTask(const std::string& name, std::function<void()> func)
{
	if (!func) return;

	// 同じ名前がもうあれば足さない ( 同じ物を2回数えないように )
	for (const TASK& task : m_tasks)
	{
		if (task.name == name) return;
	}

	m_tasks.push_back({ name, std::move(func) });
}
//=========================================================
// 続きを読み込む
//=========================================================
void CLoadList::Update(float fLimitTime)
{
	const auto start = std::chrono::steady_clock::now();

	while (!IsEnd())
	{
		// 1つ読む
		m_tasks[m_nNumEnd].func();
		m_lastName = m_tasks[m_nNumEnd].name;
		m_nNumEnd++;

		// 決めた時間を使ったら、続きは次のフレームにする
		const std::chrono::duration<float, std::milli> time = std::chrono::steady_clock::now() - start;
		if (time.count() >= fLimitTime) break;
	}
}
//=========================================================
// リストを空にする
//=========================================================
void CLoadList::Clear(void)
{
	m_tasks.clear();
	m_lastName.clear();
	m_nNumEnd = 0;
}
//=========================================================
// 進み具合
//=========================================================
float CLoadList::GetRate(void) const
{
	// 読む物が無ければ、もう終わっている
	if (m_tasks.empty()) return 1.0f;

	return static_cast<float>(m_nNumEnd) / GetNumAll();
}
