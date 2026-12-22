//=========================================================
//
// モーション管理処理 [ motion_manager.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "manager/motion_manager.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "manager/model_manager.h"

//=========================================================
// コンストラクタ
//=========================================================
CMotionManager::CMotionManager() : m_aMotionFile{}
{

}
//=========================================================
// デストラクタ
//=========================================================
CMotionManager::~CMotionManager()
{
	Uninit();
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CMotionManager::Init(void)
{
	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CMotionManager::Uninit(void)
{
	m_aMotionFile.clear();
}
//=========================================================
// モーションファイルの登録
//=========================================================
int CMotionManager::Register(const char* pFileName)
{
	if (pFileName == nullptr || pFileName[0] == '\0') return -1;

	// フォルダを補ったパスにする
	const std::string filePath = MakeFilePath(pFileName);

	// 登録済みならその番号を返す
	for (int nCnt = 0; nCnt < static_cast<int>(m_aMotionFile.size()); nCnt++)
	{
		if (m_aMotionFile[nCnt].Data.FilePath == filePath) return nCnt;
	}

	// ファイルの読み込み
	MOTION_FILE motionFile;
	if (FAILED(CMotionLoad::Load(filePath.c_str(), motionFile.Data)))
	{
		std::string msg = "モーションの読み込みに失敗しました : " + filePath;
		MessageBoxA(GetActiveWindow(), msg.c_str(), "CMotionManager", MB_OK | MB_ICONERROR);
		return -1;
	}

	// パーツのモデルを登録
	CModelManager* pModelManager = CManager::GetInstance()->GetModelManager();
	motionFile.ModelIdx.assign(motionFile.Data.Parts.size(), -1);

	for (size_t nCnt = 0; nCnt < motionFile.Data.Parts.size(); nCnt++)
	{
		const std::string& modelPath = motionFile.Data.Parts[nCnt].ModelPath;
		if (pModelManager && !modelPath.empty())
		{
			motionFile.ModelIdx[nCnt] = pModelManager->Register(modelPath.c_str());
		}
	}

	m_aMotionFile.push_back(std::move(motionFile));

	return static_cast<int>(m_aMotionFile.size()) - 1;
}
//=========================================================
// パーツのモデルのパスを調べる
//=========================================================
std::vector<std::string> CMotionManager::GetModelPath(const char* pFileName) const
{
	std::vector<std::string> aPath;
	if (pFileName == nullptr || pFileName[0] == '\0') return aPath;

	// ファイルの文字だけ読む ( モデルは読まないので軽い )
	CMotionLoad::MOTION_DATA data;
	if (FAILED(CMotionLoad::Load(MakeFilePath(pFileName).c_str(), data))) return aPath;

	for (const auto& part : data.Parts)
	{
		if (!part.ModelPath.empty()) aPath.push_back(part.ModelPath);
	}

	return aPath;
}
//=========================================================
// モーションファイルの取得
//=========================================================
const CMotionManager::MOTION_FILE* CMotionManager::GetData(int nIdx) const
{
	if (nIdx < 0 || nIdx >= static_cast<int>(m_aMotionFile.size())) return nullptr;

	return &m_aMotionFile[nIdx];
}
//=========================================================
// フォルダを補ったパスを作る
//=========================================================
std::string CMotionManager::MakeFilePath(const char* pFileName) const
{
	const std::string fileName = pFileName;

	// data/ から始まっていればそのまま使う
	if (fileName.rfind("data/", 0) == 0 || fileName.rfind("data\\", 0) == 0)
	{
		return fileName;
	}

	// それ以外は data/MOTION/ を付ける
	return std::string(Config::MOTION_FOLDER) + fileName;
}
