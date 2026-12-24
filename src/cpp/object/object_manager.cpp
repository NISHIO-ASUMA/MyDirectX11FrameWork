//=========================================================
//
// オブジェクト管理処理 [ object_manager.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "object/object_manager.h"
#include "core/instancing_renderer.h"

//=========================================================
// コンストラクタ
//=========================================================
CObjectManager::CObjectManager()
{

}
//=========================================================
// デストラクタ
//=========================================================
CObjectManager::~CObjectManager()
{
	Uninit();
}
//=========================================================
// インスタンスの取得
//=========================================================
CObjectManager* CObjectManager::GetInstance(void)
{
	static CObjectManager Instance;
	return &Instance;
}
//=========================================================
// オブジェクトの生成
//=========================================================
CGameObject* CObjectManager::CreateObject(CGameObject::PRIORITY priority)
{
	// 範囲外の描画番号はNONEにする
	if (priority < CGameObject::PRIORITY_NONE || priority >= CGameObject::PRIORITY_MAX)
	{
		priority = CGameObject::PRIORITY_NONE;
	}

	// 生成 
	std::unique_ptr<CGameObject> pObject(new CGameObject(priority));
	CGameObject* pResult = pObject.get();

	// 描画番号のリストへ登録
	m_ObjectList[priority].push_back(std::move(pObject));

	return pResult;
}
//=========================================================
// 終了処理
//=========================================================
void CObjectManager::Uninit(void)
{
	// 全オブジェクトの終了処理をしてからリストを空にする
	for (auto& list : m_ObjectList)
	{
		for (auto& pObject : list)
		{
			if (pObject)
			{
				pObject->Uninit();
			}
		}
	}

	// その後でまとめて破棄 ( 別のリストのオブジェクトを触る終了処理があっても大丈夫なように )
	for (auto& list : m_ObjectList)
	{
		list.clear();
	}
}
//=========================================================
// 更新処理
//=========================================================
void CObjectManager::Update(void)
{
	Update(0, CGameObject::PRIORITY_MAX);
}
//=========================================================
// 決めた範囲の描画番号だけ更新する
//=========================================================
void CObjectManager::Update(int nStart, int nEnd)
{
	nStart = (std::max)(nStart, 0);
	nEnd = (std::min)(nEnd, static_cast<int>(CGameObject::PRIORITY_MAX));

	// 更新前処理
	for (int nPriority = nStart; nPriority < nEnd; nPriority++)
	{
		for (auto& pObject : m_ObjectList[nPriority])
		{
			if (pObject) pObject->PreUpdateComponent();
		}
	}

	// 更新処理
	for (int nPriority = nStart; nPriority < nEnd; nPriority++)
	{
		for (auto& pObject : m_ObjectList[nPriority])
		{
			if (pObject) pObject->UpdateComponent();
		}
	}

	// 更新後処理
	for (int nPriority = nStart; nPriority < nEnd; nPriority++)
	{
		for (auto& pObject : m_ObjectList[nPriority])
		{
			if (pObject) pObject->PostUpdateComponent();
		}
	}

	// 死亡フラグが立ったオブジェクトを削除
	RemoveDeathObject();
}
//=========================================================
// 時間を遅くしている間の、途中の見た目にする
//=========================================================
void CObjectManager::UpdateSlow(float fRate)
{
	// エフェクトと UI は普通の速さで動いているので、何もしない
	for (int nPriority = 0; nPriority < CGameObject::PRIORITY_EFFECT; nPriority++)
	{
		for (auto& pObject : m_ObjectList[nPriority])
		{
			if (pObject) pObject->UpdateSlowComponent(fRate);
		}
	}
}
//=========================================================
// 描画処理
//=========================================================
void CObjectManager::Draw(void)
{
	Draw(0, CGameObject::PRIORITY_MAX);
}
//=========================================================
// 決めた範囲の描画番号だけ描画する
//=========================================================
void CObjectManager::Draw(int nStart, int nEnd, int nViewNo)
{
	nStart = (std::max)(nStart, 0);
	nEnd = (std::min)(nEnd, static_cast<int>(CGameObject::PRIORITY_MAX));

	// 描画番号の小さい順に描画
	for (int nPriority = nStart; nPriority < nEnd; nPriority++)
	{
		for (auto& pObject : m_ObjectList[nPriority])
		{
			if (pObject && pObject->GetViewNo() == nViewNo) pObject->DrawComponent();
		}

		// このリストでためたインスタンシングのモデルを描く ( 描画番号の順番を守る )
		CInstancingRenderer::GetInstance()->Draw();
	}
}
//=========================================================
// 死亡フラグが立ったオブジェクトの削除
//=========================================================
void CObjectManager::RemoveDeathObject(void)
{
	for (auto& list : m_ObjectList)
	{
		for (auto itr = list.begin(); itr != list.end(); )
		{
			if (*itr == nullptr || (*itr)->IsDeath())
			{
				// 終了処理をしてからリストから外す
				if (*itr) (*itr)->Uninit();

				itr = list.erase(itr);
			}
			else
			{
				++itr;
			}
		}
	}
}
