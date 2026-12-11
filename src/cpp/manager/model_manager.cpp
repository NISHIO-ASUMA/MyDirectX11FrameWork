//=========================================================
//
// モデル管理処理 [ model_manager.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "manager/model_manager.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/texture.h"

//=========================================================
// コンストラクタ
//=========================================================
CModelManager::CModelManager() : m_aModelData{},
m_pDevice(nullptr)
{

}
//=========================================================
// デストラクタ
//=========================================================
CModelManager::~CModelManager()
{
	Uninit();
}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CModelManager::Init(ID3D11Device* pDevice)
{
	if (pDevice == nullptr) return E_FAIL;

	m_pDevice = pDevice;

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CModelManager::Uninit(void)
{
	// ComPtrなので配列を消せばバッファも解放される
	m_aModelData.clear();
	m_pDevice = nullptr;
}
//=========================================================
// モデルの登録
//=========================================================
int CModelManager::Register(const char* pFileName)
{
	if (pFileName == nullptr || pFileName[0] == '\0' || m_pDevice == nullptr) return -1;

	// フォルダを補ったパスにする
	const std::string filePath = MakeFilePath(pFileName);

	// 登録済みならその番号を返す
	for (int nCnt = 0; nCnt < static_cast<int>(m_aModelData.size()); nCnt++)
	{
		if (m_aModelData[nCnt].FilePath == filePath) return nCnt;
	}

	// Xファイルの読み込み
	CModelXLoad::MODEL_DATA load;
	if (FAILED(CModelXLoad::Load(filePath.c_str(), load)))
	{
		std::string msg = "モデルの読み込みに失敗しました : " + filePath;
		MessageBoxA(GetActiveWindow(), msg.c_str(), "CModelManager", MB_OK | MB_ICONERROR);
		return -1;
	}

	MODEL_DATA data;
	data.FilePath = filePath;

	// 頂点とインデックスバッファの生成
	if (FAILED(CreateBuffers(load, data))) return -1;

	data.Materials = std::move(load.Materials);
	data.Subsets = std::move(load.Subsets);
	data.VtxMin = load.VtxMin;
	data.VtxMax = load.VtxMax;
	data.Size = load.Size;

	// マテリアルのテクスチャを登録
	CTexture* pTexture = CManager::GetInstance()->GetTexture();
	data.TexIdx.assign(data.Materials.size(), -1);

	for (size_t nCnt = 0; nCnt < data.Materials.size(); nCnt++)
	{
		if (pTexture && !data.Materials[nCnt].TexName.empty())
		{
			data.TexIdx[nCnt] = pTexture->Register(data.Materials[nCnt].TexName.c_str());
		}
	}

	// モデルデータを保持する
	m_aModelData.push_back(std::move(data));

	return static_cast<int>(m_aModelData.size()) - 1;
}
//=========================================================
// モデルの取得
//=========================================================
const CModelManager::MODEL_DATA* CModelManager::GetData(int nIdx) const
{
	if (nIdx < 0 || nIdx >= static_cast<int>(m_aModelData.size())) return nullptr;

	return &m_aModelData[nIdx];
}
//=========================================================
// フォルダを補ったパスを作る
//=========================================================
std::string CModelManager::MakeFilePath(const char* pFileName) const
{
	const std::string fileName = pFileName;

	// data/ から始まっていればそのまま使う
	if (fileName.rfind("data/", 0) == 0 || fileName.rfind("data\\", 0) == 0)
	{
		return fileName;
	}

	// それ以外は data/MODEL/ を付ける
	return std::string(Config::MODEL_FOLDER) + fileName;
}
//=========================================================
// 頂点・インデックスバッファの生成
//=========================================================
HRESULT CModelManager::CreateBuffers(const CModelXLoad::MODEL_DATA& load, MODEL_DATA& data)
{
	// 頂点バッファ
	D3D11_BUFFER_DESC vtxDesc = {};
	vtxDesc.ByteWidth = static_cast<UINT>(sizeof(VERTEX_3D) * load.Vertices.size());
	vtxDesc.Usage = D3D11_USAGE_IMMUTABLE;
	vtxDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA vtxData = {};
	vtxData.pSysMem = load.Vertices.data();

	if (FAILED(m_pDevice->CreateBuffer(&vtxDesc, &vtxData, &data.pVtxBuffer))) return E_FAIL;

	// インデックスバッファ
	D3D11_BUFFER_DESC idxDesc = {};
	idxDesc.ByteWidth = static_cast<UINT>(sizeof(UINT) * load.Indices.size());
	idxDesc.Usage = D3D11_USAGE_IMMUTABLE;
	idxDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

	D3D11_SUBRESOURCE_DATA idxData = {};
	idxData.pSysMem = load.Indices.data();

	if (FAILED(m_pDevice->CreateBuffer(&idxDesc, &idxData, &data.pIdxBuffer))) return E_FAIL;

	return S_OK;
}