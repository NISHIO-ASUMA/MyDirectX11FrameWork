//=========================================================
//
// モーションコンポーネント処理 [ motion_component.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "component/motion_component.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "core/manager.h"
#include "manager/motion_manager.h"
#include "object/object_manager.h"
#include "object/game_object.h"
#include "component/transform_component.h"
#include "component/model_x_component.h"

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	constexpr float PI = 3.14159265f;

	// 角度をπに収める
	float NormalAngle(float fAngle)
	{
		while (fAngle > PI) fAngle -= PI * 2.0f;
		while (fAngle < -PI) fAngle += PI * 2.0f;
		return fAngle;
	}

	// 角度の補間
	D3DXVECTOR3 LerpAngle(const D3DXVECTOR3& from, const D3DXVECTOR3& to, float fRate)
	{
		return D3DXVECTOR3(
			NormalAngle(from.x + NormalAngle(to.x - from.x) * fRate),
			NormalAngle(from.y + NormalAngle(to.y - from.y) * fRate),
			NormalAngle(from.z + NormalAngle(to.z - from.z) * fRate));
	}

	// 位置の補間
	D3DXVECTOR3 LerpPos(const D3DXVECTOR3& from, const D3DXVECTOR3& to, float fRate)
	{
		return from + (to - from) * fRate;
	}

	// 登録したモーションファイルの取得
	const CMotionManager::MOTION_FILE* GetMotionFile(int nIdx)
	{
		CMotionManager* pManager = CManager::GetInstance()->GetMotionManager();
		return pManager ? pManager->GetData(nIdx) : nullptr;
	}
}

//=========================================================
// コンストラクタ
//=========================================================
CMotionComponent::CMotionComponent(const char* pMotionFile) : CComponent(),
m_fileName(pMotionFile ? pMotionFile : ""),
m_nMotionIdx(-1),
m_parts{},
m_pose{},
m_blendFrom{},
m_calcPose{},
m_nType(0),
m_nKey(0),
m_nCounter(0),
m_nFrame(0),
m_nBlendFrame(0),
m_nBlendCounter(0),
m_isLoop(true),
m_isFinish(false),
m_isPause(false)
{
	SetPriority(PRIORITY_PRETRANSFORM);
}
//=========================================================
// デストラクタ
//=========================================================
CMotionComponent::~CMotionComponent()
{

}
//=========================================================
// 初期化処理
//=========================================================
HRESULT CMotionComponent::Init(void)
{
	// パーツの親になるので空間情報が必要
	if (GetOwner()->GetComponent<CTransformComponent>() == nullptr) return E_FAIL;

	// モーションファイルの登録
	m_nMotionIdx = CManager::GetInstance()->GetMotionManager()->Register(m_fileName.c_str());
	if (GetMotionFile(m_nMotionIdx) == nullptr) return E_FAIL;

	// パーツの生成
	if (FAILED(CreateParts())) return E_FAIL;

	// 最初のモーション
	SetMotion(0, 0, true);

	return S_OK;
}
//=========================================================
// 終了処理
//=========================================================
void CMotionComponent::Uninit(void)
{
	// 持ち主と一緒にパーツも消す
	for (auto& part : m_parts)
	{
		if (part.pObject) part.pObject->SetDeath();
	}

	m_parts.clear();
	m_pose.clear();
	m_blendFrom.clear();
	m_calcPose.clear();
}
//=========================================================
// 更新処理
//=========================================================
void CMotionComponent::Update(void)
{
	if (m_parts.empty()) return;

	// 今のキーから姿勢を計算
	std::vector<POSE>& pose = m_calcPose;
	CalcPose(pose);

	// ブレンド中は開始時の姿勢から少しずつ近づける
	if (m_nBlendFrame > 0 && m_blendFrom.size() == pose.size())
	{
		const float fRate = static_cast<float>(m_nBlendCounter) / m_nBlendFrame;

		for (int nCnt = 0; nCnt < pose.size(); nCnt++)
		{
			pose[nCnt].pos = LerpPos(m_blendFrom[nCnt].pos, pose[nCnt].pos, fRate);
			pose[nCnt].rot = LerpAngle(m_blendFrom[nCnt].rot, pose[nCnt].rot, fRate);
		}

		if (!m_isPause)
		{
			m_nBlendCounter++;
			if (m_nBlendCounter >= m_nBlendFrame)
			{
				m_nBlendFrame = 0;
				m_nBlendCounter = 0;
			}
		}
	}

	// パーツへ反映して保存
	ApplyPose(pose);

	// 入れ替えるだけにして、配列は作り直さない ( 古い姿勢は次の計算用になる )
	m_pose.swap(m_calcPose);

	// フレームを進める
	if (!m_isPause) AdvanceFrame();
}
//=========================================================
// モーションの切り替え
//=========================================================
void CMotionComponent::SetMotion(int nType, int nBlendFrame, bool isRestart)
{
	const CMotionManager::MOTION_FILE* pFile = GetMotionFile(m_nMotionIdx);
	if (pFile == nullptr) return;

	// 範囲外は無視
	if (nType < 0 || nType >= static_cast<int>(pFile->Data.Motions.size())) return;

	// 同じモーションを再生中ならそのまま続ける
	if (!isRestart && nType == m_nType && (m_isLoop || !m_isFinish)) return;

	// ブレンドするなら今の姿勢を覚えておく
	if (nBlendFrame > 0 && m_pose.size() == m_parts.size())
	{
		m_blendFrom = m_pose;
		m_nBlendFrame = nBlendFrame;
	}
	else
	{
		m_blendFrom.clear();
		m_nBlendFrame = 0;
	}

	m_nType = nType;
	m_nKey = 0;
	m_nCounter = 0;
	m_nFrame = 0;
	m_nBlendCounter = 0;
	m_isFinish = false;
	m_isLoop = pFile->Data.Motions[nType].isLoop;
}
//=========================================================
// 経過フレームが範囲内か
//=========================================================
bool CMotionComponent::CheckFrame(int nStart, int nEnd) const
{
	return m_nFrame >= nStart && m_nFrame <= nEnd;
}
//=========================================================
// モーションの数
//=========================================================
int CMotionComponent::GetMotionCount(void) const
{
	const CMotionManager::MOTION_FILE* pFile = GetMotionFile(m_nMotionIdx);
	return pFile ? static_cast<int>(pFile->Data.Motions.size()) : 0;
}
//=========================================================
// 今のモーションの全体のフレーム数
//=========================================================
int CMotionComponent::GetTotalFrame(void) const
{
	const CMotionManager::MOTION_FILE* pFile = GetMotionFile(m_nMotionIdx);
	if (pFile == nullptr || m_nType >= static_cast<int>(pFile->Data.Motions.size())) return 0;

	int nTotal = 0;
	for (const auto& keyInfo : pFile->Data.Motions[m_nType].aKeyInfo)
	{
		nTotal += keyInfo.nFrame;
	}
	return nTotal;
}
//=========================================================
// パーツのオブジェクト
//=========================================================
CGameObject* CMotionComponent::GetPart(int nIdx) const
{
	if (nIdx < 0 || nIdx >= static_cast<int>(m_parts.size())) return nullptr;

	return m_parts[nIdx].pObject;
}
//=========================================================
// 種類からパーツを探す
//=========================================================
CGameObject* CMotionComponent::GetPartByType(CMotionLoad::PARTTYPE type) const
{
	const CMotionManager::MOTION_FILE* pFile = GetMotionFile(m_nMotionIdx);
	if (pFile == nullptr) return nullptr;

	for (size_t nCnt = 0; nCnt < m_parts.size() && nCnt < pFile->Data.Parts.size(); nCnt++)
	{
		if (pFile->Data.Parts[nCnt].type == type) return m_parts[nCnt].pObject;
	}
	return nullptr;
}
//=========================================================
// パーツの生成
//=========================================================
HRESULT CMotionComponent::CreateParts(void)
{
	const CMotionManager::MOTION_FILE* pFile = GetMotionFile(m_nMotionIdx);
	if (pFile == nullptr) return E_FAIL;

	const auto& partsData = pFile->Data.Parts;
	CTransformComponent* pOwnerTransform = GetOwner()->GetComponent<CTransformComponent>();

	// 持ち主と同じ描画番号にして、持ち主の後に更新されるようにする
	const CGameObject::PRIORITY priority = GetOwner()->GetPriority();

	m_parts.resize(partsData.size(), PART{ nullptr, nullptr });

	// パーツのオブジェクトを作る
	for (size_t nCnt = 0; nCnt < partsData.size(); nCnt++)
	{
		const CMotionLoad::PART& data = partsData[nCnt];

		CGameObject* pPart = CObjectManager::GetInstance()->CreateObject(priority);
		if (pPart == nullptr) return E_FAIL;

		// 最初は親から見た初期位置・向き
		CTransformComponent* pTransform = pPart->AddComponent<CTransformComponent>(data.offsetPos, data.offsetRot);
		if (pTransform == nullptr)
		{
			pPart->SetDeath();
			return E_FAIL;
		}

		// モデルのコンポーネントの設定
		if (!data.ModelPath.empty())
		{
			pPart->AddComponent<CModelXComponent>(data.ModelPath.c_str());
		}

		m_parts[nCnt] = PART{ pPart, pTransform };
	}

	// 親子をつなぐ
	for (size_t nCnt = 0; nCnt < partsData.size(); nCnt++)
	{
		const int nParent = partsData[nCnt].nParent;
		CTransformComponent* pParent = (nParent >= 0) ? m_parts[nParent].pTransform : pOwnerTransform;

		m_parts[nCnt].pTransform->SetParent(pParent);
	}

	return S_OK;
}
//=========================================================
// 今のキーから姿勢を計算
//=========================================================
void CMotionComponent::CalcPose(std::vector<POSE>& outPose) const
{
	outPose.assign(m_parts.size(), POSE{ VECTOR3_NULL, VECTOR3_NULL });

	const CMotionManager::MOTION_FILE* pFile = GetMotionFile(m_nMotionIdx);
	if (pFile == nullptr || m_nType >= static_cast<int>(pFile->Data.Motions.size())) return;

	const CMotionLoad::MOTION_INFO& motion = pFile->Data.Motions[m_nType];
	const int nNumKey = static_cast<int>(motion.aKeyInfo.size());

	// キーが無いモーションは初期姿勢のまま
	if (nNumKey <= 0) return;

	// 次のキーの計算
	int nNextKey = m_nKey + 1;
	if (nNextKey >= nNumKey) nNextKey = m_isLoop ? 0 : nNumKey - 1;

	const CMotionLoad::KEY_INFO& now = motion.aKeyInfo[m_nKey];
	const CMotionLoad::KEY_INFO& next = motion.aKeyInfo[nNextKey];
	const float fRate = static_cast<float>(m_nCounter) / now.nFrame;

	for (size_t nCnt = 0; nCnt < outPose.size() && nCnt < now.aKey.size() && nCnt < next.aKey.size(); nCnt++)
	{
		outPose[nCnt].pos = LerpPos(now.aKey[nCnt].pos, next.aKey[nCnt].pos, fRate);
		outPose[nCnt].rot = LerpAngle(now.aKey[nCnt].rot, next.aKey[nCnt].rot, fRate);
	}
}
//=========================================================
// パーツへ反映
//=========================================================
void CMotionComponent::ApplyPose(const std::vector<POSE>& pose)
{
	const CMotionManager::MOTION_FILE* pFile = GetMotionFile(m_nMotionIdx);
	if (pFile == nullptr) return;

	for (size_t nCnt = 0; nCnt < m_parts.size() && nCnt < pose.size() && nCnt < pFile->Data.Parts.size(); nCnt++)
	{
		CTransformComponent* pTransform = m_parts[nCnt].pTransform;
		if (pTransform == nullptr) continue;

		// 初期位置・向きにモーションの値を足す
		const CMotionLoad::PART& data = pFile->Data.Parts[nCnt];
		pTransform->SetPosition(data.offsetPos + pose[nCnt].pos, false);
		pTransform->QuaternionYawPitchRoll(data.offsetRot + pose[nCnt].rot);
	}
}
//=========================================================
// 決めたフレーム数だけ先へ進める
//=========================================================
void CMotionComponent::SkipFrame(int nFrame)
{
	for (int nCnt = 0; nCnt < nFrame; nCnt++)
	{
		AdvanceFrame();
	}
}
//=========================================================
// フレームを進める
//=========================================================
void CMotionComponent::AdvanceFrame(void)
{
	const CMotionManager::MOTION_FILE* pFile = GetMotionFile(m_nMotionIdx);
	if (pFile == nullptr || m_nType >= static_cast<int>(pFile->Data.Motions.size())) return;

	const CMotionLoad::MOTION_INFO& motion = pFile->Data.Motions[m_nType];
	const int nNumKey = static_cast<int>(motion.aKeyInfo.size());
	if (nNumKey <= 0) return;

	// ループしないモーションは最後のキーで止める
	if (!m_isLoop && m_isFinish) return;

	m_nCounter++;
	m_nFrame++;

	if (m_nCounter < motion.aKeyInfo[m_nKey].nFrame) return;

	// 次のキーへ
	m_nCounter = 0;
	m_nKey++;

	if (m_nKey < nNumKey) return;

	// 最後まで来た
	m_isFinish = true;

	if (m_isLoop)
	{
		m_nKey = 0;
		m_nFrame = 0;
	}
	else
	{
		// 最後のキーの姿勢で止まるようにする
		m_nKey = nNumKey - 1;
		m_nCounter = motion.aKeyInfo[m_nKey].nFrame;
	}
}
